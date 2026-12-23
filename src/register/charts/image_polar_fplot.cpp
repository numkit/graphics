// src/register/charts_image_polar_fplot.cpp
#include "register/charts/charts_common.hpp"

#include <keel/arena.h>
#include <keel/array.h>
#include <keel/math.h>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/error.hpp>

namespace numkit::gfx::detail {

namespace {

void imageCore(keel::ArrayRef<Value> args, keel::usize nargout,
               keel::MutArrayRef<Value> outs, CallContext &ctx, bool scaled)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, scaled);

    Value xd, yd, cd;
    keel::Array<const Value *> nums(mr);
    while (idx < args.size() && (args[idx].isNumeric() || args[idx].isLogical())) {
        nums.push_back(&args[idx++]);
        if (nums.size() == 4) break;
    }

    Value climArg;
    if (nums.size() == 1) {
        cd = *nums[0];
    } else if (nums.size() == 2) {
        cd = *nums[0];
        if (scaled && nums[1]->numel() == 2) climArg = *nums[1];
    } else if (nums.size() >= 3) {
        xd = flattenToRowVec(*nums[0], mr);
        yd = flattenToRowVec(*nums[1], mr);
        cd = *nums[2];
        if (scaled && nums.size() >= 4 && nums[3]->numel() == 2) climArg = *nums[3];
    }

    // Trailing [cmin cmax] CLim vector after NV pairs (e.g. imagesc(A, 'EraseMode', 'none', [-1 1])).
    keel::usize nvEnd = args.size();
    if (scaled && climArg.isEmpty() && nvEnd > idx && ((nvEnd - idx) % 2 == 1)
        && args[nvEnd - 1].isNumeric() && args[nvEnd - 1].numel() == 2) {
        climArg = args[nvEnd - 1];
        --nvEnd;
    }

    const NodeId iid = scene.createChartNode(ClassId::Image, axId, false);
    if (scene.hasNode(iid)) {
        if (!cd.isEmpty()) {
            scene.seedProperty(iid, "CData", cd, mr);
            if (xd.isEmpty()) {
                Value defX = Value::matrix(1, 2, ValueType::DOUBLE, mr);
                defX.dataMut<keel::f64>()[0] = 1.0;
                defX.dataMut<keel::f64>()[1] = keel::as<keel::f64>(keel::max<keel::usize>(1, cd.dims().cols()));
                xd = keel::move(defX);
            }
            if (yd.isEmpty()) {
                Value defY = Value::matrix(1, 2, ValueType::DOUBLE, mr);
                defY.dataMut<keel::f64>()[0] = 1.0;
                defY.dataMut<keel::f64>()[1] = keel::as<keel::f64>(keel::max<keel::usize>(1, cd.dims().rows()));
                yd = keel::move(defY);
            }
        }
        if (!xd.isEmpty()) scene.seedProperty(iid, "XData", xd, mr);
        if (!yd.isEmpty()) scene.seedProperty(iid, "YData", yd, mr);
        scene.seedProperty(iid, "CDataMapping",
                      Value::fromString(scaled ? "scaled" : "direct", mr), mr);
    }
    if (idx < nvEnd)
        applyNameValuePairs(scene, iid, args.slice(0, nvEnd), idx, mr);
    if (scaled) {
        scene.setProperty(axId, "YDir", Value::fromString("reverse", mr), mr);
        if (!climArg.isEmpty())
            scene.setProperty(axId, "CLim", climArg, mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(iid, mr) : Value();
}

void scene_image(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ imageCore(a, no, o, c, false); }
void scene_imagesc(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ imageCore(a, no, o, c, true); }

// ── animatedline / addpoints / getpoints / clearpoints ──────────────────

void scene_animatedline(keel::ArrayRef<Value> args, keel::usize nargout,
                        keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, false);

    const NodeId alId = scene.createChartNode(ClassId::AnimatedLine, axId, true);
    if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
        const Value &x = args[idx++];
        const Value &y = args[idx++];
        const Value *z = nullptr;
        if (idx < args.size() && args[idx].isNumeric())
            z = &args[idx++];
        scene.animatedLineAddPoints(alId, x, y, z, mr);
    }
    if (idx < args.size())
        applyNameValuePairs(scene, alId, args, idx, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(alId, mr) : Value();
}

void scene_addpoints(keel::ArrayRef<Value> args, keel::usize,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 3, 4, "addpoints");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    NodeId alId = kInvalidNodeId;
    if (!extractSceneHandle(args[0], alId))
        throw Error("addpoints: first argument must be an AnimatedLine handle.", 0, 0, "addpoints", "", "numkit:graphics:InvalidHandle");
    const Value *z = (args.size() >= 4) ? &args[3] : nullptr;
    scene.animatedLineAddPoints(alId, args[1], args[2], z, mr);
    outs[0] = Value();
}

void scene_getpoints(keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 1, "getpoints");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    NodeId alId = kInvalidNodeId;
    if (!extractSceneHandle(args[0], alId))
        throw Error("getpoints: argument must be an AnimatedLine handle.", 0, 0, "getpoints", "", "numkit:graphics:InvalidHandle");
    Value x, y, z;
    scene.animatedLineGetPoints(alId, x, y, z, nargout >= 3, mr);
    outs[0] = keel::move(x);
    if (nargout >= 2) outs[1] = keel::move(y);
    if (nargout >= 3) outs[2] = keel::move(z);
}

void scene_clearpoints(keel::ArrayRef<Value> args, keel::usize,
                       keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 1, "clearpoints");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    NodeId alId = kInvalidNodeId;
    if (!extractSceneHandle(args[0], alId))
        throw Error("clearpoints: argument must be an AnimatedLine handle.", 0, 0, "clearpoints", "", "numkit:graphics:InvalidHandle");
    scene.animatedLineClearPoints(alId);
    outs[0] = Value();
}

// ── annotation (TextBox) ────────────────────────────────────────────────

void scene_annotation(keel::ArrayRef<Value> args, keel::usize nargout,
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
    if (figId == kInvalidNodeId)
        figId = scene.ensureCurrentFigure();

    // Capture shape type token ('textbox', 'rectangle', 'ellipse', 'line', 'arrow', 'textarrow')
    keel::String shapeKind = keel::String::from("textbox", mr);
    if (idx < args.size() && args[idx].isText()) {
        shapeKind = args[idx++].toString();
        shapeKind.to_ascii_lower_in_place();
    }

    const NodeId tid = scene.createChartNode(ClassId::TextBox, figId, false);
    if (scene.hasNode(tid)) {
        scene.seedProperty(tid, "Tag", Value::fromString(shapeKind, mr), mr);
    }
    if (idx < args.size() && args[idx].isNumeric()) {
        if (args[idx].numel() == 4)
            scene.setProperty(tid, "Position", args[idx++], mr);
        else if (idx + 1 < args.size() && args[idx + 1].isNumeric()
                 && args[idx].numel() == 2 && args[idx + 1].numel() == 2) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> p0 = numkit::coerce::viewDouble(args[idx], scratch);
            const keel::ArrayRef<keel::f64> p1 = numkit::coerce::viewDouble(args[idx + 1], scratch);
            Value p = Value::matrix(1, 4, ValueType::DOUBLE, mr);
            p.dataMut<keel::f64>()[0] = p0[0];
            p.dataMut<keel::f64>()[1] = p1[0];
            p.dataMut<keel::f64>()[2] = p0[1] - p0[0];
            p.dataMut<keel::f64>()[3] = p1[1] - p1[0];
            scene.setProperty(tid, "Position", keel::move(p), mr);
            idx += 2;
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, tid, args, idx, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(tid, mr) : Value();
}

// ── polarplot / polarscatter / fplot ────────────────────────────────────

void scene_polarplot(keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    NodeId paxId = kInvalidNodeId;
    if (!args.empty()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h)) {
            if (scene.classOf(h) == ClassId::PolarAxes) {
                paxId = h;
                idx = 1;
            }
        }
    }
    if (paxId == kInvalidNodeId) {
        const NodeId cur = scene.currentAxesId();
        if (scene.classOf(cur) == ClassId::PolarAxes) {
            paxId = cur;
        } else if (scene.classOf(cur) == ClassId::Axes && scene.childIds(cur).empty()) {
            // Replace an empty Cartesian Axes (e.g. from subplot(1,2,2)) with PolarAxes in place.
            const NodeId parId = scene.parentOf(cur);
            const Value savedPos = scene.getProperty(cur, "Position", mr);
            const SubplotSlot spSlot = scene.subplotSlotOf(cur);
            scene.deleteNode(cur);
            paxId = scene.createPolarAxes(parId);
            if (scene.hasNode(paxId)) {
                scene.setSubplotSlot(paxId, spSlot);
                if (savedPos.numel() == 4)
                    scene.seedProperty(paxId, "Position", savedPos, mr);
            }
        } else {
            paxId = scene.createPolarAxes();
        }
    }
    scene.prepareAxesForPlot(paxId, true);

    Value th, rh;
    if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
        th = flattenToRowVec(args[idx++], mr);
        rh = flattenToRowVec(args[idx++], mr);
    } else if (idx < args.size() && args[idx].isNumeric()) {
        rh = flattenToRowVec(args[idx++], mr);
        th = makeRange1N(rh.numel(), mr);
    }

    const NodeId lid = scene.createChartNode(ClassId::Line, paxId, true);
    if (scene.hasNode(lid)) {
        if (!th.isEmpty()) scene.seedProperty(lid, "XData", th, mr);
        if (!rh.isEmpty()) scene.seedProperty(lid, "YData", rh, mr);
    }
    const ClassSchema &lSchema = schemaFor(ClassId::Line);
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (!(((args.size() - idx) % 2 == 0) && lSchema.findExactNoCase(tok) != nullptr)) {
            ParsedLineSpec ls = parseLineSpec(tok, mr);
            if (ls.valid) { applyLineSpecToNode(scene, lid, ls, mr); ++idx; }
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, lid, args, idx, mr);
    scene.recomputeAxesAutoLimits(paxId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(lid, mr) : Value();
}

void scene_polarscatter(keel::ArrayRef<Value> args, keel::usize nargout,
                        keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    NodeId paxId = kInvalidNodeId;
    if (!args.empty()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h)) {
            if (scene.classOf(h) == ClassId::PolarAxes) {
                paxId = h;
                idx = 1;
            }
        }
    }
    if (paxId == kInvalidNodeId) {
        const NodeId cur = scene.currentAxesId();
        if (scene.classOf(cur) == ClassId::PolarAxes) {
            paxId = cur;
        } else if (scene.classOf(cur) == ClassId::Axes && scene.childIds(cur).empty()) {
            // Replace an empty Cartesian Axes (e.g. from subplot(1,2,2)) with PolarAxes in place.
            const NodeId parId = scene.parentOf(cur);
            const Value savedPos = scene.getProperty(cur, "Position", mr);
            const SubplotSlot spSlot = scene.subplotSlotOf(cur);
            scene.deleteNode(cur);
            paxId = scene.createPolarAxes(parId);
            if (scene.hasNode(paxId)) {
                scene.setSubplotSlot(paxId, spSlot);
                if (savedPos.numel() == 4)
                    scene.seedProperty(paxId, "Position", savedPos, mr);
            }
        } else {
            paxId = scene.createPolarAxes();
        }
    }
    scene.prepareAxesForPlot(paxId, true);

    const NodeId sid = scene.createChartNode(ClassId::Scatter, paxId, true);
    if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
        if (scene.hasNode(sid)) {
            scene.seedProperty(sid, "XData", flattenToRowVec(args[idx++], mr), mr);
            scene.seedProperty(sid, "YData", flattenToRowVec(args[idx++], mr), mr);
        }
    }
    // Optional SizeData (numeric or empty [])
    if (idx < args.size() && args[idx].isNumeric()) {
        if (!args[idx].isEmpty())
            scene.setProperty(sid, "SizeData", flattenToRowVec(args[idx], mr), mr);
        ++idx;
    }
    // Optional Color C, 'filled', or marker spec
    const ClassSchema &scSchema = schemaFor(ClassId::Scatter);
    if (idx < args.size()) {
        if (args[idx].isNumeric()) {
            if (!args[idx].isEmpty())
                scene.setProperty(sid, "CData", ensure2DDouble(args[idx], mr), mr);
            ++idx;
        } else if (args[idx].isText()) {
            const keel::String tok = args[idx].toString();
            if (asciiEqualNoCase(tok, "filled")) {
                scene.setProperty(sid, "MarkerFaceColor", Value::fromString("flat", mr), mr);
                ++idx;
            } else if (!(((args.size() - idx) % 2 == 0) && scSchema.findExactNoCase(tok) != nullptr)) {
                ParsedLineSpec ls = parseLineSpec(tok, mr);
                if (ls.valid) {
                    if (!ls.color.empty()) {
                        Value rgb = parseColorSpec(Value::fromString(ls.color, mr), false, false, "CData", mr);
                        scene.setProperty(sid, "CData", rgb, mr);
                    }
                    if (!ls.marker.empty())
                        scene.setProperty(sid, "Marker", Value::fromString(ls.marker, mr), mr);
                    ++idx;
                }
            }
        }
    }
    while (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "filled")) {
            scene.setProperty(sid, "MarkerFaceColor", Value::fromString("flat", mr), mr);
            ++idx;
            continue;
        }
        if (((args.size() - idx) % 2 == 0) && scSchema.findExactNoCase(tok) != nullptr)
            break;
        ParsedLineSpec ls = parseLineSpec(tok, mr);
        if (ls.valid && !ls.marker.empty()) {
            scene.setProperty(sid, "Marker", Value::fromString(ls.marker, mr), mr);
            ++idx;
            continue;
        }
        break;
    }
    if (idx < args.size())
        applyNameValuePairs(scene, sid, args, idx, mr);
    // Keep PolarAxes CLim synced with scalar CData vector
    if (scene.hasNode(sid) && scene.hasProperty(sid, "CData")) {
        const Value cd = scene.getProperty(sid, "CData", mr);
        const Value xd = scene.getProperty(sid, "XData", mr);
        if (cd.isNumeric() && cd.numel() > 1 && cd.numel() == xd.numel() &&
            !(cd.dims().rows() == xd.numel() && cd.dims().cols() == 3)) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto cdv = numkit::coerce::viewDouble(cd, scratch);
            keel::f64 clo = keel::Limits<keel::f64>::infinity();
            keel::f64 chi = -keel::Limits<keel::f64>::infinity();
            for (keel::usize i = 0; i < cdv.size(); ++i) {
                if (keel::is_finite(cdv[i])) {
                    clo = keel::min(clo, cdv[i]);
                    chi = keel::max(chi, cdv[i]);
                }
            }
            if (keel::is_finite(clo) && keel::is_finite(chi) && chi > clo) {
                Value clim = Value::matrix(1, 2, ValueType::DOUBLE, mr);
                clim.dataMut<keel::f64>()[0] = clo;
                clim.dataMut<keel::f64>()[1] = chi;
                scene.setProperty(paxId, "CLim", clim, mr);
            }
        }
    }
    scene.recomputeAxesAutoLimits(paxId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(sid, mr) : Value();
}

void scene_fplot(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true);

    if (idx >= args.size())
        throw Error("fplot: first argument must be a function handle or symbolic expression.",
                    0, 0, "fplot", "", "numkit:graphics:InvalidArgument");
    Value fn;
    bool zeroArgFn = false;
    if (args[idx].isFuncHandle()) {
        fn = args[idx++];
    } else if (args[idx].isObject()
               && (numkit::objects::classNameRef(args[idx]) == "sym" || numkit::objects::classNameRef(args[idx]) == "symfun")) {
        const ExternalFunc *mf = ctx.engine->findExternal("matlabFunction", ctx.env);
        if (!mf) mf = ctx.engine->findExternal("cas.matlabFunction", ctx.env);
        if (!mf) {
            throw Error("fplot: symbolic conversion requires matlabFunction.",
                        0, 0, "fplot", "", "numkit:graphics:InvalidArgument");
        }
        // Check if expression has 0 symbolic variables (constant sym).
        if (const ExternalFunc *svf = ctx.engine->findExternal("symvar", ctx.env)) {
            Value svOut[1];
            (*svf)(keel::ArrayRef<Value>(&args[idx], 1), 1, keel::MutArrayRef<Value>(svOut, 1), ctx);
            if (svOut[0].isEmpty())
                zeroArgFn = true;
        }
        Value mfOut[1];
        (*mf)(keel::ArrayRef<Value>(&args[idx], 1), 1, keel::MutArrayRef<Value>(mfOut, 1), ctx);
        fn = keel::move(mfOut[0]);
        ++idx;
    } else if (args[idx].isText()) {
        const keel::String expr = args[idx++].toString();
        const ExternalFunc *s2f = ctx.engine->findExternal("str2func", ctx.env);
        if (s2f) {
            keel::String body(mr);
            if (expr.find('@') == keel::kInvalidIndex && expr.find('(') != keel::kInvalidIndex) {
                body.append("@(x) ");
                body.append(expr);
            } else {
                body.append(expr);
            }
            Value sArg = Value::fromString(body, mr);
            Value sOut[1];
            (*s2f)(keel::ArrayRef<Value>(&sArg, 1), 1, keel::MutArrayRef<Value>(sOut, 1), ctx);
            fn = keel::move(sOut[0]);
        }
    }
    if (!fn.isFuncHandle())
        throw Error("fplot: first argument must be a function handle.", 0, 0, "fplot", "", "numkit:graphics:InvalidArgument");

    keel::f64 lo = -5.0, hi = 5.0;
    if (idx < args.size() && args[idx].isNumeric() && args[idx].numel() >= 2) {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> limv = numkit::coerce::viewDouble(args[idx], scratch);
        lo = limv[0];
        hi = limv[1];
        ++idx;
    }

    constexpr keel::usize kN = 101;
    Value xv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    Value yv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < kN; ++i) {
        const keel::f64 x = lo + (hi - lo) * keel::as<keel::f64>(i) / keel::as<keel::f64>(kN - 1);
        xv.dataMut<keel::f64>()[i] = x;
        const Value argArr[1] = {Value::scalar(x, mr)};
        const Value yRes = zeroArgFn
            ? ctx.engine->callFunctionHandle(fn, keel::ArrayRef<Value>())
            : ctx.engine->callFunctionHandle(fn, keel::ArrayRef<Value>(argArr, 1));
        keel::f64 yScalar = keel::kNaN;
        if (yRes.isNumeric() && !yRes.isEmpty()) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            yScalar = numkit::coerce::viewDouble(yRes, scratch)[0];
        }
        yv.dataMut<keel::f64>()[i] = yScalar;
    }

    const NodeId lid = scene.createChartNode(ClassId::Line, axId, true);
    if (scene.hasNode(lid)) {
        scene.seedProperty(lid, "XData", keel::move(xv), mr);
        scene.seedProperty(lid, "YData", keel::move(yv), mr);
    }
    const ClassSchema &lSchema = schemaFor(ClassId::Line);
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (!(((args.size() - idx) % 2 == 0) && lSchema.findExactNoCase(tok) != nullptr)) {
            ParsedLineSpec ls = parseLineSpec(tok, mr);
            if (ls.valid) { applyLineSpecToNode(scene, lid, ls, mr); ++idx; }
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, lid, args, idx, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(lid, mr) : Value();
}


constexpr SceneBuiltinEntry kEntries[] = {
    {"image",   "image",        &scene_image},
    {"image",   "imagesc",      &scene_imagesc},
    {"line",    "animatedline", &scene_animatedline},
    {"line",    "addpoints",    &scene_addpoints},
    {"line",    "getpoints",    &scene_getpoints},
    {"line",    "clearpoints",  &scene_clearpoints},
    {"polar",   "polarplot",    &scene_polarplot},
    {"polar",   "polarscatter", &scene_polarscatter},

    {"layout",  "annotation",   &scene_annotation},
    {"line",    "fplot",        &scene_fplot},
};

} // anonymous namespace

void registerChartsImagePolarFplot(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
