// src/register/charts_pie_slice_light.cpp
#include "register/charts/charts_common.hpp"

#include <keel/arena.h>
#include <keel/array.h>
#include <keel/format.h>
#include <keel/math.h>
#include <numkit/math.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/subscripts.hpp>

namespace numkit::gfx::detail {

namespace {

void scene_pie(keel::ArrayRef<Value> args, keel::usize nargout,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, false);

    if (idx >= args.size() || !args[idx].isNumeric()) {
        outs[0] = Value();
        return;
    }
    const Value &xVal = args[idx++];
    const keel::usize n = xVal.numel();
    keel::Array<keel::f64> vals(mr);
    vals.reserve(n);
    keel::f64 total = 0.0;
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> xvData = numkit::coerce::viewDouble(xVal, scratch);
    for (keel::usize i = 0; i < n; ++i) {
        const keel::f64 v = xvData[i];
        vals.push_back(v > 0.0 && keel::is_finite(v) ? v : 0.0);
        if (v > 0.0 && keel::is_finite(v))
            total += v;
    }
    const keel::f64 denom = (total > 1.0) ? total : 1.0;

    keel::Array<keel::f64> explode(n, 0.0, mr);
    keel::Array<keel::String> customLabels(mr);
    while (idx < args.size()) {
        if (args[idx].isNumeric() || args[idx].isLogical()) {
            const keel::ArrayRef<keel::f64> ev = numkit::coerce::viewDouble(args[idx], scratch);
            for (keel::usize i = 0; i < n && i < ev.size(); ++i)
                explode[i] = ev[i] != 0.0 ? 0.1 : 0.0;
        } else if (args[idx].isCell()) {
            for (keel::usize i = 0; i < args[idx].numel(); ++i)
                customLabels.push_back(numkit::cells::at(args[idx], i).toString());
        } else if (args[idx].isString()) {
            for (keel::usize i = 0; i < args[idx].numel(); ++i)
                customLabels.push_back(elemAt(args[idx], i).toString());
        }
        ++idx;
    }

    keel::f64 theta0 = 0.5 * keel::kPi;
    keel::Array<NodeId> created(mr);
    keel::usize labelIdx = 0;

    for (keel::usize i = 0; i < n; ++i) {
        if (vals[i] <= 0.0) {
            ++labelIdx;
            continue;
        }
        const keel::f64 frac = vals[i] / denom;
        const keel::f64 dTheta = 2.0 * keel::kPi * frac;
        const keel::f64 theta1 = theta0 + dTheta;
        const keel::f64 mid = 0.5 * (theta0 + theta1);
        const keel::f64 offX = explode[i] * keel::cos(mid);
        const keel::f64 offY = explode[i] * keel::sin(mid);

        // Build sector polygon (center + arc points + closing center), matching R2025b pie vertex count (max(1, ceil(100*frac)) + 3).
        const keel::usize nSteps = keel::max<keel::usize>(1, keel::as<keel::usize>(keel::ceil(frac * 100.0)));
        const keel::usize nPts = nSteps + 3;
        Value xv = Value::matrix(nPts, 1, ValueType::DOUBLE, mr);
        Value yv = Value::matrix(nPts, 1, ValueType::DOUBLE, mr);
        xv.dataMut<keel::f64>()[0] = offX;
        yv.dataMut<keel::f64>()[0] = offY;
        for (keel::usize k = 0; k <= nSteps; ++k) {
            const keel::f64 ang = theta0 + dTheta * keel::as<keel::f64>(k) / keel::as<keel::f64>(nSteps);
            xv.dataMut<keel::f64>()[k + 1] = offX + keel::cos(ang);
            yv.dataMut<keel::f64>()[k + 1] = offY + keel::sin(ang);
        }
        xv.dataMut<keel::f64>()[nPts - 1] = offX;
        yv.dataMut<keel::f64>()[nPts - 1] = offY;

        Value cd = Value::matrix(nPts, 1, ValueType::DOUBLE, mr);
        for (keel::usize k = 0; k < nPts; ++k)
            cd.dataMut<keel::f64>()[k] = keel::as<keel::f64>(i + 1);
        const NodeId pid = scene.createChartNode(ClassId::Patch, axId, false);
        if (scene.hasNode(pid)) {
            scene.seedProperty(pid, "XData", keel::move(xv), mr);
            scene.seedProperty(pid, "YData", keel::move(yv), mr);
            scene.seedProperty(pid, "CData", keel::move(cd), mr);
            scene.seedProperty(pid, "FaceColor", Value::fromString("flat", mr), mr);
        }
        scene.syncPatchVerticesAndData(pid, "XData", mr);
        created.push_back(pid);

        keel::String lbl = (labelIdx < customLabels.size())
            ? customLabels[labelIdx].clone(mr)
            : keel::format("{}%", keel::as<keel::i32>(keel::round(100.0 * vals[i] / (total > 0.0 ? total : 1.0))));
        const keel::f64 cm = keel::cos(mid);
        const keel::f64 sm = keel::sin(mid);
        const NodeId tid = scene.createText(axId, offX + 1.08 * cm, offY + 1.08 * sm, 0.0, lbl);
        if (scene.hasNode(tid)) {
            const keel::StringRef ha = (cm > 0.18) ? "left" : ((cm < -0.18) ? "right" : "center");
            const keel::StringRef va = (sm > 0.65) ? "bottom" : ((sm < -0.65) ? "top" : "middle");
            scene.setProperty(tid, "HorizontalAlignment", Value::fromString(ha, mr), mr);
            scene.setProperty(tid, "VerticalAlignment", Value::fromString(va, mr), mr);
        }
        created.push_back(tid);

        theta0 = theta1;
        ++labelIdx;
    }

    Value lim = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    lim.dataMut<keel::f64>()[0] = -1.35; lim.dataMut<keel::f64>()[1] = 1.35;
    scene.setProperty(axId, "XLim", lim, mr);
    scene.setProperty(axId, "YLim", lim, mr);
    Value dar = Value::matrix(1, 3, ValueType::DOUBLE, mr);
    dar.dataMut<keel::f64>()[0] = 1.0; dar.dataMut<keel::f64>()[1] = 1.0; dar.dataMut<keel::f64>()[2] = 1.0;
    scene.setProperty(axId, "DataAspectRatio", dar, mr);
    Value clim = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    clim.dataMut<keel::f64>()[0] = 1.0; clim.dataMut<keel::f64>()[1] = keel::max(2.0, keel::as<keel::f64>(n));
    scene.setProperty(axId, "CLim", clim, mr);
    Value zlim = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    zlim.dataMut<keel::f64>()[0] = -1.0; zlim.dataMut<keel::f64>()[1] = 1.0;
    scene.setProperty(axId, "ZLim", zlim, mr);
    scene.setProperty(axId, "Box", Value::fromString("off", mr), mr);
    scene.setProperty(axId, "Visible", Value::fromString("off", mr), mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

// ── slice ───────────────────────────────────────────────────────────────

void scene_slice(keel::ArrayRef<Value> args, keel::usize nargout,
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
        if (nums.size() == 7) break;
    }

    const Value *xGrid = nullptr;
    const Value *yGrid = nullptr;
    const Value *zGrid = nullptr;
    const Value *vVol = nullptr;
    const Value *sxVal = nullptr;
    const Value *syVal = nullptr;
    const Value *szVal = nullptr;
    if (nums.size() >= 7) {
        xGrid = nums[0]; yGrid = nums[1]; zGrid = nums[2]; vVol = nums[3];
        sxVal = nums[4]; syVal = nums[5]; szVal = nums[6];
    } else if (nums.size() >= 4) {
        vVol = nums[0]; sxVal = nums[1]; syVal = nums[2]; szVal = nums[3];
    } else {
        outs[0] = Value();
        return;
    }

    const keel::usize ny = vVol->dims().rows();
    const keel::usize nx = vVol->dims().cols();
    const keel::usize nz = (vVol->dims().ndim() >= 3) ? vVol->dims().dim(2) : 1;
    if (ny == 0 || nx == 0 || nz == 0) {
        outs[0] = Value();
        return;
    }

    auto scratch = keel::get_scratch(mr);
    const auto xgv = (xGrid && !xGrid->isEmpty()) ? numkit::coerce::viewDouble(*xGrid, scratch) : keel::ArrayRef<keel::f64>{};
    const auto ygv = (yGrid && !yGrid->isEmpty()) ? numkit::coerce::viewDouble(*yGrid, scratch) : keel::ArrayRef<keel::f64>{};
    const auto zgv = (zGrid && !zGrid->isEmpty()) ? numkit::coerce::viewDouble(*zGrid, scratch) : keel::ArrayRef<keel::f64>{};
    const auto vvv = numkit::coerce::viewDouble(*vVol, scratch);
    const auto sxv = (sxVal && !sxVal->isEmpty()) ? numkit::coerce::viewDouble(*sxVal, scratch) : keel::ArrayRef<keel::f64>{};
    const auto syv = (syVal && !syVal->isEmpty()) ? numkit::coerce::viewDouble(*syVal, scratch) : keel::ArrayRef<keel::f64>{};
    const auto szv = (szVal && !szVal->isEmpty()) ? numkit::coerce::viewDouble(*szVal, scratch) : keel::ArrayRef<keel::f64>{};

    // Extract 1-D coordinate vectors xv(nx), yv(ny), zv(nz) from 3-D meshgrid or 1-D defaults.
    keel::Array<keel::f64> xv(nx, 0.0, mr), yv(ny, 0.0, mr), zv(nz, 0.0, mr);
    for (keel::usize c = 0; c < nx; ++c)
        xv[c] = (xgv.size() >= ny * nx) ? xgv[c * ny] : keel::as<keel::f64>(c + 1);
    for (keel::usize r = 0; r < ny; ++r)
        yv[r] = (ygv.size() >= ny) ? ygv[r] : keel::as<keel::f64>(r + 1);
    for (keel::usize k = 0; k < nz; ++k)
        zv[k] = (zgv.size() >= ny * nx * nz) ? zgv[k * ny * nx] : keel::as<keel::f64>(k + 1);

    auto findBracket = [](const keel::Array<keel::f64> &axis, keel::f64 val,
                          keel::usize &i0, keel::usize &i1, keel::f64 &t) -> bool {
        const keel::usize m = axis.size();
        if (m == 0) return false;
        if (m == 1) { i0 = i1 = 0; t = 0.0; return keel::abs(val - axis[0]) <= 1e-9; }
        const bool asc = axis[m - 1] >= axis[0];
        const keel::f64 lo = asc ? axis[0] : axis[m - 1];
        const keel::f64 hi = asc ? axis[m - 1] : axis[0];
        if (val < lo - 1e-12 || val > hi + 1e-12)
            return false;
        for (keel::usize i = 0; i + 1 < m; ++i) {
            const keel::f64 a = axis[i], b = axis[i + 1];
            const bool inside = asc ? (val >= a - 1e-12 && val <= b + 1e-12)
                                    : (val <= a + 1e-12 && val >= b - 1e-12);
            if (inside) {
                i0 = i; i1 = i + 1;
                const keel::f64 d = b - a;
                t = (keel::abs(d) > 1e-30) ? (val - a) / d : 0.0;
                if (t < 0.0) t = 0.0;
                if (t > 1.0) t = 1.0;
                return true;
            }
        }
        return false;
    };

    auto vAt = [&](keel::usize r, keel::usize c, keel::usize k) -> keel::f64 {
        return vvv[r + c * ny + k * ny * nx];
    };

    keel::Array<NodeId> created(mr);
    auto emitSurface = [&](Value xd, Value yd, Value zd, Value cd) {
        const NodeId sid = scene.createChartNode(ClassId::Surface, axId, false);
        if (scene.hasNode(sid)) {
            scene.seedProperty(sid, "XData", keel::move(xd), mr);
            scene.seedProperty(sid, "YData", keel::move(yd), mr);
            scene.seedProperty(sid, "ZData", keel::move(zd), mr);
            scene.seedProperty(sid, "CData", keel::move(cd), mr);
        }
        created.push_back(sid);
    };

    // Constant-X slices: ny x nz surfaces
    if (!sxv.empty()) {
        for (keel::usize si = 0; si < sxv.size(); ++si) {
            const keel::f64 x0 = sxv[si];
            keel::usize c0 = 0, c1 = 0;
            keel::f64 t = 0.0;
            const bool ok = findBracket(xv, x0, c0, c1, t);
            Value xd = Value::matrix(ny, nz, ValueType::DOUBLE, mr);
            Value yd = Value::matrix(ny, nz, ValueType::DOUBLE, mr);
            Value zd = Value::matrix(ny, nz, ValueType::DOUBLE, mr);
            Value cd = Value::matrix(ny, nz, ValueType::DOUBLE, mr);
            for (keel::usize k = 0; k < nz; ++k) {
                for (keel::usize r = 0; r < ny; ++r) {
                    const keel::usize o = r + k * ny;
                    xd.dataMut<keel::f64>()[o] = x0;
                    yd.dataMut<keel::f64>()[o] = yv[r];
                    zd.dataMut<keel::f64>()[o] = zv[k];
                    cd.dataMut<keel::f64>()[o] = ok ? ((1.0 - t) * vAt(r, c0, k) + t * vAt(r, c1, k)) : keel::kNaN;
                }
            }
            emitSurface(keel::move(xd), keel::move(yd), keel::move(zd), keel::move(cd));
        }
    }
    // Constant-Y slices: nx x nz surfaces
    if (!syv.empty()) {
        for (keel::usize si = 0; si < syv.size(); ++si) {
            const keel::f64 y0 = syv[si];
            keel::usize r0 = 0, r1 = 0;
            keel::f64 t = 0.0;
            const bool ok = findBracket(yv, y0, r0, r1, t);
            Value xd = Value::matrix(nx, nz, ValueType::DOUBLE, mr);
            Value yd = Value::matrix(nx, nz, ValueType::DOUBLE, mr);
            Value zd = Value::matrix(nx, nz, ValueType::DOUBLE, mr);
            Value cd = Value::matrix(nx, nz, ValueType::DOUBLE, mr);
            for (keel::usize k = 0; k < nz; ++k) {
                for (keel::usize c = 0; c < nx; ++c) {
                    const keel::usize o = c + k * nx;
                    xd.dataMut<keel::f64>()[o] = xv[c];
                    yd.dataMut<keel::f64>()[o] = y0;
                    zd.dataMut<keel::f64>()[o] = zv[k];
                    cd.dataMut<keel::f64>()[o] = ok ? ((1.0 - t) * vAt(r0, c, k) + t * vAt(r1, c, k)) : keel::kNaN;
                }
            }
            emitSurface(keel::move(xd), keel::move(yd), keel::move(zd), keel::move(cd));
        }
    }
    // Constant-Z slices: ny x nx surfaces
    if (!szv.empty()) {
        for (keel::usize si = 0; si < szv.size(); ++si) {
            const keel::f64 z0 = szv[si];
            keel::usize k0 = 0, k1 = 0;
            keel::f64 t = 0.0;
            const bool ok = findBracket(zv, z0, k0, k1, t);
            Value xd = Value::matrix(ny, nx, ValueType::DOUBLE, mr);
            Value yd = Value::matrix(ny, nx, ValueType::DOUBLE, mr);
            Value zd = Value::matrix(ny, nx, ValueType::DOUBLE, mr);
            Value cd = Value::matrix(ny, nx, ValueType::DOUBLE, mr);
            for (keel::usize c = 0; c < nx; ++c) {
                for (keel::usize r = 0; r < ny; ++r) {
                    const keel::usize o = r + c * ny;
                    xd.dataMut<keel::f64>()[o] = xv[c];
                    yd.dataMut<keel::f64>()[o] = yv[r];
                    zd.dataMut<keel::f64>()[o] = z0;
                    cd.dataMut<keel::f64>()[o] = ok ? ((1.0 - t) * vAt(r, c, k0) + t * vAt(r, c, k1)) : keel::kNaN;
                }
            }
            emitSurface(keel::move(xd), keel::move(yd), keel::move(zd), keel::move(cd));
        }
    }

    Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
    scene.setProperty(axId, "View", vw, mr);
    if (!scene.isHoldOn(axId)) {
        scene.setProperty(axId, "XGrid", Value::fromString("on", mr), mr);
        scene.setProperty(axId, "YGrid", Value::fromString("on", mr), mr);
        scene.setProperty(axId, "ZGrid", Value::fromString("on", mr), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

// ── light / camlight ────────────────────────────────────────────────────

void scene_light(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, false, false);
    const NodeId lid = scene.createChartNode(ClassId::Light, axId, false);
    if (idx < args.size())
        applyNameValuePairs(scene, lid, args, idx, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(lid, mr) : Value();
}

void scene_camlight(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, false, false);
    const NodeId lid = scene.createChartNode(ClassId::Light, axId, false);
    keel::f64 px = 1.0, py = 0.0, pz = 1.0;
    keel::String style = keel::String::from("infinite", mr);
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx++].toString();
        if (asciiEqualNoCase(tok, "left"))           { px = -1.0; py = 0.5; pz = 1.0; }
        else if (asciiEqualNoCase(tok, "right"))     { px =  1.0; py = 0.5; pz = 1.0; }
        else if (asciiEqualNoCase(tok, "headlight")) { px =  0.0; py = 0.0; pz = 1.0; }
    } else if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
        const keel::f64 az = keel::deg_to_rad(args[idx++].toScalar());
        const keel::f64 el = keel::deg_to_rad(args[idx++].toScalar());
        px = keel::cos(el) * keel::sin(az);
        py = -keel::cos(el) * keel::cos(az);
        pz = keel::sin(el);
    }
    if (idx < args.size() && args[idx].isText()) {
        const keel::String st = args[idx++].toString();
        if (asciiEqualNoCase(st, "local") || asciiEqualNoCase(st, "infinite"))
            style = st.clone(mr);
    }
    Value pos = Value::matrix(1, 3, ValueType::DOUBLE, mr);
    pos.dataMut<keel::f64>()[0] = px; pos.dataMut<keel::f64>()[1] = py; pos.dataMut<keel::f64>()[2] = pz;
    scene.setProperty(lid, "Position", keel::move(pos), mr);
    scene.setProperty(lid, "Style", Value::fromString(style, mr), mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(lid, mr) : Value();
}


constexpr SceneBuiltinEntry kEntries[] = {
    {"bar",     "pie",          &scene_pie},
    {"bar",     "pie3",         &scene_pie},
    {"surface", "slice",        &scene_slice},
    {"surface", "light",        &scene_light},
    {"surface", "camlight",     &scene_camlight},
};

} // anonymous namespace

void registerChartsPieSliceLight(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
