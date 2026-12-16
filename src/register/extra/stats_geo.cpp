// src/register/extra_stats_geo.cpp
#include "register/extra/extra_common.hpp"

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/math.h>
#include <numkit/math.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/value_factory.hpp>

namespace numkit::gfx::detail {

namespace {

void scene_cdfplot(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty() || args[0].isEmpty()) { outs[0] = Value(); return; }
    keel::Array<keel::f64> xs(mr);
    {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> xv0 = numkit::coerce::viewDouble(args[0], scratch);
        xs.reserve(xv0.size());
        for (keel::usize i = 0; i < xv0.size(); ++i) {
            const keel::f64 v = xv0[i];
            if (keel::is_finite(v)) xs.push_back(v);
        }
    }
    if (xs.empty()) { outs[0] = Value(); return; }
    keel::sort(xs);
    const keel::usize n = xs.size();
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const NodeId sid = scene.createChartNode(ClassId::Stair, axId, true);
    Value xv = Value::matrix(1, n, ValueType::DOUBLE, mr);
    Value yv = Value::matrix(1, n, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < n; ++i) {
        xv.dataMut<keel::f64>()[i] = xs[i];
        yv.dataMut<keel::f64>()[i] = keel::as<keel::f64>(i + 1) / keel::as<keel::f64>(n);
    }
    if (scene.hasNode(sid)) {
        scene.seedProperty(sid, "XData", keel::move(xv), mr);
        scene.seedProperty(sid, "YData", keel::move(yv), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(sid, mr) : Value();
}

void scene_qqplot(keel::ArrayRef<Value> args, keel::usize nargout,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty() || args[0].isEmpty()) { outs[0] = Value(); return; }
    keel::Array<keel::f64> xs(mr);
    {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> xv0 = numkit::coerce::viewDouble(args[0], scratch);
        for (keel::usize i = 0; i < xv0.size(); ++i) {
            const keel::f64 v = xv0[i];
            if (keel::is_finite(v)) xs.push_back(v);
        }
    }
    if (xs.size() < 2) { outs[0] = Value(); return; }
    keel::sort(xs);
    const keel::usize n = xs.size();
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const NodeId dataId = scene.createChartNode(ClassId::Line, axId, true);
    const NodeId refId = scene.createChartNode(ClassId::Line, axId, false);
    Value twoP = Value::forDimsUninit(Dims(1, n), ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < n; ++i)
        twoP.dataMut<keel::f64>()[i] = 2.0 * (keel::as<keel::f64>(i) + 0.5) / keel::as<keel::f64>(n);
    Value xv = numkit::math::erfcinv(twoP, mr);
    keel::f64 *xvd = xv.dataMut<keel::f64>();
    for (keel::usize i = 0; i < n; ++i)
        xvd[i] *= -keel::kSqrt2;
    Value yv = fromRow(xs.as_ref(), mr);
    const keel::f64 q1 = xs[keel::as<keel::usize>(keel::as<keel::f64>(n - 1) * 0.25)];
    const keel::f64 q3 = xs[keel::as<keel::usize>(keel::as<keel::f64>(n - 1) * 0.75)];
    constexpr keel::f64 t1 = -0.67448975019608171, t3 = 0.67448975019608171;
    const keel::f64 slope = (q3 - q1) / (t3 - t1);
    const keel::f64 ic = q1 - slope * t1;
    const keel::f64 tlo = xv.data<keel::f64>()[0], thi = xv.data<keel::f64>()[n - 1];
    Value rx = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    Value ry = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    rx.dataMut<keel::f64>()[0] = tlo; rx.dataMut<keel::f64>()[1] = thi;
    ry.dataMut<keel::f64>()[0] = ic + slope * tlo; ry.dataMut<keel::f64>()[1] = ic + slope * thi;
    if (scene.hasNode(dataId)) {
        scene.seedProperty(dataId, "XData", keel::move(xv), mr);
        scene.seedProperty(dataId, "YData", keel::move(yv), mr);
        scene.seedProperty(dataId, "LineStyle", Value::fromString("none", mr), mr);
        scene.seedProperty(dataId, "Marker", Value::fromString("+", mr), mr);
    }
    if (scene.hasNode(refId)) {
        scene.seedProperty(refId, "XData", keel::move(rx), mr);
        scene.seedProperty(refId, "YData", keel::move(ry), mr);
        scene.seedProperty(refId, "LineStyle", Value::fromString("-.", mr), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    if (nargout >= 1) {
        const NodeId h[2] = {dataId, refId};
        outs[0] = scene.makeHandleColumn(keel::ArrayRef<NodeId>(h, 2), mr);
    } else {
        outs[0] = Value();
    }
}

void scene_pareto(keel::ArrayRef<Value> args, keel::usize nargout,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty() || args[0].isEmpty()) { outs[0] = Value(); return; }
    keel::Array<keel::f64> ys(mr);
    {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> yv0 = numkit::coerce::viewDouble(args[0], scratch);
        for (keel::usize i = 0; i < yv0.size(); ++i) {
            const keel::f64 v = yv0[i];
            if (keel::is_finite(v)) ys.push_back(v);
        }
    }
    if (ys.empty()) { outs[0] = Value(); return; }
    keel::sort(ys.begin(), ys.end(), [](keel::f64 a, keel::f64 b) { return a > b; });
    keel::f64 total = 0.0;
    for (keel::f64 v : ys) total += v;
    if (total == 0.0) total = 1.0;

    const keel::usize n = ys.size();
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const NodeId bid = scene.createChartNode(ClassId::Bar, axId, true);
    const NodeId lid = scene.createChartNode(ClassId::Line, axId, true);
    Value xv = Value::matrix(1, n, ValueType::DOUBLE, mr);
    Value by = Value::matrix(1, n, ValueType::DOUBLE, mr);
    Value ly = Value::matrix(1, n, ValueType::DOUBLE, mr);
    keel::f64 cum = 0.0;
    for (keel::usize i = 0; i < n; ++i) {
        cum += ys[i];
        xv.dataMut<keel::f64>()[i] = keel::as<keel::f64>(i + 1);
        by.dataMut<keel::f64>()[i] = ys[i];
        ly.dataMut<keel::f64>()[i] = 100.0 * cum / total;
    }
    if (scene.hasNode(bid)) {
        scene.seedProperty(bid, "XData", xv, mr);
        scene.seedProperty(bid, "YData", keel::move(by), mr);
    }
    if (scene.hasNode(lid)) {
        scene.seedProperty(lid, "XData", keel::move(xv), mr);
        scene.seedProperty(lid, "YData", keel::move(ly), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    if (nargout >= 1) {
        const NodeId h[2] = {bid, lid};
        outs[0] = scene.makeHandleColumn(keel::ArrayRef<NodeId>(h, 2), mr);
    } else {
        outs[0] = Value();
    }
}

void scene_histfit(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty() || args[0].isEmpty()) { outs[0] = Value(); return; }
    keel::Array<keel::f64> xs(mr);
    {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> xv0 = numkit::coerce::viewDouble(args[0], scratch);
        for (keel::usize i = 0; i < xv0.size(); ++i) {
            const keel::f64 v = xv0[i];
            if (keel::is_finite(v)) xs.push_back(v);
        }
    }
    if (xs.size() < 2) { outs[0] = Value(); return; }
    keel::usize nbins = 10;
    if (args.size() >= 2 && args[1].isNumeric() && args[1].numel() == 1)
        nbins = keel::max<keel::usize>(1, keel::as<keel::usize>(args[1].toScalar()));

    keel::f64 mn = xs[0], mx = xs[0], mean = 0.0;
    for (keel::f64 v : xs) { mn = keel::min(mn, v); mx = keel::max(mx, v); mean += v; }
    mean /= keel::as<keel::f64>(xs.size());
    keel::f64 var = 0.0;
    for (keel::f64 v : xs) var += (v - mean) * (v - mean);
    var /= keel::as<keel::f64>(xs.size() - 1);
    const keel::f64 sd = (var > 0.0) ? keel::sqrt(var) : 1.0;
    keel::f64 bw = (mx - mn) / keel::as<keel::f64>(nbins);
    if (!(bw > 0.0)) bw = 1.0;

    Value bx = Value::matrix(1, nbins, ValueType::DOUBLE, mr);
    Value by = Value::matrix(1, nbins, ValueType::DOUBLE, mr);
    for (keel::usize b = 0; b < nbins; ++b) {
        bx.dataMut<keel::f64>()[b] = mn + bw * (keel::as<keel::f64>(b) + 0.5);
        by.dataMut<keel::f64>()[b] = 0.0;
    }
    for (keel::f64 v : xs) {
        keel::i64 b = keel::as<keel::i64>(keel::floor((v - mn) / bw));
        if (b < 0) b = 0;
        if (keel::as<keel::usize>(b) >= nbins) b = keel::as<keel::i64>(nbins - 1);
        by.dataMut<keel::f64>()[keel::as<keel::usize>(b)] += 1.0;
    }
    constexpr keel::usize kG = 100;
    Value fx = Value::matrix(1, kG, ValueType::DOUBLE, mr);
    Value fy = Value::matrix(1, kG, ValueType::DOUBLE, mr);
    const keel::f64 scale = keel::as<keel::f64>(xs.size()) * bw;
    for (keel::usize g = 0; g < kG; ++g) {
        const keel::f64 xg = mn + (mx - mn) * keel::as<keel::f64>(g) / keel::as<keel::f64>(kG - 1);
        const keel::f64 z = (xg - mean) / sd;
        fx.dataMut<keel::f64>()[g] = xg;
        fy.dataMut<keel::f64>()[g] = scale * keel::exp(-0.5 * z * z) / (sd * keel::kSqrt2Pi);
    }

    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const NodeId bid = scene.createChartNode(ClassId::Bar, axId, true);
    const NodeId lid = scene.createChartNode(ClassId::Line, axId, true);
    if (scene.hasNode(bid)) {
        scene.seedProperty(bid, "XData", keel::move(bx), mr);
        scene.seedProperty(bid, "YData", keel::move(by), mr);
    }
    if (scene.hasNode(lid)) {
        scene.seedProperty(lid, "XData", keel::move(fx), mr);
        scene.seedProperty(lid, "YData", keel::move(fy), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    if (nargout >= 1) {
        const NodeId h[2] = {bid, lid};
        outs[0] = scene.makeHandleColumn(keel::ArrayRef<NodeId>(h, 2), mr);
    } else {
        outs[0] = Value();
    }
}

void scene_spy(keel::ArrayRef<Value> args, keel::usize,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty()) { outs[0] = Value(); return; }
    const Value &M = args[0];
    const keel::usize R = M.dims().rows(), C = M.dims().cols();
    keel::Array<keel::f64> xs(mr), ys(mr);
    {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> mv = numkit::coerce::viewDouble(M, scratch);
        for (keel::usize c = 0; c < C; ++c) {
            for (keel::usize r = 0; r < R; ++r) {
                const keel::f64 v = mv[r + c * R];
                if (v != 0.0 && keel::is_finite(v)) {
                    xs.push_back(keel::as<keel::f64>(c + 1));
                    ys.push_back(keel::as<keel::f64>(r + 1));
                }
            }
        }
    }
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const NodeId lid = scene.createChartNode(ClassId::Line, axId, true);
    Value xv = Value::matrix(1, xs.size(), ValueType::DOUBLE, mr);
    Value yv = Value::matrix(1, ys.size(), ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < xs.size(); ++i) {
        xv.dataMut<keel::f64>()[i] = xs[i];
        yv.dataMut<keel::f64>()[i] = ys[i];
    }
    if (scene.hasNode(lid)) {
        scene.seedProperty(lid, "XData", keel::move(xv), mr);
        scene.seedProperty(lid, "YData", keel::move(yv), mr);
        scene.seedProperty(lid, "LineStyle", Value::fromString("none", mr), mr);
        scene.seedProperty(lid, "Marker", Value::fromString(".", mr), mr);
    }
    scene.setProperty(axId, "YDir", Value::fromString("reverse", mr), mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = Value();
}

void scene_violinplot(keel::ArrayRef<Value> args, keel::usize nargout,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty() || args[0].isEmpty()) { outs[0] = Value(); return; }
    const Value &M = args[0];
    const keel::usize R = keel::max<keel::usize>(1, M.dims().rows());
    const keel::usize C = keel::max<keel::usize>(1, M.dims().cols());
    const bool single = (R == 1 || C == 1);
    const keel::usize nV = single ? 1 : C;
    const keel::usize nPer = single ? M.numel() : R;

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> mv = numkit::coerce::viewDouble(M, scratch);
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    keel::Array<NodeId> created(mr);
    constexpr keel::usize kKdePts = 50;
    for (keel::usize bi = 0; bi < nV; ++bi) {
        keel::Array<keel::f64> col(mr);
        for (keel::usize r = 0; r < nPer; ++r) {
            const keel::f64 v = single ? mv[r] : mv[r + bi * R];
            if (keel::is_finite(v)) col.push_back(v);
        }
        if (col.size() < 2) continue;
        keel::f64 mean = 0.0;
        for (keel::f64 v : col) mean += v;
        mean /= keel::as<keel::f64>(col.size());
        keel::f64 var = 0.0;
        for (keel::f64 v : col) var += (v - mean) * (v - mean);
        var /= keel::as<keel::f64>(col.size() - 1);
        const keel::f64 sd = keel::sqrt(var);
        if (!(sd > 0.0)) continue;
        const keel::f64 bw = 1.06 * sd * keel::pow(keel::as<keel::f64>(col.size()), -0.2);
        keel::sort(col);
        const keel::f64 mn = col.front(), mx = col.back();
        keel::Array<keel::f64> ys(kKdePts, 0.0, mr), den(kKdePts, 0.0, mr);
        keel::f64 maxD = 0.0;
        for (keel::usize g = 0; g < kKdePts; ++g) {
            const keel::f64 y = mn + (mx - mn) * keel::as<keel::f64>(g) / keel::as<keel::f64>(kKdePts - 1);
            keel::f64 s = 0.0;
            for (keel::f64 v : col) {
                const keel::f64 t = (y - v) / bw;
                s += keel::exp(-0.5 * t * t);
            }
            s /= (keel::as<keel::f64>(col.size()) * bw * keel::kSqrt2Pi);
            ys[g] = y; den[g] = s;
            if (s > maxD) maxD = s;
        }
        if (!(maxD > 0.0)) continue;
        const keel::f64 cx = keel::as<keel::f64>(bi + 1);
        const keel::f64 scale = 0.4 / maxD;
        Value px = Value::matrix(2 * kKdePts, 1, ValueType::DOUBLE, mr);
        Value py = Value::matrix(2 * kKdePts, 1, ValueType::DOUBLE, mr);
        for (keel::usize g = 0; g < kKdePts; ++g) {
            px.dataMut<keel::f64>()[g] = cx + den[g] * scale;
            py.dataMut<keel::f64>()[g] = ys[g];
            px.dataMut<keel::f64>()[kKdePts + g] = cx - den[kKdePts - 1 - g] * scale;
            py.dataMut<keel::f64>()[kKdePts + g] = ys[kKdePts - 1 - g];
        }
        const NodeId pid = scene.createChartNode(ClassId::Patch, axId, true);
        if (scene.hasNode(pid)) {
            scene.seedProperty(pid, "XData", keel::move(px), mr);
            scene.seedProperty(pid, "YData", keel::move(py), mr);
        }
        scene.syncPatchVerticesAndData(pid, "XData", mr);
        created.push_back(pid);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void scene_bar3(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, true);
    if (idx >= args.size() || !args[idx].isNumeric()) { outs[0] = Value(); return; }
    const Value &Z = args[idx];
    const keel::usize R = Z.dims().rows(), C = Z.dims().cols();
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> zvData = numkit::coerce::viewDouble(Z, scratch);
    keel::Array<NodeId> created(mr);
    for (keel::usize c = 0; c < C; ++c) {
        const NodeId sid = scene.createChartNode(ClassId::Surface, axId, false);
        Value sx = Value::matrix(R, 2, ValueType::DOUBLE, mr);
        Value sy = Value::matrix(R, 2, ValueType::DOUBLE, mr);
        Value sz = Value::matrix(R, 2, ValueType::DOUBLE, mr);
        const keel::f64 xc = keel::as<keel::f64>(c + 1);
        for (keel::usize r = 0; r < R; ++r) {
            const keel::f64 zv = zvData[r + c * R];
            sx.dataMut<keel::f64>()[r] = xc - 0.4; sx.dataMut<keel::f64>()[r + R] = xc + 0.4;
            sy.dataMut<keel::f64>()[r] = keel::as<keel::f64>(r + 1); sy.dataMut<keel::f64>()[r + R] = keel::as<keel::f64>(r + 1);
            sz.dataMut<keel::f64>()[r] = zv; sz.dataMut<keel::f64>()[r + R] = zv;
        }
        if (scene.hasNode(sid)) {
            scene.seedProperty(sid, "XData", keel::move(sx), mr);
            scene.seedProperty(sid, "YData", keel::move(sy), mr);
            scene.seedProperty(sid, "ZData", keel::move(sz), mr);
        }
        created.push_back(sid);
    }
    setView3D(scene, axId, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void geoForwardScene(keel::StringRef target, keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    if (args.size() < 2) {
        forwardExternal(ctx, target, args, nargout, outs);
        return;
    }
    keel::Array<Value> swapped(mr);
    swapped.reserve(args.size());
    swapped.push_back(args[1]); // lon -> X
    swapped.push_back(args[0]); // lat -> Y
    for (keel::usize i = 2; i < args.size(); ++i) swapped.push_back(args[i]);
    forwardExternal(ctx, target, swapped.as_ref(), nargout, outs);
}

void scene_geoplot(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ geoForwardScene("plot", a, no, o, c); }
void scene_geoscatter(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ geoForwardScene("scatter", a, no, o, c); }
void scene_geobubble(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ geoForwardScene("scatter", a, no, o, c); }

void scene_geolimits(keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    keel::usize start = (!args.empty() && args[0].isObject()) ? 1 : 0;
    const keel::usize rem = args.size() - start;
    if (rem == 0) {
        Value yOut[1], xOut[1];
        forwardExternal(ctx, "ylim", {}, 1, keel::MutArrayRef<Value>(yOut, 1));
        forwardExternal(ctx, "xlim", {}, 1, keel::MutArrayRef<Value>(xOut, 1));
        outs[0] = keel::move(yOut[0]);
        if (nargout >= 2 && outs.size() >= 2) outs[1] = keel::move(xOut[0]);
        return;
    }
    Value tmp[1];
    forwardExternal(ctx, "ylim", keel::ArrayRef<Value>(&args[start], 1), 0, keel::MutArrayRef<Value>(tmp, 1));
    if (rem >= 2)
        forwardExternal(ctx, "xlim", keel::ArrayRef<Value>(&args[start + 1], 1), 0, keel::MutArrayRef<Value>(tmp, 1));
    outs[0] = Value();
}

void scene_geobasemap(keel::ArrayRef<Value> args, keel::usize nargout,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    keel::usize start = (!args.empty() && args[0].isObject()) ? 1 : 0;
    if (start < args.size() && args[start].isText()) {
        outs[0] = Value();
        return;
    }
    outs[0] = (nargout >= 1) ? Value::fromString("streets", ctx.engine->allocator()) : Value();
}

void scene_bubblechart(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ forwardExternal(c, "scatter", a, no, o); }
void scene_bubblechart3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ forwardExternal(c, "scatter3", a, no, o); }
void scene_swarmchart3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ forwardExternal(c, "scatter3", a, no, o); }

void scene_swarmchart(keel::ArrayRef<Value> args, keel::usize nargout,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    if (args.size() < 2) { outs[0] = Value(); return; }
    const Value &xv = args[0], &yv = args[1];
    const keel::usize n = keel::min(xv.numel(), yv.numel());
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> xvd = numkit::coerce::viewDouble(xv, scratch);
    Value xJit = Value::matrix(1, n, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < n; ++i) xJit.dataMut<keel::f64>()[i] = xvd[i];
    struct Bucket { keel::i64 key; keel::Array<keel::usize> idxs; };
    keel::Array<Bucket> buckets(mr);
    for (keel::usize i = 0; i < n; ++i) {
        const keel::i64 key = keel::round_i64(xvd[i]);
        keel::usize bi = buckets.size();
        for (keel::usize b = 0; b < buckets.size(); ++b) {
            if (buckets[b].key == key) { bi = b; break; }
        }
        if (bi == buckets.size()) {
            Bucket nb{key, keel::Array<keel::usize>(mr)};
            nb.idxs.push_back(i);
            buckets.push_back(keel::move(nb));
        } else {
            buckets[bi].idxs.push_back(i);
        }
    }
    for (const auto &bk : buckets) {
        const keel::usize m = bk.idxs.size();
        if (m <= 1) continue;
        for (keel::usize j = 0; j < m; ++j) {
            const keel::f64 t = -0.35 + 0.70 * keel::as<keel::f64>(j) / keel::as<keel::f64>(m - 1);
            xJit.dataMut<keel::f64>()[bk.idxs[j]] += t;
        }
    }
    keel::Array<Value> proxied(mr);
    proxied.push_back(keel::move(xJit));
    proxied.push_back(yv);
    for (keel::usize i = 2; i < args.size(); ++i) proxied.push_back(args[i]);
    forwardExternal(ctx, "scatter", proxied.as_ref(), nargout, outs);
}

void scene_confusionchart(keel::ArrayRef<Value> args, keel::usize nargout,
                          keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty()) { outs[0] = Value(); return; }
    keel::Array<Value> hmArgs(mr);
    if (args.size() >= 2 && (args[1].isCell() || args[1].isString())) {
        hmArgs.push_back(args[1]);
        hmArgs.push_back(args[1]);
        hmArgs.push_back(args[0]);
    } else {
        hmArgs.push_back(args[0]);
    }
    Value outH[1];
    forwardExternal(ctx, "heatmap", hmArgs.as_ref(), 1, keel::MutArrayRef<Value>(outH, 1));
    NodeId hmid = kInvalidNodeId;
    if (extractSceneHandle(outH[0], hmid)) {
        scene.setProperty(hmid, "XLabel", Value::fromString("Predicted Class", mr), mr);
        scene.setProperty(hmid, "YLabel", Value::fromString("True Class", mr), mr);
    }
    outs[0] = (nargout >= 1) ? keel::move(outH[0]) : Value();
}

void scene_feather(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty()) { outs[0] = Value(); return; }
    const Value &U = args[0];
    const Value *V = (args.size() >= 2 && args[1].isNumeric()) ? &args[1] : nullptr;
    const keel::usize n = V ? keel::min(U.numel(), V->numel()) : U.numel();
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> uv = numkit::coerce::viewDouble(U, scratch);
    const keel::ArrayRef<keel::f64> vv = V ? numkit::coerce::viewDouble(*V, scratch) : keel::ArrayRef<keel::f64>{};
    const keel::ArrayRef<keel::c64> ucv = (!V && U.isComplex()) ? numkit::coerce::viewComplex(U, scratch) : keel::ArrayRef<keel::c64>{};
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    keel::Array<NodeId> created(mr);
    for (keel::usize i = 0; i < n; ++i) {
        const keel::f64 u = uv[i];
        const keel::f64 v = V ? vv[i] : (U.isComplex() ? ucv[i].imag() : 0.0);
        const keel::f64 x0 = keel::as<keel::f64>(i + 1);
        const NodeId lid = scene.createChartNode(ClassId::Line, axId, i == 0);
        Value xv = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        Value yv = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        xv.dataMut<keel::f64>()[0] = x0; xv.dataMut<keel::f64>()[1] = x0 + u;
        yv.dataMut<keel::f64>()[0] = 0.0; yv.dataMut<keel::f64>()[1] = v;
        if (scene.hasNode(lid)) {
            scene.seedProperty(lid, "XData", keel::move(xv), mr);
            scene.seedProperty(lid, "YData", keel::move(yv), mr);
        }
        created.push_back(lid);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}


constexpr SceneBuiltinEntry kEntries[] = {
    {"bar",     "cdfplot",        &scene_cdfplot},
    {"bar",     "qqplot",         &scene_qqplot},
    {"bar",     "pareto",         &scene_pareto},
    {"bar",     "histfit",        &scene_histfit},
    {"bar",     "spy",            &scene_spy},
    {"bar",     "violinplot",     &scene_violinplot},
    {"bar",     "bar3",           &scene_bar3},
    {"bar",     "geoscatter",     &scene_geoscatter},
    {"bar",     "geobubble",      &scene_geobubble},
    {"bar",     "geolimits",      &scene_geolimits},
    {"bar",     "geobasemap",     &scene_geobasemap},
    {"bar",     "bubblechart",    &scene_bubblechart},
    {"bar",     "bubblechart3",   &scene_bubblechart3},
    {"bar",     "swarmchart",     &scene_swarmchart},
    {"bar",     "swarmchart3",    &scene_swarmchart3},
    {"bar",     "confusionchart", &scene_confusionchart},
    {"line",    "feather",        &scene_feather},
    {"line",    "geoplot",        &scene_geoplot},
};

} // anonymous namespace

void registerExtraStatsGeo(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
