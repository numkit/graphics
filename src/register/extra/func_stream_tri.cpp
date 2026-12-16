// src/register/extra_func_stream_tri.cpp
#include "register/extra/extra_common.hpp"

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/math.h>
#include <keel/static_array.h>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx::detail {

namespace {

void scene_ezplot(keel::ArrayRef<Value> args, keel::usize nargout,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty()) { outs[0] = Value(); return; }
    const Value fh = toCallableHandle(args[0], ctx, "x", mr);
    keel::f64 lo = -2.0 * keel::kPi, hi = 2.0 * keel::kPi;
    if (args.size() >= 2 && args[1].isNumeric() && args[1].numel() >= 2) {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> limv = numkit::coerce::viewDouble(args[1], scratch);
        lo = limv[0];
        hi = limv[1];
    }
    constexpr keel::usize kN = 200;
    Value xv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    Value yv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < kN; ++i) {
        const keel::f64 x = lo + (hi - lo) * keel::as<keel::f64>(i) / keel::as<keel::f64>(kN - 1);
        xv.dataMut<keel::f64>()[i] = x;
        keel::f64 y = keel::kNaN;
        if (fh.isFuncHandle()) {
            try {
                const Value xArg[1] = {Value::scalar(x, mr)};
                const Value r = ctx.engine->callFunctionHandle(fh, keel::ArrayRef<Value>(xArg, 1));
                if (r.isNumeric() && !r.isEmpty()) {
                    keel::ArenaTemp scratch = keel::get_scratch(mr);
                    y = numkit::coerce::viewDouble(r, scratch)[0];
                }
            } catch (...) {}
        }
        yv.dataMut<keel::f64>()[i] = y;
    }
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const NodeId lid = scene.createChartNode(ClassId::Line, axId, true);
    if (scene.hasNode(lid)) {
        scene.seedProperty(lid, "XData", keel::move(xv), mr);
        scene.seedProperty(lid, "YData", keel::move(yv), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(lid, mr) : Value();
}

void fSurfCore(keel::StringRef targetBuiltin, keel::ArrayRef<Value> args, keel::usize nargout,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    if (args.empty()) { outs[0] = Value(); return; }
    const Value fh = toCallableHandle(args[0], ctx, "x,y", mr);
    keel::f64 xa = -5.0, xb = 5.0, ya = -5.0, yb = 5.0;
    if (args.size() >= 2 && args[1].isNumeric()) {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(args[1], scratch);
        if (dv.size() >= 4) {
            xa = dv[0]; xb = dv[1];
            ya = dv[2]; yb = dv[3];
        } else if (dv.size() >= 2) {
            xa = ya = dv[0];
            xb = yb = dv[1];
        }
    }
    constexpr keel::usize kN = 30;
    Value Xv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    Value Yv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    Value Zv = Value::matrix(kN, kN, ValueType::DOUBLE, mr);
    for (keel::usize j = 0; j < kN; ++j)
        Xv.dataMut<keel::f64>()[j] = xa + (xb - xa) * keel::as<keel::f64>(j) / keel::as<keel::f64>(kN - 1);
    for (keel::usize i = 0; i < kN; ++i)
        Yv.dataMut<keel::f64>()[i] = ya + (yb - ya) * keel::as<keel::f64>(i) / keel::as<keel::f64>(kN - 1);
    for (keel::usize i = 0; i < kN; ++i) {
        for (keel::usize j = 0; j < kN; ++j) {
            keel::f64 z = keel::kNaN;
            if (fh.isFuncHandle()) {
                try {
                    const Value xy[2] = {Value::scalar(Xv.data<keel::f64>()[j], mr),
                                         Value::scalar(Yv.data<keel::f64>()[i], mr)};
                    const Value r = ctx.engine->callFunctionHandle(fh, keel::ArrayRef<Value>(xy, 2));
                    if (r.isNumeric() && !r.isEmpty()) {
                        keel::ArenaTemp scratch = keel::get_scratch(mr);
                        z = numkit::coerce::viewDouble(r, scratch)[0];
                    }
                } catch (...) {}
            }
            Zv.dataMut<keel::f64>()[i + j * kN] = z;
        }
    }
    Value fwd[3] = {keel::move(Xv), keel::move(Yv), keel::move(Zv)};
    forwardExternal(ctx, targetBuiltin, keel::ArrayRef<Value>(fwd, 3), nargout, outs);
}

void scene_fsurf(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fSurfCore("surf", a, no, o, c); }
void scene_fmesh(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fSurfCore("mesh", a, no, o, c); }
void scene_fcontour(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fSurfCore("contour", a, no, o, c); }
void scene_ezsurf(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fSurfCore("surf", a, no, o, c); }
void scene_ezsurfc(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fSurfCore("surfc", a, no, o, c); }
void scene_ezmesh(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fSurfCore("mesh", a, no, o, c); }
void scene_ezcontour(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fSurfCore("contour", a, no, o, c); }

void streamCore(bool autoSlice, keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.size() < 4) { outs[0] = Value(); return; }
    const Value &Xv = args[0], &Yv = args[1], &Uv = args[2], &Vv = args[3];
    const keel::usize Ry = Uv.dims().rows(), Cx = Uv.dims().cols();
    if (Cx < 2 || Ry < 2 || Vv.dims().rows() != Ry || Vv.dims().cols() != Cx) { outs[0] = Value(); return; }

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> xvd = numkit::coerce::viewDouble(Xv, scratch);
    const keel::ArrayRef<keel::f64> yvd = numkit::coerce::viewDouble(Yv, scratch);
    const keel::ArrayRef<keel::f64> uvd = numkit::coerce::viewDouble(Uv, scratch);
    const keel::ArrayRef<keel::f64> vvd = numkit::coerce::viewDouble(Vv, scratch);

    keel::Array<keel::f64> Xs(Cx, 0.0, mr), Ys(Ry, 0.0, mr);
    for (keel::usize c = 0; c < Cx; ++c)
        Xs[c] = (xvd.size() == Ry * Cx) ? xvd[c * Ry] : (c < xvd.size() ? xvd[c] : keel::as<keel::f64>(c + 1));
    for (keel::usize r = 0; r < Ry; ++r)
        Ys[r] = (r < yvd.size()) ? yvd[r] : keel::as<keel::f64>(r + 1);
    const keel::f64 xMin = keel::min(Xs.front(), Xs.back()), xMax = keel::max(Xs.front(), Xs.back());
    const keel::f64 yMin = keel::min(Ys.front(), Ys.back()), yMax = keel::max(Ys.front(), Ys.back());
    const keel::f64 h = keel::min(keel::abs(xMax - xMin) / keel::as<keel::f64>(Cx - 1),
                                  keel::abs(yMax - yMin) / keel::as<keel::f64>(Ry - 1)) * 0.4;

    auto sampleField = [&](keel::f64 x, keel::f64 y, keel::f64 &u, keel::f64 &v) -> bool {
        if (x < xMin || x > xMax || y < yMin || y > yMax) return false;
        keel::usize c0 = 0;
        while (c0 + 1 < Cx && Xs[c0 + 1] <= x) ++c0;
        if (c0 + 1 >= Cx) c0 = Cx - 2;
        keel::usize r0 = 0;
        while (r0 + 1 < Ry && Ys[r0 + 1] <= y) ++r0;
        if (r0 + 1 >= Ry) r0 = Ry - 2;
        const keel::f64 tx = (Xs[c0 + 1] != Xs[c0]) ? (x - Xs[c0]) / (Xs[c0 + 1] - Xs[c0]) : 0.0;
        const keel::f64 ty = (Ys[r0 + 1] != Ys[r0]) ? (y - Ys[r0]) / (Ys[r0 + 1] - Ys[r0]) : 0.0;
        const keel::f64 u00 = uvd[r0 + c0 * Ry], u01 = uvd[r0 + (c0 + 1) * Ry];
        const keel::f64 u10 = uvd[r0 + 1 + c0 * Ry], u11 = uvd[r0 + 1 + (c0 + 1) * Ry];
        const keel::f64 v00 = vvd[r0 + c0 * Ry], v01 = vvd[r0 + (c0 + 1) * Ry];
        const keel::f64 v10 = vvd[r0 + 1 + c0 * Ry], v11 = vvd[r0 + 1 + (c0 + 1) * Ry];
        if (!keel::is_finite(u00) || !keel::is_finite(u01) || !keel::is_finite(u10) || !keel::is_finite(u11)
            || !keel::is_finite(v00) || !keel::is_finite(v01) || !keel::is_finite(v10) || !keel::is_finite(v11))
            return false;
        u = (u00 * (1.0 - tx) + u01 * tx) * (1.0 - ty) + (u10 * (1.0 - tx) + u11 * tx) * ty;
        v = (v00 * (1.0 - tx) + v01 * tx) * (1.0 - ty) + (v10 * (1.0 - tx) + v11 * tx) * ty;
        return true;
    };

    keel::Array<keel::Pair<keel::f64, keel::f64>> seeds(mr);
    if (autoSlice) {
        for (keel::i32 j = 0; j < 5; ++j)
            for (keel::i32 i = 0; i < 5; ++i)
                seeds.emplace_back(xMin + (xMax - xMin) * (keel::as<keel::f64>(i) + 0.5) / 5.0,
                                   yMin + (yMax - yMin) * (keel::as<keel::f64>(j) + 0.5) / 5.0);
    } else if (args.size() >= 6) {
        const keel::ArrayRef<keel::f64> sxv = numkit::coerce::viewDouble(args[4], scratch);
        const keel::ArrayRef<keel::f64> syv = numkit::coerce::viewDouble(args[5], scratch);
        const keel::usize nS = keel::min(sxv.size(), syv.size());
        for (keel::usize k = 0; k < nS; ++k)
            seeds.emplace_back(sxv[k], syv[k]);
    }

    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    keel::Array<NodeId> created(mr);
    for (const auto &sd : seeds) {
        keel::Array<keel::f64> px(mr), py(mr);
        keel::f64 x = sd.first, y = sd.second;
        for (keel::i32 step = 0; step < 400; ++step) {
            keel::f64 u = 0.0, v = 0.0;
            if (!sampleField(x, y, u, v)) break;
            if (keel::hypot(u, v) < 1e-9) break;
            px.push_back(x); py.push_back(y);
            keel::f64 k2u, k2v, k3u, k3v, k4u, k4v;
            if (!sampleField(x + 0.5 * h * u, y + 0.5 * h * v, k2u, k2v)) break;
            if (!sampleField(x + 0.5 * h * k2u, y + 0.5 * h * k2v, k3u, k3v)) break;
            if (!sampleField(x + h * k3u, y + h * k3v, k4u, k4v)) break;
            x += h * (u + 2.0 * k2u + 2.0 * k3u + k4u) / 6.0;
            y += h * (v + 2.0 * k2v + 2.0 * k3v + k4v) / 6.0;
        }
        if (px.empty()) continue;
        const NodeId lid = scene.createChartNode(ClassId::Line, axId, created.empty());
        Value xv = Value::matrix(1, px.size(), ValueType::DOUBLE, mr);
        Value yv = Value::matrix(1, py.size(), ValueType::DOUBLE, mr);
        for (keel::usize i = 0; i < px.size(); ++i) {
            xv.dataMut<keel::f64>()[i] = px[i];
            yv.dataMut<keel::f64>()[i] = py[i];
        }
        if (scene.hasNode(lid)) {
            scene.seedProperty(lid, "XData", keel::move(xv), mr);
            scene.seedProperty(lid, "YData", keel::move(yv), mr);
        }
        created.push_back(lid);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void scene_streamline(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ streamCore(false, a, no, o, c); }
void scene_streamslice(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ streamCore(true, a, no, o, c); }

void scene_triplot(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.size() < 3) { outs[0] = Value(); return; }
    const Value &TRI = args[0], &xv = args[1], &yv = args[2];
    const keel::usize M = TRI.dims().rows(), N = xv.numel();
    if (yv.numel() != N || TRI.dims().cols() != 3 || M == 0) { outs[0] = Value(); return; }

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> triv = numkit::coerce::viewDouble(TRI, scratch);
    const keel::ArrayRef<keel::f64> xvd = numkit::coerce::viewDouble(xv, scratch);
    const keel::ArrayRef<keel::f64> yvd = numkit::coerce::viewDouble(yv, scratch);
    keel::Array<keel::f64> px(mr), py(mr);
    for (keel::usize i = 0; i < M; ++i) {
        const keel::usize a = keel::as<keel::usize>(triv[i]) - 1;
        const keel::usize b = keel::as<keel::usize>(triv[i + M]) - 1;
        const keel::usize c = keel::as<keel::usize>(triv[i + 2 * M]) - 1;
        if (a >= N || b >= N || c >= N) continue;
        if (!px.empty()) { px.push_back(keel::kNaN); py.push_back(keel::kNaN); }
        px.push_back(xvd[a]); py.push_back(yvd[a]);
        px.push_back(xvd[b]); py.push_back(yvd[b]);
        px.push_back(xvd[c]); py.push_back(yvd[c]);
        px.push_back(xvd[a]); py.push_back(yvd[a]);
    }
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const NodeId lid = scene.createChartNode(ClassId::Line, axId, true);
    Value xd = Value::matrix(1, px.size(), ValueType::DOUBLE, mr);
    Value yd = Value::matrix(1, py.size(), ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < px.size(); ++i) {
        xd.dataMut<keel::f64>()[i] = px[i];
        yd.dataMut<keel::f64>()[i] = py[i];
    }
    if (scene.hasNode(lid)) {
        scene.seedProperty(lid, "XData", keel::move(xd), mr);
        scene.seedProperty(lid, "YData", keel::move(yd), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(lid, mr) : Value();
}

void scene_voronoi(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.size() < 2) { outs[0] = Value(); return; }
    const Value &xv = args[0], &yv = args[1];
    const keel::usize n = xv.numel();
    if (yv.numel() != n || n < 3) { outs[0] = Value(); return; }

    keel::Array<keel::f64> X(n, 0.0, mr), Y(n, 0.0, mr);
    numkit::coerce::copyAsDouble(xv, X.data());
    numkit::coerce::copyAsDouble(yv, Y.data());
    auto sa2 = [&](keel::usize a, keel::usize b, keel::usize c) {
        return (X[b] - X[a]) * (Y[c] - Y[a]) - (Y[b] - Y[a]) * (X[c] - X[a]);
    };
    auto inC = [&](keel::usize a, keel::usize b, keel::usize c, keel::usize p) {
        const keel::f64 ax = X[a] - X[p], ay = Y[a] - Y[p];
        const keel::f64 bx = X[b] - X[p], by = Y[b] - Y[p];
        const keel::f64 cx = X[c] - X[p], cy = Y[c] - Y[p];
        return ax * (by * (cx * cx + cy * cy) - cy * (bx * bx + by * by))
             - ay * (bx * (cx * cx + cy * cy) - cx * (bx * bx + by * by))
             + (ax * ax + ay * ay) * (bx * cy - cx * by);
    };
    keel::Array<keel::StaticArray<keel::usize, 3>> tris(mr);
    for (keel::usize a = 0; a < n; ++a)
        for (keel::usize b = a + 1; b < n; ++b)
            for (keel::usize c = b + 1; c < n; ++c) {
                const keel::f64 s = sa2(a, b, c);
                if (keel::abs(s) < 1e-15) continue;
                keel::usize va = a, vb = b, vc = c;
                if (s < 0.0) keel::swap(vb, vc);
                bool ok = true;
                for (keel::usize p = 0; p < n; ++p) {
                    if (p == va || p == vb || p == vc) continue;
                    if (inC(va, vb, vc, p) > 1e-12) { ok = false; break; }
                }
                if (ok) tris.push_back({va, vb, vc});
            }
    struct CC { keel::f64 x, y; };
    keel::Array<CC> ccs(tris.size(), CC{0.0, 0.0}, mr);
    for (keel::usize t = 0; t < tris.size(); ++t) {
        const auto &T = tris[t];
        const keel::f64 ax = X[T[0]], ay = Y[T[0]], bx = X[T[1]], by = Y[T[1]], cx = X[T[2]], cy = Y[T[2]];
        const keel::f64 d = 2.0 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by));
        if (keel::abs(d) < 1e-15) continue;
        const keel::f64 a2 = ax * ax + ay * ay, b2 = bx * bx + by * by, c2 = cx * cx + cy * cy;
        ccs[t] = {(a2 * (by - cy) + b2 * (cy - ay) + c2 * (ay - by)) / d,
                  (a2 * (cx - bx) + b2 * (ax - cx) + c2 * (bx - ax)) / d};
    }

    struct EdgeTri { keel::usize u, v, t; };
    keel::Array<EdgeTri> et(mr);
    for (keel::usize t = 0; t < tris.size(); ++t) {
        for (keel::i32 e = 0; e < 3; ++e) {
            keel::usize u = tris[t][e], v = tris[t][(e + 1) % 3];
            if (u > v) keel::swap(u, v);
            et.push_back(EdgeTri{u, v, t});
        }
    }
    keel::sort(et.begin(), et.end(), [](const EdgeTri &a, const EdgeTri &b) {
        return a.u != b.u ? a.u < b.u : (a.v != b.v ? a.v < b.v : a.t < b.t);
    });

    keel::f64 xMin = X[0], xMax = X[0], yMin = Y[0], yMax = Y[0];
    for (keel::usize i = 1; i < n; ++i) {
        xMin = keel::min(xMin, X[i]); xMax = keel::max(xMax, X[i]);
        yMin = keel::min(yMin, Y[i]); yMax = keel::max(yMax, Y[i]);
    }
    const keel::f64 xPad = keel::max(0.1, (xMax - xMin) * 0.25);
    const keel::f64 yPad = keel::max(0.1, (yMax - yMin) * 0.25);
    const keel::f64 far = (xMax - xMin + 2.0 * xPad) + (yMax - yMin + 2.0 * yPad);

    keel::Array<keel::f64> vx(mr), vy(mr);
    auto emitSeg = [&](keel::f64 xa, keel::f64 ya, keel::f64 xb, keel::f64 yb) {
        if (!vx.empty()) { vx.push_back(keel::kNaN); vy.push_back(keel::kNaN); }
        vx.push_back(xa); vx.push_back(xb);
        vy.push_back(ya); vy.push_back(yb);
    };
    for (keel::usize i = 0; i < et.size();) {
        keel::usize j = i + 1;
        while (j < et.size() && et[j].u == et[i].u && et[j].v == et[i].v) ++j;
        if (j - i == 2) {
            emitSeg(ccs[et[i].t].x, ccs[et[i].t].y, ccs[et[i + 1].t].x, ccs[et[i + 1].t].y);
        } else if (j - i == 1) {
            const keel::usize u = et[i].u, v = et[i].v, t = et[i].t;
            const auto &T = tris[t];
            const keel::usize third = (T[0] != u && T[0] != v) ? T[0] : ((T[1] != u && T[1] != v) ? T[1] : T[2]);
            keel::f64 nx = -(Y[v] - Y[u]), ny = (X[v] - X[u]);
            if (nx * (X[third] - 0.5 * (X[u] + X[v])) + ny * (Y[third] - 0.5 * (Y[u] + Y[v])) > 0.0) {
                nx = -nx; ny = -ny;
            }
            const keel::f64 nl = keel::hypot(nx, ny);
            if (nl > 1e-15) emitSeg(ccs[t].x, ccs[t].y, ccs[t].x + nx / nl * far, ccs[t].y + ny / nl * far);
        }
        i = j;
    }

    if (nargout >= 2) {
        const keel::usize nSeg = (vx.size() + 1) / 3;
        Value ox = Value::matrix(2, nSeg, ValueType::DOUBLE, mr);
        Value oy = Value::matrix(2, nSeg, ValueType::DOUBLE, mr);
        for (keel::usize s = 0; s < nSeg; ++s) {
            ox.dataMut<keel::f64>()[0 + 2 * s] = vx[3 * s];
            ox.dataMut<keel::f64>()[1 + 2 * s] = vx[3 * s + 1];
            oy.dataMut<keel::f64>()[0 + 2 * s] = vy[3 * s];
            oy.dataMut<keel::f64>()[1 + 2 * s] = vy[3 * s + 1];
        }
        outs[0] = keel::move(ox);
        outs[1] = keel::move(oy);
        return;
    }

    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const NodeId ptId = scene.createChartNode(ClassId::Line, axId, true);
    const NodeId edId = scene.createChartNode(ClassId::Line, axId, false);
    if (scene.hasNode(ptId)) {
        scene.seedProperty(ptId, "XData", xv, mr);
        scene.seedProperty(ptId, "YData", yv, mr);
        scene.seedProperty(ptId, "LineStyle", Value::fromString("none", mr), mr);
        scene.seedProperty(ptId, "Marker", Value::fromString(".", mr), mr);
    }
    Value ex = Value::matrix(1, vx.size(), ValueType::DOUBLE, mr);
    Value ey = Value::matrix(1, vy.size(), ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < vx.size(); ++i) {
        ex.dataMut<keel::f64>()[i] = vx[i];
        ey.dataMut<keel::f64>()[i] = vy[i];
    }
    if (scene.hasNode(edId)) {
        scene.seedProperty(edId, "XData", keel::move(ex), mr);
        scene.seedProperty(edId, "YData", keel::move(ey), mr);
    }
    Value xl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    xl.dataMut<keel::f64>()[0] = xMin - xPad; xl.dataMut<keel::f64>()[1] = xMax + xPad;
    Value yl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    yl.dataMut<keel::f64>()[0] = yMin - yPad; yl.dataMut<keel::f64>()[1] = yMax + yPad;
    scene.setProperty(axId, "XLim", keel::move(xl), mr);
    scene.setProperty(axId, "YLim", keel::move(yl), mr);
    if (nargout >= 1) {
        const NodeId h[2] = {ptId, edId};
        outs[0] = scene.makeHandleColumn(keel::ArrayRef<NodeId>(h, 2), mr);
    } else {
        outs[0] = Value();
    }
}

void scene_parallelplot(keel::ArrayRef<Value> args, keel::usize nargout,
                        keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty() || !args[0].isNumeric()) { outs[0] = Value(); return; }
    const Value &T = args[0];
    const keel::usize R = T.dims().rows(), C = T.dims().cols();
    if (R == 0 || C == 0) { outs[0] = Value(); return; }
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> tv = numkit::coerce::viewDouble(T, scratch);
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    Value xv = Value::matrix(1, C, ValueType::DOUBLE, mr);
    for (keel::usize c = 0; c < C; ++c) xv.dataMut<keel::f64>()[c] = keel::as<keel::f64>(c + 1);
    keel::Array<NodeId> created(mr);
    for (keel::usize r = 0; r < R; ++r) {
        const NodeId lid = scene.createChartNode(ClassId::Line, axId, true);
        Value yv = Value::matrix(1, C, ValueType::DOUBLE, mr);
        for (keel::usize c = 0; c < C; ++c) yv.dataMut<keel::f64>()[c] = tv[r + c * R];
        if (scene.hasNode(lid)) {
            scene.seedProperty(lid, "XData", xv, mr);
            scene.seedProperty(lid, "YData", keel::move(yv), mr);
        }
        created.push_back(lid);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}


constexpr SceneBuiltinEntry kEntries[] = {
    {"line",    "ezplot",         &scene_ezplot},
    {"line",    "ezsurf",         &scene_ezsurf},
    {"line",    "ezsurfc",        &scene_ezsurfc},
    {"line",    "ezmesh",         &scene_ezmesh},
    {"line",    "ezcontour",      &scene_ezcontour},
    {"line",    "fcontour",       &scene_fcontour},
    {"line",    "fsurf",          &scene_fsurf},
    {"line",    "fmesh",          &scene_fmesh},
    {"line",    "streamline",     &scene_streamline},
    {"line",    "streamslice",    &scene_streamslice},
    {"line",    "triplot",        &scene_triplot},
    {"line",    "voronoi",        &scene_voronoi},
    {"line",    "parallelplot",   &scene_parallelplot},
};

} // anonymous namespace

void registerExtraFuncStreamTri(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
