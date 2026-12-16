// src/register/scene_axes_layout_builtins.cpp
#include "axes_common.hpp"

namespace numkit::gfx::detail {

bool isLabelOwner(const GraphicsScene &scene, NodeId id) noexcept
{
    const ClassId cls = scene.classOf(id);
    return cls == ClassId::Axes || cls == ClassId::PolarAxes
           || cls == ClassId::TiledChartLayout || cls == ClassId::ColorBar
           || cls == ClassId::HeatmapChart || cls == ClassId::Legend;
}

void applyNV(GraphicsScene &scene, NodeId id,
             keel::ArrayRef<Value> args, keel::usize startIdx,
             keel::Allocator *mr)
{
    for (keel::usize i = startIdx; i < args.size();) {
        if (args[i].isStruct()) {
            const auto fields = numkit::structs::fieldNamesInOrder(args[i], mr);
            for (const auto &fn : fields)
                scene.setProperty(id, fn, numkit::structs::field(args[i], fn), mr);
            ++i;
            continue;
        }
        if (i + 1 >= args.size()) {
            throw Error("Graphics property Name-Value arguments must appear in pairs.",
                        0, 0, "set", "", "numkit:graphics:InvalidNameValue");
        }
        if (!args[i].isText()) {
            throw Error("Property name must be a character vector or string.",
                        0, 0, "set", "", "numkit:graphics:InvalidPropName");
        }
        scene.setProperty(id, args[i].toString(), args[i + 1], mr);
        i += 2;
    }
}

// Find Parent NV override if specified in args[startIdx..].
NodeId findParentOverride(keel::ArrayRef<Value> args, keel::usize startIdx) noexcept
{
    for (keel::usize i = startIdx; i + 1 < args.size(); i += 2) {
        if (args[i].isText()
            && asciiEqualNoCase(args[i].toString(), "Parent")) {
            NodeId pid = kInvalidNodeId;
            if (extractSceneHandle(args[i + 1], pid))
                return pid;
        }
    }
    return kInvalidNodeId;
}

void applyNVSkippingParent(GraphicsScene &scene, NodeId id,
                           keel::ArrayRef<Value> args, keel::usize startIdx,
                           keel::Allocator *mr)
{
    for (keel::usize i = startIdx; i < args.size();) {
        if (args[i].isStruct()) {
            const auto fields = numkit::structs::fieldNamesInOrder(args[i], mr);
            for (const auto &fn : fields) {
                if (!asciiEqualNoCase(fn, "Parent"))
                    scene.setProperty(id, fn, numkit::structs::field(args[i], fn), mr);
            }
            ++i;
            continue;
        }
        if (i + 1 >= args.size()) {
            throw Error("Graphics property Name-Value arguments must appear in pairs.",
                        0, 0, "set", "", "numkit:graphics:InvalidNameValue");
        }
        if (!args[i].isText()) {
            throw Error("Property name must be a character vector or string.",
                        0, 0, "set", "", "numkit:graphics:InvalidPropName");
        }
        if (!asciiEqualNoCase(args[i].toString(), "Parent"))
            scene.setProperty(id, args[i].toString(), args[i + 1], mr);
        i += 2;
    }
}

keel::String joinTextArg(const Value &v, keel::Allocator *mr)
{
    if (v.isText())
        return v.toString();
    if (v.isCell()) {
        keel::String out(mr);
        for (keel::usize i = 0; i < v.numel(); ++i) {
            if (i > 0) out.push_back('\n');
            out.append(numkit::cells::at(v, i).toString());
        }
        return out;
    }
    if (v.isNumeric() && v.numel() == 1) {
        char buf[40];
        keel::f64 val = 0.0;
        if (!v.isComplex()) {
            val = v.toScalar();
        } else {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            val = numkit::coerce::viewDouble(v, scratch)[0];
        }
        return keel::String::from(keel::format_f64_general_to(val, 6, buf), mr);
    }
    return keel::String(mr);
}

// Resolve optional leading target Axes (returns target axId and first remaining arg index).
NodeId resolveLeadingAxes(GraphicsScene &scene, keel::ArrayRef<Value> args, keel::usize &nextIdx)
{
    nextIdx = 0;
    if (!args.empty()) {
        NodeId id = kInvalidNodeId;
        if (extractSceneHandle(args[0], id) && isAxesLike(scene, id)) {
            nextIdx = 1;
            return id;
        }
    }
    return scene.ensureCurrentAxes();
}

namespace {

void scene_axes(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId axId = kInvalidNodeId;
    keel::usize nvStart = 0;
    if (!args.empty()) {
        NodeId existing = kInvalidNodeId;
        if (extractSceneHandle(args[0], existing)) {
            if (!scene.hasNode(existing))
                throw Error("axes: invalid or deleted graphics handle.", 0, 0, "axes", "", "numkit:graphics:InvalidHandle");
            const ClassId cls = scene.classOf(existing);
            if (cls == ClassId::Axes || cls == ClassId::PolarAxes) {
                scene.setCurrentAxes(existing);
                axId = existing;
                nvStart = 1;
            } else if (cls == ClassId::Figure || cls == ClassId::TiledChartLayout) {
                axId = scene.createAxes(existing);
                nvStart = 1;
            } else {
                throw Error("axes: handle must be an Axes, PolarAxes, Figure, or TiledChartLayout.",
                            0, 0, "axes", "", "numkit:graphics:InvalidParent");
            }
        }
    }
    if (axId == kInvalidNodeId) {
        const NodeId parentOv = findParentOverride(args, 0);
        axId = scene.createAxes(parentOv);
        applyNVSkippingParent(scene, axId, args, 0, mr);
    } else if (nvStart < args.size()) {
        applyNV(scene, axId, args, nvStart, mr);
    }

    outs[0] = (nargout >= 1) ? scene.makeHandleValue(axId, mr) : Value();
}

void scene_gca(keel::ArrayRef<Value> args, keel::usize,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 0, 1, "gca");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    NodeId figId = kInvalidNodeId;
    if (args.size() == 1) {
        if (!extractSceneHandle(args[0], figId))
            throw Error("gca: argument must be a valid Figure handle.", 0, 0, "gca", "", "numkit:graphics:InvalidFigureHandle");
    }
    const NodeId axId = scene.ensureCurrentAxes(figId);
    outs[0] = scene.makeHandleValue(axId, mr);
}

void scene_polaraxes(keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId paxId = kInvalidNodeId;
    keel::usize nvStart = 0;
    if (!args.empty()) {
        NodeId existing = kInvalidNodeId;
        if (extractSceneHandle(args[0], existing)) {
            if (!scene.hasNode(existing))
                throw Error("polaraxes: invalid or deleted graphics handle.", 0, 0, "polaraxes", "", "numkit:graphics:InvalidHandle");
            const ClassId cls = scene.classOf(existing);
            if (cls == ClassId::PolarAxes) {
                scene.setCurrentAxes(existing);
                paxId = existing;
                nvStart = 1;
            } else if (cls == ClassId::Figure || cls == ClassId::TiledChartLayout) {
                paxId = scene.createPolarAxes(existing);
                nvStart = 1;
            }
        }
    }
    if (paxId == kInvalidNodeId) {
        const NodeId parentOv = findParentOverride(args, 0);
        paxId = scene.createPolarAxes(parentOv);
        applyNVSkippingParent(scene, paxId, args, 0, mr);
    } else if (nvStart < args.size()) {
        applyNV(scene, paxId, args, nvStart, mr);
    }

    outs[0] = (nargout >= 1) ? scene.makeHandleValue(paxId, mr) : Value();
}

void scene_tiledlayout(keel::ArrayRef<Value> args, keel::usize nargout,
                       keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId figId = kInvalidNodeId;
    keel::usize idx = 0;
    if (!args.empty()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h)) {
            figId = h;
            idx = 1;
        }
    }

    keel::i32 rows = 1;
    keel::i32 cols = 1;
    keel::String arrangement = keel::String::from("fixed", mr);
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "flow") || asciiEqualNoCase(tok, "vertical") || asciiEqualNoCase(tok, "horizontal")) {
            arrangement = tok.clone(mr);
            ++idx;
        }
    } else if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
        rows = keel::max<keel::i32>(1, keel::as<keel::i32>(args[idx].toScalar()));
        cols = keel::max<keel::i32>(1, keel::as<keel::i32>(args[idx + 1].toScalar()));
        idx += 2;
    }

    const NodeId tlId = scene.createTiledLayout(figId, rows, cols);
    scene.seedProperty(tlId, "TileArrangement", Value::fromString(arrangement, mr), mr);
    if (idx < args.size())
        applyNV(scene, tlId, args, idx, mr);

    outs[0] = (nargout >= 1) ? scene.makeHandleValue(tlId, mr) : Value();
}

void scene_nexttile(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId tlId = kInvalidNodeId;
    keel::usize idx = 0;
    if (!args.empty()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h)) {
            if (scene.classOf(h) == ClassId::TiledChartLayout) {
                tlId = h;
                idx = 1;
            }
        }
    }
    if (tlId == kInvalidNodeId) {
        const NodeId figId = scene.ensureCurrentFigure();
        for (NodeId cid : scene.childIds(figId)) {
            if (scene.classOf(cid) == ClassId::TiledChartLayout) {
                tlId = cid;
                break;
            }
        }
        if (tlId == kInvalidNodeId)
            tlId = scene.createTiledLayout(figId, 1, 1);
    }

    keel::i32 tileNum = 0;
    keel::i32 rSpan = 1;
    keel::i32 cSpan = 1;
    if (idx < args.size() && args[idx].isNumeric()) {
        if (args[idx].numel() == 1) {
            keel::f64 tVal = 0.0;
            if (!args[idx].isComplex()) {
                tVal = args[idx].toScalar();
            } else {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                tVal = numkit::coerce::viewDouble(args[idx], scratch)[0];
            }
            tileNum = keel::max<keel::i32>(1, keel::as<keel::i32>(tVal));
            ++idx;
            if (idx < args.size() && args[idx].isNumeric() && args[idx].numel() >= 2) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> sp = numkit::coerce::viewDouble(args[idx], scratch);
                rSpan = keel::max<keel::i32>(1, keel::as<keel::i32>(sp[0]));
                cSpan = keel::max<keel::i32>(1, keel::as<keel::i32>(sp[1]));
            }
        } else if (args[idx].numel() >= 2) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> sp = numkit::coerce::viewDouble(args[idx], scratch);
            rSpan = keel::max<keel::i32>(1, keel::as<keel::i32>(sp[0]));
            cSpan = keel::max<keel::i32>(1, keel::as<keel::i32>(sp[1]));
        }
    }

    const NodeId axId = scene.nextTile(tlId, tileNum, rSpan, cSpan);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(axId, mr) : Value();
}

void scene_subplot(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    if (args.empty()) {
        const NodeId axId = scene.ensureCurrentAxes();
        outs[0] = (nargout >= 1) ? scene.makeHandleValue(axId, mr) : Value();
        return;
    }

    // subplot(ax)
    if (NodeId existing = kInvalidNodeId; extractSceneHandle(args[0], existing) && isAxesLike(scene, existing)) {
        scene.setCurrentAxes(existing);
        outs[0] = (nargout >= 1) ? scene.makeHandleValue(existing, mr) : Value();
        return;
    }

    // subplot('Position', [l b w h], ...)
    if (args[0].isText() && asciiEqualNoCase(args[0].toString(), "Position")) {
        const NodeId axId = scene.createAxes();
        applyNV(scene, axId, args, 0, mr);
        outs[0] = (nargout >= 1) ? scene.makeHandleValue(axId, mr) : Value();
        return;
    }

    auto parseIntStr = [](const Value &v, keel::i32 &outVal) -> bool {
        if (!v.isText())
            return false;
        const keel::String s = v.toString();
        if (s.empty())
            return false;
        keel::i32 acc = 0;
        for (keel::usize i = 0; i < s.size(); ++i) {
            const char ch = s[i];
            if (ch < '0' || ch > '9')
                return false;
            acc = acc * 10 + keel::as<keel::i32>(ch - '0');
        }
        outVal = acc;
        return true;
    };

    keel::i32 m = 1, n = 1;
    keel::Array<keel::i32> pList(mr);
    keel::usize nvStart = args.size();
    keel::i32 strCode = 0;
    keel::i32 sM = 0, sN = 0, sP = 0;
    if (args.size() >= 3 && args[0].isNumeric() && args[1].isNumeric() && args[2].isNumeric() && !args[2].isEmpty()) {
        m = keel::as<keel::i32>(args[0].toScalar());
        n = keel::as<keel::i32>(args[1].toScalar());
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> pv = numkit::coerce::viewDouble(args[2], scratch);
        pList.reserve(pv.size());
        for (keel::usize k = 0; k < pv.size(); ++k)
            pList.push_back(keel::as<keel::i32>(pv[k]));
        nvStart = 3;
    } else if (args.size() >= 3 && parseIntStr(args[0], sM) && parseIntStr(args[1], sN) && parseIntStr(args[2], sP)) {
        m = sM;
        n = sN;
        pList.push_back(sP);
        nvStart = 3;
    } else if (args[0].isNumeric() && args[0].numel() == 1) {
        const keel::i32 code = keel::as<keel::i32>(args[0].toScalar());
        m = code / 100;
        n = (code / 10) % 10;
        pList.push_back(code % 10);
        nvStart = 1;
    } else if (parseIntStr(args[0], strCode) && strCode >= 111 && strCode <= 999) {
        m = strCode / 100;
        n = (strCode / 10) % 10;
        pList.push_back(strCode % 10);
        nvStart = 1;
    } else {
        throw Error("subplot: expected (m, n, p), 3-digit code, 'Position', or Axes handle.",
                    0, 0, "subplot", "", "numkit:graphics:InvalidSubplot");
    }

    // Consume optional standalone flag ('replace' / 'align') after (m, n, p).
    bool forceReplace = false;
    if (nvStart < args.size() && args[nvStart].isText()) {
        const keel::String tok = args[nvStart].toString();
        if (asciiEqualNoCase(tok, "replace")) {
            forceReplace = true;
            ++nvStart;
        } else if (asciiEqualNoCase(tok, "align")) {
            ++nvStart;
        }
    }

    const NodeId axId = scene.createOrActivateSubplot(kInvalidNodeId, m, n, pList.as_ref());
    if (forceReplace)
        scene.clearAxes(axId, true);
    if (nvStart < args.size())
        applyNV(scene, axId, args, nvStart, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(axId, mr) : Value();
}

void scene_cla(keel::ArrayRef<Value> args, keel::usize nargout,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    bool doReset = false;
    if (idx < args.size() && args[idx].isText()) {
        if (asciiEqualNoCase(args[idx].toString(), "reset"))
            doReset = true;
    }
    scene.clearAxes(axId, doReset);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(axId, mr) : Value();
}

void scene_hold(keel::ArrayRef<Value> args, keel::usize,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    keel::String mode = keel::String::from("toggle");
    if (idx < args.size() && args[idx].isText())
        mode = args[idx].toString();

    scene.setHoldMode(axId, mode);
    outs[0] = Value();
}

void scene_ishold(keel::ArrayRef<Value> args, keel::usize,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 0, 1, "ishold");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    outs[0] = Value::logicalScalar(scene.isHoldOn(axId), mr);
}

void scene_yyaxis(keel::ArrayRef<Value> args, keel::usize,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 2, "yyaxis");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    if (idx >= args.size() || !args[idx].isText()) {
        throw Error("yyaxis: specify 'left' or 'right'.", 0, 0, "yyaxis", "", "numkit:graphics:InvalidArgument");
    }
    const keel::String side = args[idx].toString();
    bool isRight = false;
    if (asciiEqualNoCase(side, "right"))
        isRight = true;
    else if (!asciiEqualNoCase(side, "left"))
        throw Error("yyaxis: side must be 'left' or 'right'.", 0, 0, "yyaxis", "", "numkit:graphics:InvalidOption");

    scene.setYYAxisSide(axId, isRight);
    outs[0] = Value();
}

void scene_linkaxes(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 2, "linkaxes");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::Array<NodeId> ids(mr);
    if (args[0].isObject()) {
        for (keel::usize i = 0; i < numkit::objects::count(args[0]); ++i) {
            keel::i32 id = -1;
            bool inSc = false;
            if (graphicsHandleAt(args[0], i, id, inSc) && inSc)
                ids.push_back(id);
        }
    }
    const keel::String mode = (args.size() >= 2 && args[1].isText())
                                  ? args[1].toString() : keel::String::from("xy", mr);
    scene.linkAxes(ids.as_ref(), mode);
    outs[0] = Value();
}

constexpr SceneBuiltinEntry kAxesLayoutEntries[] = {
        {"layout", "axes",        &scene_axes},
        {"layout", "gca",         &scene_gca},
        {"polar",  "polaraxes",   &scene_polaraxes},
        {"layout", "tiledlayout", &scene_tiledlayout},
        {"layout", "nexttile",    &scene_nexttile},
        {"layout", "subplot",     &scene_subplot},
        {"layout", "cla",         &scene_cla},
        {"layout", "hold",        &scene_hold},
        {"layout", "ishold",      &scene_ishold},
        {"layout", "yyaxis",      &scene_yyaxis},
        {"layout", "linkaxes",    &scene_linkaxes},
};

} // anonymous namespace

void registerAxesLayoutBuiltins(Engine &engine)
{
    registerSceneEntries(engine, kAxesLayoutEntries);
}

} // namespace numkit::gfx::detail
