// src/register/scene_query_builtins.cpp
#include <keel/arena.h>
#include <keel/algo.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/smart_ptr.h>
#include <keel/string.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/value.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>

#include "register/scene_helpers.hpp"


namespace numkit::gfx::detail {

namespace {

bool valuesEqualForFind(const Value &a, const Value &b)
{
    if (a.isText() && b.isText())
        return a.toString() == b.toString();
    if (a.isNumeric() && b.isNumeric()) {
        if (a.dims() != b.dims()) return false;
        auto scratch = keel::get_scratch();
        const auto av = numkit::coerce::viewDouble(a, scratch);
        const auto bv = numkit::coerce::viewDouble(b, scratch);
        for (keel::usize i = 0; i < av.size(); ++i) {
            if (av[i] != bv[i])
                return false;
        }
        return true;
    }
    if (a.isLogical() && b.isLogical()) {
        if (a.dims() != b.dims()) return false;
        for (keel::usize i = 0; i < a.numel(); ++i) {
            if (a.logicalSpan().data()[i] != b.logicalSpan().data()[i])
                return false;
        }
        return true;
    }
    if (a.isObject() && b.isObject()) {
        return graphicsHandleIdOf(a) >= 0 && graphicsHandleIdOf(a) == graphicsHandleIdOf(b);
    }
    return false;
}

bool matchSimpleRegex(keel::StringRef text, keel::StringRef pat) noexcept
{
    // Lightweight substring / anchor matcher (^prefix, suffix$, plain substring).
    if (pat.empty()) return true;
    const bool anchorStart = (pat.front() == '^');
    const bool anchorEnd = (pat.back() == '$');
    keel::StringRef core = pat;
    if (anchorStart) core = core.substr(1);
    if (anchorEnd && !core.empty()) core = core.substr(0, core.size() - 1);
    if (anchorStart && anchorEnd)
        return text == core;
    if (anchorStart)
        return text.size() >= core.size() && text.substr(0, core.size()) == core;
    if (anchorEnd)
        return text.size() >= core.size() && text.substr(text.size() - core.size()) == core;
    return text.find(core) != keel::kInvalidIndex;
}

void collectSubtree(const GraphicsScene &scene, NodeId root, bool includeHidden,
                    keel::i32 maxDepth, keel::i32 depth, keel::Array<NodeId> &out)
{
    if (!scene.hasNode(root))
        return;
    auto pushUnique = [&](NodeId id) {
        for (NodeId ex : out) {
            if (ex == id) return;
        }
        out.push_back(id);
    };
    if (includeHidden || root == kRootNodeId || scene.isHandleVisible(root))
        pushUnique(root);
    if (maxDepth >= 0 && depth >= maxDepth)
        return;
    auto kids = includeHidden ? scene.allChildren(root) : scene.visibleChildren(root);
    for (NodeId cid : kids)
        collectSubtree(scene, cid, includeHidden, maxDepth, depth + 1, out);
    // Hidden decoration children of Axes/PolarAxes (Title, Subtitle, X/Y/ZLabel, Legend, ColorBar)
    // are discovered by findall (includeHidden=true).
    if (includeHidden) {
        constexpr DecorationSlot kDecoSlots[] = {
            DecorationSlot::Title, DecorationSlot::Subtitle, DecorationSlot::XLabel,
            DecorationSlot::YLabel, DecorationSlot::YLabelRight, DecorationSlot::ZLabel,
            DecorationSlot::Legend, DecorationSlot::ColorBar,
        };
        for (DecorationSlot slot : kDecoSlots) {
            const NodeId eid = scene.decorationId(root, slot);
            if (eid != kInvalidNodeId)
                collectSubtree(scene, eid, includeHidden, maxDepth, depth + 1, out);
        }
    }
}

} // anonymous namespace

bool trySceneGet(keel::ArrayRef<Value> args, keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (args.empty())
        return false;
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    // Numeric 0 == groot
    if (args[0].isNumeric() && !args[0].isComplex() && args[0].numel() == 1 && args[0].toScalar() == 0.0) {
        if (args.size() == 1) {
            outs[0] = scene.getAllPropertiesStruct(kRootNodeId, mr);
            return true;
        }
        if (args[1].isText()) {
            outs[0] = scene.getProperty(kRootNodeId, args[1].toString(), mr);
            return true;
        }
        if (args[1].isCell()) {
            const keel::usize np = args[1].numel();
            Value res = numkit::cells::create(1, np, mr);
            for (keel::usize j = 0; j < np; ++j)
                numkit::cells::atMut(res, j) = scene.getProperty(kRootNodeId, numkit::cells::at(args[1], j).toString(), mr);
            outs[0] = keel::move(res);
            return true;
        }
        return false;
    }

    // Empty handle array ([] or 0x0 GraphicsPlaceholder): valid no-op in get()
    if ((args[0].isNumeric() && args[0].isEmpty())
        || (args[0].isObject() && numkit::objects::count(args[0]) == 0)) {
        outs[0] = (args.size() >= 2 && args[1].isCell())
                      ? numkit::cells::create(0, args[1].numel(), mr)
                      : Value::matrix(0, 0, ValueType::DOUBLE, mr);
        return true;
    }

    if (!isSceneGraphicsHandle(args[0]))
        return false;

    const keel::usize nObjs = numkit::objects::count(args[0]);
    if (nObjs == 1) {
        const NodeId id = graphicsHandleIdOf(args[0]);
        if (args.size() == 1) {
            outs[0] = scene.getAllPropertiesStruct(id, mr);
            return true;
        }
        if (args[1].isText()) {
            outs[0] = scene.getProperty(id, args[1].toString(), mr);
            return true;
        }
        if (args[1].isCell()) {
            const keel::usize np = args[1].numel();
            Value res = numkit::cells::create(1, np, mr);
            for (keel::usize j = 0; j < np; ++j)
                numkit::cells::atMut(res, j) = scene.getProperty(id, numkit::cells::at(args[1], j).toString(), mr);
            outs[0] = keel::move(res);
            return true;
        }
        throw Error("get: property name must be text or a cell array of property names.",
                    0, 0, "get", "", "numkit:graphics:InvalidPropName");
    }

    // Vector handle array: get(hArr, 'Prop') -> N x 1 cell; get(hArr, {'P1','P2'}) -> N x M cell.
    if (args.size() == 1) {
        throw Error("get: single-argument struct form requires a scalar handle.",
                    0, 0, "get", "", "numkit:graphics:NonScalarHandle");
    }
    if (args[1].isText()) {
        const keel::String prop = args[1].toString();
        Value res = numkit::cells::create(nObjs, 1, mr);
        for (keel::usize i = 0; i < nObjs; ++i) {
            keel::i32 id = -1;
            bool inSc = false;
            if (!graphicsHandleAt(args[0], i, id, inSc) || !inSc)
                throw Error("Invalid or deleted object.", 0, 0, "get", "", "numkit:graphics:InvalidHandle");
            numkit::cells::atMut(res, i) = scene.getProperty(id, prop, mr);
        }
        outs[0] = keel::move(res);
        return true;
    }
    if (args[1].isCell()) {
        const keel::usize np = args[1].numel();
        Value res = numkit::cells::create(nObjs, np, mr);
        for (keel::usize j = 0; j < np; ++j) {
            const keel::String prop = numkit::cells::at(args[1], j).toString();
            for (keel::usize i = 0; i < nObjs; ++i) {
                keel::i32 id = -1;
                bool inSc = false;
                if (!graphicsHandleAt(args[0], i, id, inSc) || !inSc)
                    throw Error("Invalid or deleted object.", 0, 0, "get", "", "numkit:graphics:InvalidHandle");
                numkit::cells::atMut(res, i + j * nObjs) = scene.getProperty(id, prop, mr);
            }
        }
        outs[0] = keel::move(res);
        return true;
    }
    return false;
}

bool trySceneSet(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (args.empty())
        return false;
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    // Empty handle array ([] or 0x0 GraphicsPlaceholder): valid no-op in set()
    if ((args[0].isNumeric() && args[0].isEmpty())
        || (args[0].isObject() && numkit::objects::count(args[0]) == 0)) {
        outs[0] = Value();
        return true;
    }

    keel::Array<NodeId> targets(mr);
    if (args[0].isNumeric() && !args[0].isComplex() && args[0].numel() == 1 && args[0].toScalar() == 0.0) {
        targets.push_back(kRootNodeId);
    } else if (isSceneGraphicsHandle(args[0])) {
        const keel::usize nObjs = numkit::objects::count(args[0]);
        targets.reserve(nObjs);
        for (keel::usize i = 0; i < nObjs; ++i) {
            keel::i32 id = -1;
            bool inSc = false;
            if (!graphicsHandleAt(args[0], i, id, inSc) || !inSc)
                throw Error("Invalid or deleted object.", 0, 0, "set", "", "numkit:graphics:InvalidHandle");
            targets.push_back(id);
        }
    } else {
        return false;
    }

    if (args.size() == 1) {
        if (targets.size() != 1)
            throw Error("set: query form requires a scalar handle.", 0, 0, "set", "", "numkit:graphics:NonScalarHandle");
        Value spec = scene.getSettableSpec(targets[0], {}, false, mr);
        if (nargout == 0 && spec.isStruct()) {
            const auto fields = numkit::structs::fieldNamesInOrder(spec, mr);
            keel::String buf(mr);
            for (const auto &fn : fields) {
                buf.append("    ");
                buf.append(fn);
                buf.push_back('\n');
            }
            coreEngine(ctx).outputText(buf);
            outs[0] = Value();
        } else {
            outs[0] = keel::move(spec);
        }
        return true;
    }
    if (args.size() == 2 && args[1].isText()) {
        if (targets.size() != 1)
            throw Error("set: query form requires a scalar handle.", 0, 0, "set", "", "numkit:graphics:NonScalarHandle");
        Value spec = scene.getSettableSpec(targets[0], args[1].toString(), true, mr);
        if (nargout == 0 && spec.isCell()) {
            keel::String buf(mr);
            for (keel::usize i = 0; i < spec.numel(); ++i) {
                buf.append("    ");
                buf.append(numkit::cells::at(spec, i).toString());
                buf.push_back('\n');
            }
            coreEngine(ctx).outputText(buf);
            outs[0] = Value();
        } else {
            outs[0] = keel::move(spec);
        }
        return true;
    }
    // Cell property names + cell values: set(hArr, {'P1','P2'}, valsCell)
    if (args.size() == 3 && args[1].isCell() && args[2].isCell()) {
        const keel::usize np = args[1].numel();
        const keel::usize nh = targets.size();
        const keel::usize vr = args[2].dims().rows();
        const keel::usize vc = args[2].dims().cols();
        if (vr != nh || vc != np) {
            throw Error("set: cell array of values must match [numHandles x numProperties].",
                        0, 0, "set", "", "numkit:graphics:CellSizeMismatch");
        }
        for (keel::usize j = 0; j < np; ++j) {
            const keel::String prop = numkit::cells::at(args[1], j).toString();
            for (keel::usize i = 0; i < nh; ++i)
                scene.setProperty(targets[i], prop, numkit::cells::at(args[2], i + j * vr), mr);
        }
        outs[0] = Value();
        return true;
    }

    for (NodeId id : targets)
        applyNameValuePairs(scene, id, args, 1, mr);
    outs[0] = Value();
    return true;
}

bool trySceneIsValid(keel::ArrayRef<Value> args, keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (args.empty() || !args[0].isObject())
        return false;
    auto *mr = ctx.engine->allocator();
    const keel::usize n = numkit::objects::count(args[0]);
    if (n == 0) {
        if (numkit::objects::classNameRef(args[0]) == "matlab.graphics.GraphicsPlaceholder") {
            outs[0] = Value::matrix(args[0].dims().rows(), args[0].dims().cols(), ValueType::LOGICAL, mr);
            return true;
        }
        return false;
    }
    if (!isSceneGraphicsHandle(args[0]))
        return false;
    const auto &scene = numkit::gfx::scene(coreEngine(ctx));
    Value res = Value::matrix(args[0].dims().rows(), args[0].dims().cols(), ValueType::LOGICAL, mr);
    keel::u8 *dst = res.logicalSpanMut().data();
    for (keel::usize i = 0; i < n; ++i) {
        keel::i32 id = -1;
        bool inSc = false;
        if (graphicsHandleAt(args[0], i, id, inSc) && inSc)
            dst[i] = scene.isValidNode(id) ? 1u : 0u;
        else
            dst[i] = 0u;
    }
    outs[0] = keel::move(res);
    return true;
}

bool trySceneIsGraphics(keel::ArrayRef<Value> args, keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (args.empty())
        return false;
    auto *mr = ctx.engine->allocator();
    if (args[0].isObject() && numkit::objects::count(args[0]) == 0
        && numkit::objects::classNameRef(args[0]) == "matlab.graphics.GraphicsPlaceholder") {
        outs[0] = Value::matrix(args[0].dims().rows(), args[0].dims().cols(), ValueType::LOGICAL, mr);
        return true;
    }
    if (!isSceneGraphicsHandle(args[0]))
        return false;

    const auto &scene = numkit::gfx::scene(coreEngine(ctx));
    const bool checkType = (args.size() >= 2 && args[1].isText());
    const keel::String wantType = checkType ? args[1].toString() : keel::String{};
    const keel::usize n = numkit::objects::count(args[0]);
    Value res = Value::matrix(args[0].dims().rows(), args[0].dims().cols(), ValueType::LOGICAL, mr);
    keel::u8 *dst = res.logicalSpanMut().data();
    for (keel::usize i = 0; i < n; ++i) {
        keel::i32 id = -1;
        bool inSc = false;
        if (!graphicsHandleAt(args[0], i, id, inSc) || !inSc || id == kPlaceholderNodeId) {
            dst[i] = 0u;
            continue;
        }
        if (!scene.hasNode(id)) {
            dst[i] = 0u;
            continue;
        }
        if (!checkType) {
            dst[i] = 1u;
        } else {
            const ClassSchema &s = schemaFor(scene.classOf(id));
            dst[i] = (asciiEqualNoCase(s.typeName, wantType)
                      || asciiEqualNoCase(s.className, wantType)
                      || asciiEqualNoCase(wantType, "graphics")) ? 1u : 0u;
        }
    }
    outs[0] = keel::move(res);
    return true;
}

bool trySceneIsHandle(keel::ArrayRef<Value> args, keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (args.empty())
        return false;
    if (args[0].isNumeric() && !args[0].isComplex() && args[0].numel() == 1 && args[0].toScalar() == 0.0) {
        outs[0] = Value::logicalScalar(true, ctx.engine->allocator());
        return true;
    }
    return trySceneIsGraphics(args, outs, ctx);
}

bool trySceneFind(keel::ArrayRef<Value> args, bool includeHidden,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::Array<NodeId> roots(mr);
    keel::usize idx = 0;
    if (!args.empty()) {
        if (args[0].isNumeric() && !args[0].isComplex() && args[0].numel() == 1 && args[0].toScalar() == 0.0) {
            roots.push_back(kRootNodeId);
            idx = 1;
        } else if (isSceneGraphicsHandle(args[0])) {
            for (keel::usize i = 0; i < numkit::objects::count(args[0]); ++i) {
                keel::i32 id = -1;
                bool inSc = false;
                if (graphicsHandleAt(args[0], i, id, inSc) && inSc && scene.hasNode(id))
                    roots.push_back(id);
            }
            idx = 1;
        }
    }
    if (roots.empty())
        roots.push_back(kRootNodeId);

    // Parse options (-depth, -flat, -not, -and, -or, -xor, -property, -isa, -class, -regexp, Prop/Val).
    enum class TermKind : keel::u8 { PropEq, PropRegexp, HasProp, IsClass };
    struct Term {
        TermKind kind = TermKind::PropEq;
        keel::String name;
        Value want;
        bool negated = false;
        keel::u8 combineOp = 0; // 0=AND, 1=OR, 2=XOR
    };

    keel::i32 maxDepth = -1;
    keel::Array<Term> terms(mr);
    bool nextNeg = false;
    keel::u8 nextOp = 0;

    while (idx < args.size()) {
        if (!args[idx].isText()) {
            ++idx;
            continue;
        }
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "-flat")) {
            maxDepth = 0;
            ++idx;
            continue;
        }
        if (asciiEqualNoCase(tok, "-depth") && idx + 1 < args.size()) {
            maxDepth = keel::as<keel::i32>(args[idx + 1].toScalar());
            idx += 2;
            continue;
        }
        if (asciiEqualNoCase(tok, "-not")) { nextNeg = !nextNeg; ++idx; continue; }
        if (asciiEqualNoCase(tok, "-and")) { nextOp = 0; ++idx; continue; }
        if (asciiEqualNoCase(tok, "-or"))  { nextOp = 1; ++idx; continue; }
        if (asciiEqualNoCase(tok, "-xor")) { nextOp = 2; ++idx; continue; }
        if (asciiEqualNoCase(tok, "-property") && idx + 1 < args.size()) {
            Term t;
            t.kind = TermKind::HasProp;
            t.name = args[idx + 1].toString();
            t.negated = nextNeg;
            t.combineOp = nextOp;
            terms.push_back(keel::move(t));
            nextNeg = false; nextOp = 0;
            idx += 2;
            continue;
        }
        if ((asciiEqualNoCase(tok, "-isa") || asciiEqualNoCase(tok, "-class")) && idx + 1 < args.size()) {
            Term t;
            t.kind = TermKind::IsClass;
            t.name = args[idx + 1].toString();
            t.negated = nextNeg;
            t.combineOp = nextOp;
            terms.push_back(keel::move(t));
            nextNeg = false; nextOp = 0;
            idx += 2;
            continue;
        }
        if (asciiEqualNoCase(tok, "-regexp") && idx + 2 < args.size()) {
            Term t;
            t.kind = TermKind::PropRegexp;
            t.name = args[idx + 1].toString();
            t.want = args[idx + 2];
            t.negated = nextNeg;
            t.combineOp = nextOp;
            terms.push_back(keel::move(t));
            nextNeg = false; nextOp = 0;
            idx += 3;
            continue;
        }
        if (idx + 1 < args.size()) {
            Term t;
            t.kind = TermKind::PropEq;
            t.name = tok.clone(mr);
            t.want = args[idx + 1];
            t.negated = nextNeg;
            t.combineOp = nextOp;
            terms.push_back(keel::move(t));
            nextNeg = false; nextOp = 0;
            idx += 2;
            continue;
        }
        ++idx;
    }

    keel::Array<NodeId> candidates(mr);
    for (NodeId r : roots)
        collectSubtree(scene, r, includeHidden, maxDepth, 0, candidates);

    keel::Array<NodeId> hits(mr);
    for (NodeId nid : candidates) {
        if (!scene.hasNode(nid)) continue;
        bool acc = true;
        for (keel::usize ti = 0; ti < terms.size(); ++ti) {
            const Term &t = terms[ti];
            bool ok = false;
            switch (t.kind) {
            case TermKind::HasProp:
                ok = scene.hasProperty(nid, t.name);
                break;
            case TermKind::IsClass: {
                const ClassSchema &s = schemaFor(scene.classOf(nid));
                ok = asciiEqualNoCase(s.className, t.name)
                     || asciiEqualNoCase(s.typeName, t.name)
                     || asciiEqualNoCase(t.name, "matlab.graphics.Graphics")
                     || asciiEqualNoCase(t.name, "handle");
                break;
            }
            case TermKind::PropEq:
                if (scene.hasProperty(nid, t.name)) {
                    const Value actual = scene.getProperty(nid, t.name, mr);
                    ok = valuesEqualForFind(actual, t.want);
                }
                break;
            case TermKind::PropRegexp:
                if (scene.hasProperty(nid, t.name)) {
                    const Value actual = scene.getProperty(nid, t.name, mr);
                    if (actual.isText())
                        ok = matchSimpleRegex(actual.toString(), t.want.toString());
                }
                break;
            }
            if (t.negated) ok = !ok;
            if (ti == 0) acc = ok;
            else if (t.combineOp == 0) acc = acc && ok;
            else if (t.combineOp == 1) acc = acc || ok;
            else acc = (acc != ok);
        }
        if (acc)
            hits.push_back(nid);
    }

    outs[0] = scene.makeHandleColumn(hits.as_ref(), mr);
    return true;
}

} // namespace numkit::gfx::detail
