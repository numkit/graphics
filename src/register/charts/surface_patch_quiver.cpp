// src/register/charts_surface_patch_quiver.cpp
#include "register/charts/charts_common.hpp"

#include <keel/arena.h>
#include <keel/array.h>
#include <keel/math.h>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx::detail {

namespace {

void surfaceCore(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx,
                 bool isMesh, bool isPcolor, bool clearOnReplace, bool withContour = false)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    NodeId explicitParent = kInvalidNodeId;
    const NodeId leadingAx = resolvePlotTargetAxes(scene, args, idx, &explicitParent);
    const bool is3DSurf = !isPcolor;
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, clearOnReplace, is3DSurf);
    const NodeId createParent = (explicitParent != kInvalidNodeId
                                 && (scene.classOf(explicitParent) == ClassId::Group
                                     || scene.classOf(explicitParent) == ClassId::HgTransform))
                                    ? explicitParent : axId;

    keel::Array<const Value *> nums(mr);
    while (idx < args.size() && args[idx].isNumeric()) {
        nums.push_back(&args[idx++]);
        if (nums.size() == 4) break;
    }

    Value xd, yd, zd, cd;
    if (nums.size() == 1) {
        zd = ensure2DDouble(*nums[0], mr);
        cd = zd;
        xd = makeRange1N(zd.dims().cols(), mr);
        yd = makeRange1N(zd.dims().rows(), mr);
    } else if (nums.size() == 2) {
        zd = ensure2DDouble(*nums[0], mr);
        cd = ensure2DDouble(*nums[1], mr);
        xd = makeRange1N(zd.dims().cols(), mr);
        yd = makeRange1N(zd.dims().rows(), mr);
    } else if (nums.size() >= 3) {
        xd = ensure2DDouble(*nums[0], mr);
        yd = ensure2DDouble(*nums[1], mr);
        zd = ensure2DDouble(*nums[2], mr);
        cd = (nums.size() >= 4) ? ensure2DDouble(*nums[3], mr) : zd;
    }
    if (isPcolor && !zd.isEmpty()) {
        cd = zd;
        zd = Value::matrix(zd.dims().rows(), zd.dims().cols(), ValueType::DOUBLE, mr);
    }

    const NodeId sid = scene.createChartNode(ClassId::Surface, createParent, false);
    if (scene.hasNode(sid)) {
        if (!xd.isEmpty()) scene.seedProperty(sid, "XData", xd, mr);
        if (!yd.isEmpty()) scene.seedProperty(sid, "YData", yd, mr);
        if (!zd.isEmpty()) scene.seedProperty(sid, "ZData", zd, mr);
        if (!cd.isEmpty()) scene.seedProperty(sid, "CData", cd, mr);
        if (isMesh) {
            Value w = Value::matrix(1, 3, ValueType::DOUBLE, mr);
            w.dataMut<keel::f64>()[0] = 1.0; w.dataMut<keel::f64>()[1] = 1.0; w.dataMut<keel::f64>()[2] = 1.0;
            scene.seedProperty(sid, "FaceColor", keel::move(w), mr);
            scene.seedProperty(sid, "EdgeColor", Value::fromString("flat", mr), mr);
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, sid, args, idx, mr);

    NodeId cid = kInvalidNodeId;
    if (withContour && !zd.isEmpty()) {
        cid = scene.createChartNode(ClassId::Contour, axId, false);
        if (scene.hasNode(cid)) {
            if (!xd.isEmpty()) scene.seedProperty(cid, "XData", xd, mr);
            if (!yd.isEmpty()) scene.seedProperty(cid, "YData", yd, mr);
            scene.seedProperty(cid, "ZData", zd, mr);
            scene.seedProperty(cid, "ZLocation", Value::fromString("zmin", mr), mr);
            // Compute auto nice LevelList & LevelStep matching contourCore.
            keel::f64 zmin = keel::Limits<keel::f64>::infinity();
            keel::f64 zmax = -keel::Limits<keel::f64>::infinity();
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> zdv = numkit::coerce::viewDouble(zd, scratch);
            for (keel::usize i = 0; i < zdv.size(); ++i) {
                const keel::f64 v = zdv[i];
                if (keel::is_finite(v)) { zmin = keel::min(zmin, v); zmax = keel::max(zmax, v); }
            }
            if (keel::is_finite(zmin) && keel::is_finite(zmax) && zmax > zmin) {
                const keel::f64 raw = (zmax - zmin) / 12.0;
                const keel::f64 p10 = keel::pow(10.0, keel::floor(keel::log10(raw)));
                const keel::f64 frac = raw / p10;
                const keel::f64 mult = (frac <= 1.0 + 1e-12) ? 1.0
                                     : (frac <= 2.0 + 1e-12) ? 2.0
                                     : (frac <= 5.0 + 1e-12) ? 5.0
                                                             : 10.0;
                const keel::f64 step = mult * p10;
                keel::f64 first = keel::ceil(zmin / step - 1e-12) * step;
                if (zmin == 0.0 && keel::abs(first) <= 1e-12 * step)
                    first = step;
                const keel::f64 last = keel::floor(zmax / step + 1e-12) * step;
                keel::Array<keel::f64> lv(mr);
                for (keel::i32 k = 0; k < 256; ++k) {
                    const keel::f64 val = first + keel::as<keel::f64>(k) * step;
                    if (val > last + 1e-9 * step) break;
                    lv.push_back(keel::abs(val) < 1e-12 * step ? 0.0 : val);
                }
                if (!lv.empty()) {
                    Value ll = Value::matrix(1, lv.size(), ValueType::DOUBLE, mr);
                    for (keel::usize k = 0; k < lv.size(); ++k) ll.dataMut<keel::f64>()[k] = lv[k];
                    scene.seedProperty(cid, "LevelList", keel::move(ll), mr);
                    scene.seedProperty(cid, "LevelStep", Value::scalar(step, mr), mr);
                }
            }
        }
    }

    if (!isPcolor && clearOnReplace) {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
        scene.setProperty(axId, "View", vw, mr);
        if (!scene.isHoldOn(axId)) {
            scene.setProperty(axId, "XGrid", Value::fromString("on", mr), mr);
            scene.setProperty(axId, "YGrid", Value::fromString("on", mr), mr);
            scene.setProperty(axId, "ZGrid", Value::fromString("on", mr), mr);
        }
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    if (nargout >= 1) {
        if (cid != kInvalidNodeId) {
            const NodeId pair[2] = {sid, cid};
            outs[0] = scene.makeHandleColumn(keel::ArrayRef<NodeId>(pair, 2), mr);
        } else {
            outs[0] = scene.makeHandleValue(sid, mr);
        }
    } else {
        outs[0] = Value();
    }
}

void scene_surf(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ surfaceCore(a, no, o, c, false, false, true, false); }
void scene_mesh(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ surfaceCore(a, no, o, c, true, false, true, false); }
void scene_surfc(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ surfaceCore(a, no, o, c, false, false, true, true); }
void scene_meshc(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ surfaceCore(a, no, o, c, true, false, true, true); }
void scene_pcolor(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ surfaceCore(a, no, o, c, false, true, true); }
void scene_surface(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ surfaceCore(a, no, o, c, false, false, false); }

// ── patch / fill / fill3 ────────────────────────────────────────────────

void patchCore(keel::ArrayRef<Value> args, keel::usize nargout,
               keel::MutArrayRef<Value> outs, CallContext &ctx, bool is3D, bool clearOnReplace)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    NodeId explicitParent = kInvalidNodeId;
    const NodeId leadingAx = resolvePlotTargetAxes(scene, args, idx, &explicitParent);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, clearOnReplace, is3D);
    const NodeId createParent = (explicitParent != kInvalidNodeId
                                 && (scene.classOf(explicitParent) == ClassId::Group
                                     || scene.classOf(explicitParent) == ClassId::HgTransform))
                                    ? explicitParent : axId;

    const NodeId pid = scene.createChartNode(ClassId::Patch, createParent, false);
    if (idx < args.size() && isPlottableCoord(args[idx])) {
        const Value xd = ensure2DDouble(args[idx++], mr);
        Value yd, zd;
        if (idx < args.size() && isPlottableCoord(args[idx]))
            yd = ensure2DDouble(args[idx++], mr);
        if (is3D && idx < args.size() && isPlottableCoord(args[idx]))
            zd = ensure2DDouble(args[idx++], mr);
        else if (!is3D && idx + 1 < args.size() && isPlottableCoord(args[idx])
                 && (args[idx + 1].isText() || args[idx + 1].isNumeric())) {
            // patch(X, Y, Z, C): distinguish Z from 3-element RGB triplet C followed by NV pairs
            const bool looksLikeRgbBeforeNV = (args[idx].numel() == 3 && xd.numel() != 3)
                || (args[idx].numel() == 3 && ((args.size() - idx - 1) % 2 == 0)
                    && args[idx + 1].isText()
                    && schemaFor(ClassId::Patch).findExactNoCase(args[idx + 1].toString()) != nullptr);
            if (!looksLikeRgbBeforeNV && args[idx].numel() == xd.numel())
                zd = ensure2DDouble(args[idx++], mr);
        }
        if (scene.hasNode(pid)) {
            scene.seedProperty(pid, "XData", xd, mr);
            if (!yd.isEmpty()) scene.seedProperty(pid, "YData", yd, mr);
            if (!zd.isEmpty()) scene.seedProperty(pid, "ZData", zd, mr);
        }
        scene.syncPatchVerticesAndData(pid, "XData", mr);

        // Optional color C
        const ClassSchema &pSchema = schemaFor(ClassId::Patch);
        if (idx < args.size()) {
            if (args[idx].isText()) {
                const keel::String tok = args[idx].toString();
                if (!(((args.size() - idx) % 2 == 0) && pSchema.findExactNoCase(tok) != nullptr)) {
                    scene.setProperty(pid, "FaceColor", args[idx++], mr);
                }
            } else if (args[idx].isNumeric()) {
                if (args[idx].numel() == 3)
                    scene.setProperty(pid, "FaceColor", args[idx++], mr);
                else
                    scene.setProperty(pid, "CData", ensure2DDouble(args[idx++], mr), mr);
            }
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, pid, args, idx, mr);
    if (is3D) {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
        scene.setProperty(axId, "View", vw, mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(pid, mr) : Value();
}

void scene_patch(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ patchCore(a, no, o, c, false, false); }
void scene_fill(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ patchCore(a, no, o, c, false, true); }
void scene_fill3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ patchCore(a, no, o, c, true, true); }

// ── quiver / quiver3 ────────────────────────────────────────────────────

void quiverCore(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx, bool is3D)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, is3D);

    keel::Array<const Value *> nums(mr);
    while (idx < args.size() && args[idx].isNumeric()) {
        nums.push_back(&args[idx++]);
        if (nums.size() == (is3D ? 6u : 4u)) break;
    }

    Value xd, yd, zd, ud, vd, wd;
    if (!is3D) {
        if (nums.size() == 2) {
            ud = ensure2DDouble(*nums[0], mr);
            vd = ensure2DDouble(*nums[1], mr);
            xd = makeRange1N(ud.numel(), mr);
            yd = makeRange1N(ud.numel(), mr);
        } else if (nums.size() >= 4) {
            xd = ensure2DDouble(*nums[0], mr);
            yd = ensure2DDouble(*nums[1], mr);
            ud = ensure2DDouble(*nums[2], mr);
            vd = ensure2DDouble(*nums[3], mr);
        }
    } else if (nums.size() >= 6) {
        xd = ensure2DDouble(*nums[0], mr);
        yd = ensure2DDouble(*nums[1], mr);
        zd = ensure2DDouble(*nums[2], mr);
        ud = ensure2DDouble(*nums[3], mr);
        vd = ensure2DDouble(*nums[4], mr);
        wd = ensure2DDouble(*nums[5], mr);
    }

    const NodeId qid = scene.createChartNode(ClassId::Quiver, axId, true);
    if (scene.hasNode(qid)) {
        if (!xd.isEmpty()) scene.seedProperty(qid, "XData", xd, mr);
        if (!yd.isEmpty()) scene.seedProperty(qid, "YData", yd, mr);
        if (!zd.isEmpty()) scene.seedProperty(qid, "ZData", zd, mr);
        if (!ud.isEmpty()) scene.seedProperty(qid, "UData", ud, mr);
        if (!vd.isEmpty()) scene.seedProperty(qid, "VData", vd, mr);
        if (!wd.isEmpty()) scene.seedProperty(qid, "WData", wd, mr);
    }
    // Optional numeric scale argument (scale == 0 disables AutoScale)
    if (idx < args.size() && args[idx].isNumeric() && args[idx].numel() == 1) {
        const keel::f64 sc = args[idx++].toScalar();
        if (sc == 0.0) {
            scene.setProperty(qid, "AutoScale", Value::fromString("off", mr), mr);
        } else {
            scene.setProperty(qid, "AutoScale", Value::fromString("on", mr), mr);
            scene.setProperty(qid, "AutoScaleFactor", Value::scalar(sc, mr), mr);
        }
    }
    // Optional 'filled' and/or LineSpec before Name-Value pairs
    const ClassSchema &qSchema = schemaFor(ClassId::Quiver);
    while (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "filled")) {
            scene.setProperty(qid, "MarkerFaceColor", scene.getProperty(qid, "Color", mr), mr);
            ++idx;
            continue;
        }
        if (((args.size() - idx) % 2 == 0) && qSchema.findExactNoCase(tok) != nullptr)
            break;
        ParsedLineSpec ls = parseLineSpec(tok, mr);
        if (ls.valid) {
            applyLineSpecToNode(scene, qid, ls, mr);
            ++idx;
            continue;
        }
        break;
    }
    if (idx < args.size())
        applyNameValuePairs(scene, qid, args, idx, mr);
    if (is3D) {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
        scene.setProperty(axId, "View", vw, mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(qid, mr) : Value();
}

void scene_quiver(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ quiverCore(a, no, o, c, false); }
void scene_quiver3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ quiverCore(a, no, o, c, true); }

void scene_waterfall(keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, true);

    keel::Array<const Value *> nums(mr);
    while (idx < args.size() && args[idx].isNumeric()) {
        nums.push_back(&args[idx++]);
        if (nums.size() == 4) break;
    }
    Value xd, yd, zd;
    if (nums.size() == 1 || nums.size() == 2) {
        zd = ensure2DDouble(*nums[0], mr);
        xd = makeRange1N(zd.dims().cols(), mr);
        yd = makeRange1N(zd.dims().rows(), mr);
    } else if (nums.size() >= 3) {
        xd = ensure2DDouble(*nums[0], mr);
        yd = ensure2DDouble(*nums[1], mr);
        zd = ensure2DDouble(*nums[2], mr);
    }

    const NodeId pid = scene.createChartNode(ClassId::Patch, axId, false);
    if (!zd.isEmpty()) {
        const keel::usize R = zd.dims().rows();
        const keel::usize C = zd.dims().cols();
        const bool xGrid = (xd.dims().rows() == R && xd.dims().cols() == C);
        const bool yGrid = (yd.dims().rows() == R && yd.dims().cols() == C);
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> xdv = numkit::coerce::viewDouble(xd, scratch);
        const keel::ArrayRef<keel::f64> ydv = numkit::coerce::viewDouble(yd, scratch);
        const keel::ArrayRef<keel::f64> zdv = numkit::coerce::viewDouble(zd, scratch);
        keel::f64 zBase = keel::Limits<keel::f64>::infinity();
        keel::f64 zMax = -keel::Limits<keel::f64>::infinity();
        for (keel::usize i = 0; i < zdv.size(); ++i) {
            const keel::f64 v = zdv[i];
            if (keel::is_finite(v)) {
                zBase = keel::min(zBase, v);
                zMax = keel::max(zMax, v);
            }
        }
        if (!keel::is_finite(zBase)) zBase = 0.0;
        if (!keel::is_finite(zMax) || zMax <= zBase) zMax = zBase + 1.0;

        // Clean (C + 2)-vertex non-degenerate curtain polygon per row with per-vertex Z coloring.
        const keel::usize ptsPerRow = C + 2;
        const keel::usize totalV = R * ptsPerRow;
        Value verts = Value::matrix(totalV, 3, ValueType::DOUBLE, mr);
        Value faces = Value::matrix(R, ptsPerRow, ValueType::DOUBLE, mr);
        Value cdata = Value::matrix(totalV, 1, ValueType::DOUBLE, mr);
        keel::f64 *vd = verts.dataMut<keel::f64>();
        keel::f64 *fd = faces.dataMut<keel::f64>();
        keel::f64 *cd = cdata.dataMut<keel::f64>();
        for (keel::usize r = 0; r < R; ++r) {
            auto xOf = [&](keel::usize c) { return xGrid ? xdv[r + c * R] : (c < xdv.size() ? xdv[c] : keel::as<keel::f64>(c + 1)); };
            auto yOf = [&](keel::usize c) { return yGrid ? ydv[r + c * R] : (r < ydv.size() ? ydv[r] : keel::as<keel::f64>(r + 1)); };
            auto setV = [&](keel::usize localIdx, keel::f64 x, keel::f64 y, keel::f64 z) {
                const keel::usize gi = r * ptsPerRow + localIdx;
                vd[gi]              = x;
                vd[gi + totalV]     = y;
                vd[gi + 2 * totalV] = z;
                cd[gi]              = z;
                fd[r + localIdx * R] = keel::as<keel::f64>(gi + 1);
            };
            setV(0, xOf(0), yOf(0), zBase);
            for (keel::usize c = 0; c < C; ++c)
                setV(c + 1, xOf(c), yOf(c), zdv[r + c * R]);
            setV(C + 1, xOf(C - 1), yOf(C - 1), zBase);
            // Suppress bottom horizontal floor-closing edge while keeping curtain vertices finite for hidden-line occlusion.
            cd[r * ptsPerRow + (C + 1)] = keel::Limits<keel::f64>::quiet_nan();
        }
        if (scene.hasNode(pid)) {
            scene.seedProperty(pid, "Vertices", keel::move(verts), mr);
            scene.seedProperty(pid, "Faces", keel::move(faces), mr);
            scene.seedProperty(pid, "FaceVertexCData", keel::move(cdata), mr);
            Value w = Value::matrix(1, 3, ValueType::DOUBLE, mr);
            w.dataMut<keel::f64>()[0] = 1.0;
            w.dataMut<keel::f64>()[1] = 1.0;
            w.dataMut<keel::f64>()[2] = 1.0;
            scene.seedProperty(pid, "FaceColor", keel::move(w), mr);
            scene.seedProperty(pid, "EdgeColor", Value::fromString("flat", mr), mr);
            scene.seedProperty(pid, "Tag", Value::fromString("waterfall", mr), mr);
            Value clim = Value::matrix(1, 2, ValueType::DOUBLE, mr);
            clim.dataMut<keel::f64>()[0] = zBase;
            clim.dataMut<keel::f64>()[1] = zMax;
            scene.setProperty(axId, "CLim", clim, mr);
        }
        scene.syncPatchVerticesAndData(pid, "Vertices", mr);
    }
    if (idx < args.size())
        applyNameValuePairs(scene, pid, args, idx, mr);
    Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
    scene.setProperty(axId, "View", vw, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(pid, mr) : Value();
}


constexpr SceneBuiltinEntry kEntries[] = {
    {"surface", "surf",         &scene_surf},
    {"surface", "mesh",         &scene_mesh},
    {"surface", "surfc",        &scene_surfc},
    {"surface", "meshc",        &scene_meshc},
    {"surface", "waterfall",    &scene_waterfall},
    {"surface", "pcolor",       &scene_pcolor},
    {"surface", "surface",      &scene_surface},
    {"surface", "quiver",       &scene_quiver},
    {"surface", "quiver3",      &scene_quiver3},
    {"bar",     "patch",        &scene_patch},
    {"bar",     "fill",         &scene_fill},
    {"bar",     "fill3",        &scene_fill3},
};

} // anonymous namespace

void registerChartsSurfacePatchQuiver(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
