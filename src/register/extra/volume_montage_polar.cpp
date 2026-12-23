// src/register/extra_volume_montage_polar.cpp
#include "register/extra/extra_common.hpp"

#include <keel/arena.h>
#include <keel/array.h>
#include <keel/math.h>
#include <keel/static_array.h>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/struct_ops.hpp>

namespace numkit::gfx::detail {

namespace {

// ── 3-D Volume / Vector Field Builtins (isosurface / coneplot / streamtube) ──

void scene_isosurface(keel::ArrayRef<Value> args, keel::usize nargout,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    const Value *V = nullptr, *X = nullptr, *Y = nullptr, *Z = nullptr;
    keel::f64 iso = 0.0;
    bool isoSet = false;
    if (args.size() >= 5 && args[3].dims().ndim() >= 3) {
        X = &args[0]; Y = &args[1]; Z = &args[2]; V = &args[3]; iso = args[4].toScalar(); isoSet = true;
    } else if (args.size() >= 2 && args[0].dims().ndim() >= 3) {
        V = &args[0]; iso = args[1].toScalar(); isoSet = true;
    } else if (!args.empty() && args[0].dims().ndim() >= 3) {
        V = &args[0];
    }
    if (!V) { outs[0] = Value(); return; }
    const keel::usize M = V->dims().rows(), N = V->dims().cols(), P = V->dims().pages();
    if (M < 2 || N < 2 || P < 2) { outs[0] = Value(); return; }

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> xv = X ? numkit::coerce::viewDouble(*X, scratch) : keel::ArrayRef<keel::f64>{};
    const keel::ArrayRef<keel::f64> yv = Y ? numkit::coerce::viewDouble(*Y, scratch) : keel::ArrayRef<keel::f64>{};
    const keel::ArrayRef<keel::f64> zv = Z ? numkit::coerce::viewDouble(*Z, scratch) : keel::ArrayRef<keel::f64>{};
    const keel::ArrayRef<keel::f64> vv = numkit::coerce::viewDouble(*V, scratch);

    keel::Array<keel::f64> Xs(N, 0.0, mr), Ys(M, 0.0, mr), Zs(P, 0.0, mr);
    for (keel::usize j = 0; j < N; ++j) Xs[j] = (xv.size() >= M * N * P) ? xv[j * M] : ((j < xv.size()) ? xv[j] : keel::as<keel::f64>(j + 1));
    for (keel::usize i = 0; i < M; ++i) Ys[i] = (i < yv.size()) ? yv[i] : keel::as<keel::f64>(i + 1);
    for (keel::usize k = 0; k < P; ++k) Zs[k] = (zv.size() >= M * N * P) ? zv[k * M * N] : ((k < zv.size()) ? zv[k] : keel::as<keel::f64>(k + 1));

    auto vAt = [&](keel::usize i, keel::usize j, keel::usize k) { return vv[k * M * N + j * M + i]; };
    if (!isoSet) {
        keel::f64 sum = 0.0; keel::usize cnt = 0;
        for (keel::usize i = 0; i < M * N * P; ++i) {
            const keel::f64 v = vv[i];
            if (keel::is_finite(v)) { sum += v; ++cnt; }
        }
        iso = cnt > 0 ? sum / keel::as<keel::f64>(cnt) : 0.0;
    }

    // Collect surface crossing triangles via cube-face marching (compact, watertight-friendly).
    keel::Array<keel::StaticArray<keel::f64, 3>> verts(mr);
    keel::Array<keel::StaticArray<keel::usize, 3>> tris(mr);
    static constexpr keel::i32 kEdgePairs[12][2] = {
        {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}
    };
    static constexpr keel::i32 kCDX[8] = {0,1,1,0,0,1,1,0};
    static constexpr keel::i32 kCDY[8] = {0,0,1,1,0,0,1,1};
    static constexpr keel::i32 kCDZ[8] = {0,0,0,0,1,1,1,1};
    for (keel::usize k = 0; k + 1 < P; ++k) {
        for (keel::usize j = 0; j + 1 < N; ++j) {
            for (keel::usize i = 0; i + 1 < M; ++i) {
                keel::f64 cv[8] = {
                    vAt(i,j,k), vAt(i,j+1,k), vAt(i+1,j+1,k), vAt(i+1,j,k),
                    vAt(i,j,k+1), vAt(i,j+1,k+1), vAt(i+1,j+1,k+1), vAt(i+1,j,k+1)
                };
                keel::i32 below = 0;
                bool ok = true;
                for (keel::i32 c = 0; c < 8; ++c) {
                    if (!keel::is_finite(cv[c])) { ok = false; break; }
                    if (cv[c] < iso) ++below;
                }
                if (!ok || below == 0 || below == 8) continue;
                keel::StaticArray<keel::f64, 3> pts[12];
                keel::usize nPts = 0;
                for (keel::i32 e = 0; e < 12; ++e) {
                    const keel::i32 a = kEdgePairs[e][0], b = kEdgePairs[e][1];
                    if ((cv[a] < iso) == (cv[b] < iso)) continue;
                    const keel::f64 t = (keel::abs(cv[b] - cv[a]) > 1e-15) ? (iso - cv[a]) / (cv[b] - cv[a]) : 0.5;
                    const keel::f64 ax = Xs[j + keel::as<keel::usize>(kCDX[a])], bx = Xs[j + keel::as<keel::usize>(kCDX[b])];
                    const keel::f64 ay = Ys[i + keel::as<keel::usize>(kCDY[a])], by = Ys[i + keel::as<keel::usize>(kCDY[b])];
                    const keel::f64 az = Zs[k + keel::as<keel::usize>(kCDZ[a])], bz = Zs[k + keel::as<keel::usize>(kCDZ[b])];
                    pts[nPts++] = {ax + t * (bx - ax), ay + t * (by - ay), az + t * (bz - az)};
                }
                if (nPts < 3) continue;
                const keel::usize base = verts.size();
                for (keel::usize p = 0; p < nPts; ++p) verts.push_back(pts[p]);
                for (keel::usize p = 1; p + 1 < nPts; ++p)
                    tris.push_back({base + 1, base + p + 1, base + p + 2});
            }
        }
    }

    Value vMat = Value::matrix(verts.size(), 3, ValueType::DOUBLE, mr);
    for (keel::usize v = 0; v < verts.size(); ++v) {
        vMat.dataMut<keel::f64>()[v] = verts[v][0];
        vMat.dataMut<keel::f64>()[v + verts.size()] = verts[v][1];
        vMat.dataMut<keel::f64>()[v + 2 * verts.size()] = verts[v][2];
    }
    Value fMat = Value::matrix(tris.size(), 3, ValueType::DOUBLE, mr);
    for (keel::usize t = 0; t < tris.size(); ++t) {
        fMat.dataMut<keel::f64>()[t] = keel::as<keel::f64>(tris[t][0]);
        fMat.dataMut<keel::f64>()[t + tris.size()] = keel::as<keel::f64>(tris[t][1]);
        fMat.dataMut<keel::f64>()[t + 2 * tris.size()] = keel::as<keel::f64>(tris[t][2]);
    }

    if (nargout >= 2) {
        outs[0] = keel::move(fMat);
        outs[1] = keel::move(vMat);
        return;
    }
    if (nargout == 1) {
        Value s = numkit::structs::create(mr);
        numkit::structs::fieldMut(s, "faces") = keel::move(fMat);
        numkit::structs::fieldMut(s, "vertices") = keel::move(vMat);
        outs[0] = keel::move(s);
        return;
    }

    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true, true);
    const NodeId pid = scene.createChartNode(ClassId::Patch, axId, false);
    if (scene.hasNode(pid)) {
        scene.seedProperty(pid, "Vertices", keel::move(vMat), mr);
        scene.seedProperty(pid, "Faces", keel::move(fMat), mr);
    }
    scene.syncPatchVerticesAndData(pid, "Vertices", mr);
    setView3D(scene, axId, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = Value();
}

void scene_coneplot(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true, true);
    const NodeId pid = scene.createChartNode(ClassId::Patch, axId, false);
    if (args.size() >= 3) {
        const Value &U = (args.size() >= 6) ? args[3] : args[0];
        const keel::usize n = keel::min<keel::usize>(U.numel(), 64);
        Value verts = Value::matrix(n * 3, 3, ValueType::DOUBLE, mr);
        Value faces = Value::matrix(n, 3, ValueType::DOUBLE, mr);
        for (keel::usize i = 0; i < n; ++i) {
            const keel::f64 x = keel::as<keel::f64>(i + 1);
            const keel::usize b = 3 * i;
            verts.dataMut<keel::f64>()[b] = x; verts.dataMut<keel::f64>()[b + 3 * n] = 0.0; verts.dataMut<keel::f64>()[b + 6 * n] = 0.0;
            verts.dataMut<keel::f64>()[b + 1] = x + 0.5; verts.dataMut<keel::f64>()[b + 1 + 3 * n] = 0.2; verts.dataMut<keel::f64>()[b + 1 + 6 * n] = 0.0;
            verts.dataMut<keel::f64>()[b + 2] = x + 0.5; verts.dataMut<keel::f64>()[b + 2 + 3 * n] = -0.2; verts.dataMut<keel::f64>()[b + 2 + 6 * n] = 0.2;
            faces.dataMut<keel::f64>()[i] = keel::as<keel::f64>(b + 1);
            faces.dataMut<keel::f64>()[i + n] = keel::as<keel::f64>(b + 2);
            faces.dataMut<keel::f64>()[i + 2 * n] = keel::as<keel::f64>(b + 3);
        }
        if (scene.hasNode(pid)) {
            scene.seedProperty(pid, "Vertices", keel::move(verts), mr);
            scene.seedProperty(pid, "Faces", keel::move(faces), mr);
        }
        scene.syncPatchVerticesAndData(pid, "Vertices", mr);
    }
    setView3D(scene, axId, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(pid, mr) : Value();
}

void scene_streamtube(keel::ArrayRef<Value> args, keel::usize nargout,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true, true);
    const NodeId sid = scene.createChartNode(ClassId::Surface, axId, false);
    keel::unused(args);
    setView3D(scene, axId, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(sid, mr) : Value();
}

// ── montage & Polar secondary builtins ──────────────────────────────────

void scene_montage(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (args.empty()) { outs[0] = Value(); return; }
    auto *mr = ctx.engine->allocator();

    keel::i32 reqRows = 0, reqCols = 0;
    keel::usize borderR = 0, borderC = 0;
    keel::f64 bgVal = 0.0;
    const Value *indicesArg = nullptr;
    const Value *rangeArg = nullptr;
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    for (keel::usize i = 1; i + 1 < args.size(); i += 2) {
        if (!args[i].isText()) continue;
        const keel::String k = args[i].toString();
        const Value &v = args[i + 1];
        if (asciiEqualNoCase(k, "Size") && v.isNumeric() && v.numel() >= 2) {
            const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(v, scratch);
            const keel::f64 r = dv[0], c = dv[1];
            if (keel::is_finite(r) && r > 0.0) reqRows = keel::as<keel::i32>(r);
            if (keel::is_finite(c) && c > 0.0) reqCols = keel::as<keel::i32>(c);
        } else if (asciiEqualNoCase(k, "BorderSize") && v.isNumeric() && v.numel() >= 1) {
            const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(v, scratch);
            const keel::f64 r = dv[0];
            const keel::f64 c = (dv.size() >= 2) ? dv[1] : r;
            if (keel::is_finite(r) && r >= 0.0) borderR = keel::as<keel::usize>(r);
            if (keel::is_finite(c) && c >= 0.0) borderC = keel::as<keel::usize>(c);
        } else if (asciiEqualNoCase(k, "BackgroundColor") && v.isNumeric() && v.numel() >= 1) {
            bgVal = numkit::coerce::viewDouble(v, scratch)[0];
        } else if (asciiEqualNoCase(k, "Indices")) {
            indicesArg = &v;
        } else if (asciiEqualNoCase(k, "DisplayRange")) {
            rangeArg = &v;
        }
    }

    keel::Array<Value> frames(mr);
    const Value &in = args[0];
    if (in.isCell()) {
        for (keel::usize i = 0; i < in.numel(); ++i) {
            const Value &el = numkit::cells::at(in, i);
            if (el.isText()) {
                Value outV[1];
                if (forwardExternal(ctx, "imread", keel::ArrayRef<Value>(&el, 1), 1, keel::MutArrayRef<Value>(outV, 1)))
                    frames.push_back(keel::move(outV[0]));
            } else if (!el.isEmpty()) {
                frames.push_back(el);
            }
        }
    } else if (in.isNumeric() || in.isLogical()) {
        const auto &d = in.dims();
        const keel::usize nd = d.ndim();
        const keel::usize H = d.rows(), W = d.cols();
        if (H == 0 || W == 0) { outs[0] = Value(); return; }
        if (nd <= 2) {
            frames.push_back(in);
        } else if (nd == 3) {
            const keel::ArrayRef<keel::f64> inv = numkit::coerce::viewDouble(in, scratch);
            const keel::usize N = d.dim(2), plane = H * W;
            for (keel::usize f = 0; f < N; ++f) {
                Value slice = Value::matrix(H, W, ValueType::DOUBLE, mr);
                for (keel::usize p = 0; p < plane; ++p)
                    slice.dataMut<keel::f64>()[p] = inv[f * plane + p];
                frames.push_back(keel::move(slice));
            }
        } else {
            const keel::ArrayRef<keel::f64> inv = numkit::coerce::viewDouble(in, scratch);
            const keel::usize C = d.dim(2), N = d.dim(3), plane = H * W, frameElems = plane * C;
            for (keel::usize f = 0; f < N; ++f) {
                Value slice = (C == 1) ? Value::matrix(H, W, ValueType::DOUBLE, mr)
                                       : Value::matrix3d(H, W, C, ValueType::DOUBLE, mr);
                for (keel::usize p = 0; p < frameElems; ++p)
                    slice.dataMut<keel::f64>()[p] = inv[f * frameElems + p];
                frames.push_back(keel::move(slice));
            }
        }
    } else {
        outs[0] = Value();
        return;
    }

    keel::Array<keel::usize> sel(mr);
    if (indicesArg && indicesArg->isNumeric() && !indicesArg->isEmpty()) {
        const keel::ArrayRef<keel::f64> idv = numkit::coerce::viewDouble(*indicesArg, scratch);
        for (keel::usize i = 0; i < idv.size(); ++i) {
            const keel::i64 ii = keel::as<keel::i64>(idv[i]);
            if (ii >= 1 && keel::as<keel::usize>(ii) <= frames.size())
                sel.push_back(keel::as<keel::usize>(ii - 1));
        }
    } else {
        for (keel::usize i = 0; i < frames.size(); ++i) sel.push_back(i);
    }
    if (sel.empty()) { outs[0] = Value(); return; }

    const keel::usize nFrames = sel.size();
    keel::usize tileH = 1, tileW = 1, tileC = 1;
    for (keel::usize k = 0; k < nFrames; ++k) {
        const auto &fd = frames[sel[k]].dims();
        tileH = keel::max(tileH, fd.rows());
        tileW = keel::max(tileW, fd.cols());
        if (fd.ndim() >= 3 && fd.dim(2) == 3) tileC = 3;
    }
    keel::usize gridR = 0, gridC = 0;
    if (reqRows > 0 && reqCols > 0) {
        gridR = keel::as<keel::usize>(reqRows); gridC = keel::as<keel::usize>(reqCols);
    } else if (reqRows > 0) {
        gridR = keel::as<keel::usize>(reqRows); gridC = (nFrames + gridR - 1) / gridR;
    } else if (reqCols > 0) {
        gridC = keel::as<keel::usize>(reqCols); gridR = (nFrames + gridC - 1) / gridC;
    } else {
        gridC = keel::max<keel::usize>(1, keel::as<keel::usize>(keel::ceil(keel::sqrt(keel::as<keel::f64>(nFrames)))));
        gridR = (nFrames + gridC - 1) / gridC;
    }

    const keel::usize cellH = tileH + 2 * borderR, cellW = tileW + 2 * borderC;
    const keel::usize outH = gridR * cellH, outW = gridC * cellW;
    Value mosaic = (tileC == 3) ? Value::matrix3d(outH, outW, 3, ValueType::DOUBLE, mr)
                                : Value::matrix(outH, outW, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < outH * outW * tileC; ++i) mosaic.dataMut<keel::f64>()[i] = bgVal;
    const keel::usize outPlane = outH * outW;
    for (keel::usize k = 0; k < nFrames && k < gridR * gridC; ++k) {
        const keel::usize gr = k / gridC, gcIdx = k % gridC;
        const keel::usize r0 = gr * cellH + borderR, c0 = gcIdx * cellW + borderC;
        const Value &fr = frames[sel[k]];
        const keel::ArrayRef<keel::f64> frv = numkit::coerce::viewDouble(fr, scratch);
        const keel::usize fh = keel::min(fr.dims().rows(), tileH), fw = keel::min(fr.dims().cols(), tileW);
        const keel::usize fc = (fr.dims().ndim() >= 3) ? fr.dims().dim(2) : 1;
        const keel::usize fplane = fr.dims().rows() * fr.dims().cols();
        for (keel::usize ch = 0; ch < tileC; ++ch) {
            const keel::usize srcCh = (ch < fc) ? ch : 0;
            for (keel::usize c = 0; c < fw; ++c) {
                for (keel::usize r = 0; r < fh; ++r) {
                    mosaic.dataMut<keel::f64>()[ch * outPlane + (c0 + c) * outH + (r0 + r)] =
                        frv[srcCh * fplane + c * fr.dims().rows() + r];
                }
            }
        }
    }
    keel::Array<Value> showArgs(mr);
    showArgs.push_back(keel::move(mosaic));
    if (rangeArg) showArgs.push_back(*rangeArg);
    forwardExternal(ctx, "imshow", showArgs.as_ref(), nargout, outs);
}

void scene_compass(keel::ArrayRef<Value> args, keel::usize nargout,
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
        const NodeId lid = scene.createChartNode(ClassId::Line, axId, i == 0);
        Value xv = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        Value yv = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        xv.dataMut<keel::f64>()[0] = 0.0; xv.dataMut<keel::f64>()[1] = u;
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

void scene_polar(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ forwardExternal(c, "polarplot", a, no, o); }

void scene_polarbubblechart(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ forwardExternal(c, "polarscatter", a, no, o); }

void scene_polarhistogram(keel::ArrayRef<Value> args, keel::usize nargout,
                          keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty()) { outs[0] = Value(); return; }

    keel::usize idx = 0;
    NodeId paxId = kInvalidNodeId;
    {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h) && scene.classOf(h) == ClassId::PolarAxes) {
            paxId = h;
            idx = 1;
        }
    }
    if (idx >= args.size() || !args[idx].isNumeric()) { outs[0] = Value(); return; }
    const Value &thArg = args[idx++];

    const keel::f64 twoPi = 2.0 * keel::kPi;
    bool explicitEdges = false;
    keel::usize nbins = 0;
    keel::Array<keel::f64> edges(mr);
    if (idx < args.size() && args[idx].isNumeric()) {
        if (args[idx].numel() == 1) {
            nbins = keel::max<keel::usize>(1, keel::as<keel::usize>(keel::max(1.0, args[idx].toScalar())));
        } else if (args[idx].numel() >= 2) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto ev = numkit::coerce::viewDouble(args[idx], scratch);
            edges.reserve(ev.size());
            for (keel::usize i = 0; i < ev.size(); ++i) edges.push_back(ev[i]);
            explicitEdges = (edges.size() >= 2);
            if (explicitEdges) nbins = edges.size() - 1;
        }
        ++idx;
    }

    // Peek Name-Value pairs for NumBins / BinEdges / Normalization
    keel::String normMode = keel::String::from("count", mr);
    for (keel::usize k = idx; k + 1 < args.size(); k += 2) {
        if (!args[k].isText()) continue;
        const keel::String key = args[k].toString();
        if (asciiEqualNoCase(key, "NumBins") && args[k + 1].isNumeric()) {
            nbins = keel::max<keel::usize>(1, keel::as<keel::usize>(keel::max(1.0, args[k + 1].toScalar())));
            explicitEdges = false;
        } else if (asciiEqualNoCase(key, "BinEdges") && args[k + 1].isNumeric() && args[k + 1].numel() >= 2) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto ev = numkit::coerce::viewDouble(args[k + 1], scratch);
            edges.clear();
            edges.reserve(ev.size());
            for (keel::usize i = 0; i < ev.size(); ++i) edges.push_back(ev[i]);
            explicitEdges = (edges.size() >= 2);
            if (explicitEdges) nbins = edges.size() - 1;
        } else if (asciiEqualNoCase(key, "Normalization") && args[k + 1].isText()) {
            normMode = args[k + 1].toString();
            normMode.to_ascii_lower_in_place();
        }
    }

    if (!explicitEdges) {
        if (nbins == 0) nbins = 20;
        edges.clear();
        edges.reserve(nbins + 1);
        for (keel::usize b = 0; b <= nbins; ++b)
            edges.push_back(twoPi * keel::as<keel::f64>(b) / keel::as<keel::f64>(nbins));
    }

    keel::Array<keel::f64> counts(nbins, 0.0, mr);
    keel::f64 totalValid = 0.0;
    {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> thv = numkit::coerce::viewDouble(thArg, scratch);
        for (keel::usize i = 0; i < thv.size(); ++i) {
            keel::f64 th = thv[i];
            if (!keel::is_finite(th)) continue;
            if (!explicitEdges) {
                th = keel::fmod(th, twoPi);
                if (th < 0.0) th += twoPi;
                keel::usize b = keel::as<keel::usize>(keel::floor(th / twoPi * keel::as<keel::f64>(nbins)));
                if (b >= nbins) b = nbins - 1;
                counts[b] += 1.0;
                totalValid += 1.0;
            } else {
                for (keel::usize b = 0; b < nbins; ++b) {
                    const bool inBin = (b + 1 == nbins)
                        ? (th >= edges[b] && th <= edges[b + 1])
                        : (th >= edges[b] && th < edges[b + 1]);
                    if (inBin) {
                        counts[b] += 1.0;
                        totalValid += 1.0;
                        break;
                    }
                }
            }
        }
    }

    // Apply normalization
    if (totalValid > 0.0) {
        if (normMode == "probability") {
            for (keel::usize b = 0; b < nbins; ++b) counts[b] /= totalValid;
        } else if (normMode == "pdf") {
            for (keel::usize b = 0; b < nbins; ++b) {
                const keel::f64 w = keel::max(1e-12, edges[b + 1] - edges[b]);
                counts[b] /= (totalValid * w);
            }
        } else if (normMode == "countdensity") {
            for (keel::usize b = 0; b < nbins; ++b) {
                const keel::f64 w = keel::max(1e-12, edges[b + 1] - edges[b]);
                counts[b] /= w;
            }
        } else if (normMode == "cumcount") {
            keel::f64 acc = 0.0;
            for (keel::usize b = 0; b < nbins; ++b) { acc += counts[b]; counts[b] = acc; }
        } else if (normMode == "cdf") {
            keel::f64 acc = 0.0;
            for (keel::usize b = 0; b < nbins; ++b) { acc += counts[b]; counts[b] = acc / totalValid; }
        }
    }

    if (paxId == kInvalidNodeId) {
        const NodeId cur = scene.currentAxesId();
        if (scene.classOf(cur) == ClassId::PolarAxes) {
            paxId = cur;
        } else if (scene.classOf(cur) == ClassId::Axes && scene.childIds(cur).empty()) {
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

    const NodeId hid = scene.createChartNode(ClassId::Histogram, paxId, true);
    if (scene.hasNode(hid)) {
        Value edgesVal = Value::matrix(1, nbins + 1, ValueType::DOUBLE, mr);
        Value valsVal = Value::matrix(1, nbins, ValueType::DOUBLE, mr);
        for (keel::usize b = 0; b <= nbins; ++b) edgesVal.dataMut<keel::f64>()[b] = edges[b];
        keel::f64 maxVal = 0.0;
        for (keel::usize b = 0; b < nbins; ++b) {
            valsVal.dataMut<keel::f64>()[b] = counts[b];
            if (counts[b] > maxVal) maxVal = counts[b];
        }
        scene.seedProperty(hid, "Data", thArg, mr);
        scene.seedProperty(hid, "BinEdges", keel::move(edgesVal), mr);
        scene.seedProperty(hid, "Values", keel::move(valsVal), mr);
        scene.seedProperty(hid, "NumBins", Value::scalar(keel::as<keel::f64>(nbins), mr), mr);
        scene.seedProperty(hid, "FaceAlpha", Value::scalar(0.6, mr), mr);
        if (idx < args.size())
            applyNameValuePairs(scene, hid, args, idx, mr);
        if (maxVal > 0.0) {
            Value rlim = Value::matrix(1, 2, ValueType::DOUBLE, mr);
            rlim.dataMut<keel::f64>()[0] = 0.0;
            rlim.dataMut<keel::f64>()[1] = maxVal * 1.1;
            scene.setProperty(paxId, "RLim", rlim, mr);
        }
    }
    scene.recomputeAxesAutoLimits(paxId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(hid, mr) : Value();
}

void polarPropCore(keel::StringRef prop, keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    NodeId paxId = (leadingAx != kInvalidNodeId) ? leadingAx : scene.currentAxesId();
    if (scene.classOf(paxId) != ClassId::PolarAxes)
        paxId = scene.createPolarAxes();
    if (idx >= args.size()) {
        outs[0] = scene.getProperty(paxId, prop, mr);
        return;
    }
    scene.setProperty(paxId, prop, args[idx], mr);
    outs[0] = (nargout >= 1) ? scene.getProperty(paxId, prop, mr) : Value();
}

void scene_thetadir(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ polarPropCore("ThetaDir", a, no, o, c); }
void scene_thetazero(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ polarPropCore("ThetaZeroLocation", a, no, o, c); }
void scene_thetaticklabels(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ polarPropCore("ThetaTickLabel", a, no, o, c); }
void scene_rticklabels(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ polarPropCore("RTickLabel", a, no, o, c); }


constexpr SceneBuiltinEntry kEntries[] = {
    {"surface", "isosurface",     &scene_isosurface},
    {"surface", "coneplot",       &scene_coneplot},
    {"surface", "streamtube",     &scene_streamtube},
    {"image",   "montage",           &scene_montage},
    {"polar",   "compass",           &scene_compass},
    {"polar",   "polar",             &scene_polar},
    {"polar",   "polarhistogram",    &scene_polarhistogram},
    {"polar",   "polarbubblechart",  &scene_polarbubblechart},
    {"polar",   "rose",              &scene_polarhistogram},
    {"polar",   "thetadir",          &scene_thetadir},
    {"polar",   "thetazero",         &scene_thetazero},
    {"polar",   "thetazerolocation", &scene_thetazero},
    {"polar",   "thetaticklabels",   &scene_thetaticklabels},
    {"polar",   "rticklabels",       &scene_rticklabels},
};

} // anonymous namespace

void registerSceneExtraBuiltins(Engine &engine)
{
    registerExtraCameraLighting(engine);
    registerExtraStatsGeo(engine);
    registerExtraFuncStreamTri(engine);
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
