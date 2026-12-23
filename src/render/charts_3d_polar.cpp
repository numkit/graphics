// src/graphics/render/render_3d_polar.cpp
//
// Polar axes renderer and orthographic 3-D renderer (surf / mesh / waterfall / plot3).

#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/math.h>
#include <keel/array.h>

namespace numkit::figrender::detail {

void render3dContent(const RenderAxes &ax, const Rect &plot, keel::f64 uiScale,
                     keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface)
{
    const RenderRgb axisCol = axisColFor(darkSurface);
    const RenderRgb textCol = textColFor(darkSurface);
    const RenderRgb gridCol = majorGridColFor(ax, darkSurface);
    keel::f64 xlo3 = +keel::kInf, xhi3 = -keel::kInf;
    keel::f64 ylo3 = +keel::kInf, yhi3 = -keel::kInf;
    keel::f64 zlo3 = +keel::kInf, zhi3 = -keel::kInf;
    auto acc = [](keel::f64 &lo, keel::f64 &hi, keel::f64 v) {
        if (!keel::is_finite(v)) return;
        lo = keel::min(lo, v);
        hi = keel::max(hi, v);
    };

    struct SurfGrid {
        const RenderDataset *ds = nullptr;
        keel::Array<keel::f64> gx;
        keel::Array<keel::f64> gy;
        keel::usize r = 0;
        keel::usize c = 0;
    };
    keel::Array<SurfGrid> grids;

    for (const auto &ds : ax.datasets) {
        if (!ds.visible || !is3dDataset(ax, ds))
            continue;
        if (ds.kind == RenderChartKind::Surface || ds.kind == RenderChartKind::Contour) {
            if (ds.zRows == 0 || ds.zCols == 0 || ds.z.size() < ds.zRows * ds.zCols)
                continue;
            SurfGrid g;
            g.ds = &ds;
            g.r = ds.zRows;
            g.c = ds.zCols;
            g.gx.reserve(g.c);
            g.gy.reserve(g.r);
            for (keel::usize cc = 0; cc < g.c; ++cc)
                g.gx.push_back(ds.x.empty() ? keel::as<keel::f64>(cc + 1)
                    : ((ds.xRows > 1 && ds.xCols == g.c) ? ds.x[cc] : ds.x[keel::min(cc, ds.x.size() - 1)]));
            for (keel::usize rr = 0; rr < g.r; ++rr)
                g.gy.push_back(ds.y.empty() ? keel::as<keel::f64>(rr + 1)
                    : ((ds.yRows == g.r && ds.yCols > 1) ? ds.y[rr * ds.yCols] : ds.y[keel::min(rr, ds.y.size() - 1)]));
            for (keel::usize rr = 0; rr < g.r; ++rr)
                for (keel::usize cc = 0; cc < g.c; ++cc) {
                    acc(xlo3, xhi3, g.gx[cc]);
                    acc(ylo3, yhi3, g.gy[rr]);
                    acc(zlo3, zhi3, ds.z[rr * g.c + cc]);
                }
            if (ds.kind == RenderChartKind::Surface) {
                grids.push_back(keel::move(g));
            }
        } else {
            const keel::usize n = keel::min(keel::min(ds.x.size(), ds.y.size()), ds.z.size());
            for (keel::usize k = 0; k < n; ++k) {
                acc(xlo3, xhi3, ds.x[k]);
                acc(ylo3, yhi3, ds.y[k]);
                acc(zlo3, zhi3, ds.z[k]);
            }
        }
    }

    if (!(xhi3 > xlo3)) { xlo3 = 0.0; xhi3 = 1.0; }
    if (!(yhi3 > ylo3)) { ylo3 = 0.0; yhi3 = 1.0; }
    if (!(zhi3 > zlo3)) { zlo3 = 0.0; zhi3 = 1.0; }
    if (ax.hasXLim) { xlo3 = ax.xLo; xhi3 = ax.xHi; }
    if (ax.hasYLim) { ylo3 = ax.yLo; yhi3 = ax.yHi; }
    if (ax.hasZLim) { zlo3 = ax.zLo; zhi3 = ax.zHi; }

    const keel::f64 clo3 = ax.hasCLim ? ax.cLo : zlo3;
    const keel::f64 chi3 = ax.hasCLim ? ax.cHi : zhi3;
    const keel::f64 cspan = (chi3 > clo3) ? (chi3 - clo3) : 1.0;
    auto zColor = [&](keel::f64 z) -> RenderRgb {
        const keel::f64 zv = keel::is_finite(z) ? z : clo3;
        return sampleColormap((zv - clo3) / cspan, ax.colormapName.as_ref(), ax.customColormap.as_ref());
    };

    // Standard right-handed orthographic camera view(az, el):
    // az=0, el=90 => +X right, +Y up, +Z toward viewer.
    const keel::f64 az = ax.viewAz * (keel::kPi / 180.0);
    const keel::f64 el = ax.viewEl * (keel::kPi / 180.0);
    const keel::f64 sAz = keel::sin(az), cAz = keel::cos(az);
    const keel::f64 sEl = keel::sin(el), cEl = keel::cos(el);
    const keel::f64 ex =  sAz * cEl;
    const keel::f64 ey = -cAz * cEl;
    const keel::f64 ez =  sEl;

    auto norm3 = [](keel::f64 v, keel::f64 lo, keel::f64 hi) noexcept {
        return hi > lo ? (v - lo) / (hi - lo) - 0.5 : 0.0;
    };
    auto proj = [&](keel::f64 x, keel::f64 y, keel::f64 z,
                    keel::f64 &sx, keel::f64 &sy, keel::f64 &depth) noexcept {
        const keel::f64 xn = norm3(x, xlo3, xhi3);
        const keel::f64 yn = norm3(y, ylo3, yhi3);
        const keel::f64 zn = norm3(z, zlo3, zhi3);
        sx    =  xn * cAz + yn * sAz;
        sy    = (-xn * sAz + yn * cAz) * sEl + zn * cEl;
        depth =  xn * ex + yn * ey + zn * ez; // larger => closer to camera
    };

    keel::f64 minSx = +keel::kInf, maxSx = -keel::kInf;
    keel::f64 minSy = +keel::kInf, maxSy = -keel::kInf;
    for (keel::i32 corner = 0; corner < 8; ++corner) {
        keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
        proj((corner & 1) ? xhi3 : xlo3, (corner & 2) ? yhi3 : ylo3,
             (corner & 4) ? zhi3 : zlo3, sx, sy, d);
        minSx = keel::min(minSx, sx); maxSx = keel::max(maxSx, sx);
        minSy = keel::min(minSy, sy); maxSy = keel::max(maxSy, sy);
    }
    const keel::f64 spanX = keel::max(1e-9, maxSx - minSx);
    const keel::f64 spanY = keel::max(1e-9, maxSy - minSy);
    const bool stretchToFill = !ax.hasDataAspectRatio && !ax.hasPlotBoxAspectRatio;
    const keel::f64 scX = (plot.x1 - plot.x0) / spanX;
    const keel::f64 scY = (plot.y1 - plot.y0) / spanY;
    const keel::f64 scUni = keel::min(scX, scY);
    auto PX = [&](keel::f64 sx) noexcept {
        return stretchToFill
                   ? (plot.x0 + (sx - minSx) * scX)
                   : ((plot.x0 + plot.x1) * 0.5 + (sx - (minSx + maxSx) * 0.5) * scUni);
    };
    auto PY = [&](keel::f64 sy) noexcept {
        return stretchToFill
                   ? (plot.y1 - (sy - minSy) * scY)
                   : ((plot.y0 + plot.y1) * 0.5 - (sy - (minSy + maxSy) * 0.5) * scUni);
    };
    auto projPx = [&](keel::f64 x, keel::f64 y, keel::f64 z, keel::f64 &px, keel::f64 &py) noexcept {
        keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
        proj(x, y, z, sx, sy, d);
        px = PX(sx);
        py = PY(sy);
    };

    const keel::f64 plotWPt = (plot.x1 - plot.x0) / keel::max(uiScale, 1e-6);
    const keel::f64 plotHPt = (plot.y1 - plot.y0) / keel::max(uiScale, 1e-6);
    const keel::Array<keel::f64> tx = !ax.xTicks.empty()
                                          ? ax.xTicks.clone()
                                          : niceTicksForAxis(xlo3, xhi3,
                                                             projected3dAxisPt(plotWPt, plotHPt, ax.viewAz, ax.viewEl, 'x'),
                                                             false);
    const keel::Array<keel::f64> ty = !ax.yTicks.empty()
                                          ? ax.yTicks.clone()
                                          : niceTicksForAxis(ylo3, yhi3,
                                                             projected3dAxisPt(plotWPt, plotHPt, ax.viewAz, ax.viewEl, 'y'),
                                                             false);
    const keel::Array<keel::f64> tz = !ax.zTicks.empty()
                                          ? ax.zTicks.clone()
                                          : niceTicksForAxis(zlo3, zhi3,
                                                             projected3dAxisPt(plotWPt, plotHPt, ax.viewAz, ax.viewEl, 'z'),
                                                             false);

    const keel::f64 bx[2] = {xlo3, xhi3};
    const keel::f64 by[2] = {ylo3, yhi3};
    const keel::f64 bz[2] = {zlo3, zhi3};
    const keel::i32 backX = (ex >= 0.0) ? 0 : 1;
    const keel::i32 backY = (ey >= 0.0) ? 0 : 1;
    const keel::i32 backZ = (ez >= 0.0) ? 0 : 1;
    const keel::i32 frontX = 1 - backX;
    const keel::i32 frontY = 1 - backY;
    const keel::i32 frontZ = 1 - backZ;

    // Identify the leftmost (x, y) corner for the vertical Z-axis ruler.
    keel::i32 zCornerX = 0, zCornerY = 0;
    keel::f64 minCornerSx = +keel::kInf;
    for (keel::i32 ix = 0; ix <= 1; ++ix) {
        for (keel::i32 iy = 0; iy <= 1; ++iy) {
            keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
            proj(bx[ix], by[iy], bz[backZ], sx, sy, d);
            if (sx < minCornerSx) {
                minCornerSx = sx;
                zCornerX = ix;
                zCornerY = iy;
            }
        }
    }

    const keel::f64 gridW = keel::max(1.0, 0.85 * uiScale);
    const keel::f64 boxW = keel::max(0.75, ax.lineWidth * uiScale);
    const keel::f64 xEps = (xhi3 - xlo3) * 1e-6;
    const keel::f64 yEps = (yhi3 - ylo3) * 1e-6;
    const keel::f64 zEps = (zhi3 - zlo3) * 1e-6;

    auto add3dSeg = [&](keel::f64 x0, keel::f64 y0, keel::f64 z0,
                        keel::f64 x1, keel::f64 y1, keel::f64 z1,
                        RenderRgb col, keel::f64 w,
                        RenderLineStyle ls = RenderLineStyle::Solid) {
        keel::f64 p0x = 0.0, p0y = 0.0, p1x = 0.0, p1y = 0.0;
        projPx(x0, y0, z0, p0x, p0y);
        projPx(x1, y1, z1, p1x, p1y);
        addSeg(out, p0x, p0y, p1x, p1y, col, w, ls);
    };

    // 1. Back-wall grids & subtle back-wall frame edges (behind 3D geometry).
    if (ax.axisVisible) {
        const bool drawXG = ax.xGrid || (ax.gridMajor && !ax.yGrid && !ax.zGrid);
        const bool drawYG = ax.yGrid || (ax.gridMajor && !ax.xGrid && !ax.zGrid);
        const bool drawZG = ax.zGrid || (ax.gridMajor && !ax.xGrid && !ax.yGrid);

        if (drawXG) {
            for (keel::f64 v : tx) {
                if (v < xlo3 - xEps || v > xhi3 + xEps) continue;
                add3dSeg(v, ylo3, bz[backZ], v, yhi3, bz[backZ], gridCol, gridW, ax.gridLineStyle);
                add3dSeg(v, by[backY], zlo3, v, by[backY], zhi3, gridCol, gridW, ax.gridLineStyle);
            }
        }
        if (drawYG) {
            for (keel::f64 v : ty) {
                if (v < ylo3 - yEps || v > yhi3 + yEps) continue;
                add3dSeg(xlo3, v, bz[backZ], xhi3, v, bz[backZ], gridCol, gridW, ax.gridLineStyle);
                add3dSeg(bx[backX], v, zlo3, bx[backX], v, zhi3, gridCol, gridW, ax.gridLineStyle);
            }
        }
        if (drawZG) {
            for (keel::f64 v : tz) {
                if (v < zlo3 - zEps || v > zhi3 + zEps) continue;
                add3dSeg(bx[backX], ylo3, v, bx[backX], yhi3, v, gridCol, gridW, ax.gridLineStyle);
                add3dSeg(xlo3, by[backY], v, xhi3, by[backY], v, gridCol, gridW, ax.gridLineStyle);
            }
        }

        // Back-wall perimeter edges (light gray when Box='off', dark when Box='on').
        const RenderRgb wallEdgeCol = ax.boxOn ? axisCol : gridCol;
        const keel::f64 wallEdgeW = ax.boxOn ? boxW : gridW;
        // Floor edges
        add3dSeg(xlo3, by[backY], bz[backZ], xhi3, by[backY], bz[backZ], wallEdgeCol, wallEdgeW);
        add3dSeg(bx[backX], ylo3, bz[backZ], bx[backX], yhi3, bz[backZ], wallEdgeCol, wallEdgeW);
        // Back vertical corner and top edges of the 2 vertical back walls
        add3dSeg(bx[backX], by[backY], zlo3, bx[backX], by[backY], zhi3, wallEdgeCol, wallEdgeW);
        add3dSeg(xlo3, by[backY], bz[frontZ], xhi3, by[backY], bz[frontZ], wallEdgeCol, wallEdgeW);
        add3dSeg(bx[backX], ylo3, bz[frontZ], bx[backX], yhi3, bz[frontZ], wallEdgeCol, wallEdgeW);
        // Side vertical edges of the back walls (skip the Z ruler edge, drawn dark below)
        if (!(backX == zCornerX && frontY == zCornerY))
            add3dSeg(bx[backX], by[frontY], zlo3, bx[backX], by[frontY], zhi3, wallEdgeCol, wallEdgeW);
        if (!(frontX == zCornerX && backY == zCornerY))
            add3dSeg(bx[frontX], by[backY], zlo3, bx[frontX], by[backY], zhi3, wallEdgeCol, wallEdgeW);
    }

    // 2. 3D Surfaces, Meshes, and Waterfalls (painter-sorted back-to-front).
    const RenderRgb defaultSurfEdge(38u, 38u, 38u);
    for (const auto &g : grids) {
        if (g.ds->kind == RenderChartKind::Waterfall) {
            for (keel::usize rr = 0; rr < g.r; ++rr) {
                for (keel::usize cc = 0; cc + 1 < g.c; ++cc) {
                    const keel::f64 z0 = g.ds->z[rr * g.c + cc];
                    const keel::f64 z1 = g.ds->z[rr * g.c + cc + 1];
                    if (!keel::is_finite(z0) || !keel::is_finite(z1)) continue;
                    add3dSeg(g.gx[cc], g.gy[rr], z0, g.gx[cc + 1], g.gy[rr], z1, zColor(z0), 1.2 * uiScale);
                }
            }
            continue;
        }
        if (g.r < 2 || g.c < 2)
            continue;
        struct Quad {
            keel::f64 px[4], py[4], qz[4], depth;
            RenderRgb faceCol;
        };
        keel::Array<Quad> quads;
        quads.reserve((g.r - 1) * (g.c - 1));
        for (keel::usize rr = 0; rr + 1 < g.r; ++rr) {
            for (keel::usize cc = 0; cc + 1 < g.c; ++cc) {
                const keel::f64 z00 = g.ds->z[rr * g.c + cc];
                const keel::f64 z10 = g.ds->z[(rr + 1) * g.c + cc];
                const keel::f64 z01 = g.ds->z[rr * g.c + cc + 1];
                const keel::f64 z11 = g.ds->z[(rr + 1) * g.c + cc + 1];
                if (!keel::is_finite(z00) || !keel::is_finite(z10)
                    || !keel::is_finite(z01) || !keel::is_finite(z11))
                    continue;
                const keel::f64 qx[4] = {g.gx[cc], g.gx[cc + 1], g.gx[cc + 1], g.gx[cc]};
                const keel::f64 qy[4] = {g.gy[rr], g.gy[rr], g.gy[rr + 1], g.gy[rr + 1]};
                const keel::f64 qz[4] = {z00, z01, z11, z10};
                Quad q;
                q.depth = 0.0;
                for (keel::i32 k = 0; k < 4; ++k) {
                    keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
                    proj(qx[k], qy[k], qz[k], sx, sy, d);
                    q.px[k] = PX(sx);
                    q.py[k] = PY(sy);
                    q.qz[k] = qz[k];
                    q.depth += d;
                }
                q.depth *= 0.25;
                q.faceCol = g.ds->hasFaceColor ? g.ds->faceColor : zColor(z00);
                quads.push_back(q);
            }
        }
        keel::sort(quads.begin(), quads.end(),
                   [](const Quad &a, const Quad &b) { return a.depth < b.depth; });
        const keel::f64 lwPts = g.ds->lineWidth > 0.0 ? g.ds->lineWidth : 0.5;
        const keel::f64 edgeW = keel::max(0.75, lwPts * ptToPx);
        const RenderRgb fixedEdgeCol = g.ds->hasEdgeColor ? g.ds->edgeColor : defaultSurfEdge;
        for (const auto &q : quads) {
            if (!g.ds->faceNone) {
                const keel::f64 qxs[4] = {q.px[0], q.px[1], q.px[2], q.px[3]};
                const keel::f64 qys[4] = {q.py[0], q.py[1], q.py[2], q.py[3]};
                addPoly(out, qxs, qys, q.faceCol, true);
            }
            if (!g.ds->edgeNone) {
                if (g.ds->edgeFlat) {
                    for (keel::i32 e = 0; e < 4; ++e) {
                        const keel::i32 en = (e + 1) & 3;
                        const RenderRgb ec = zColor(0.5 * (q.qz[e] + q.qz[en]));
                        addSeg(out, q.px[e], q.py[e], q.px[en], q.py[en], ec, edgeW);
                    }
                } else {
                    const keel::f64 exs[5] = {q.px[0], q.px[1], q.px[2], q.px[3], q.px[0]};
                    const keel::f64 eys[5] = {q.py[0], q.py[1], q.py[2], q.py[3], q.py[0]};
                    addLine(out, exs, eys, fixedEdgeCol, edgeW);
                }
            }
        }
    }

    // 2.5. 3D Floor / Volume Contours (`contour3`, `surfc`), Waterfall curtains, 3D Polygons
    for (const auto &ds : ax.datasets) {
        if (!ds.visible || !is3dDataset(ax, ds)) continue;
        if (ds.kind == RenderChartKind::Contour) {
            if (ds.zRows < 2 || ds.zCols < 2 || ds.z.size() < ds.zRows * ds.zCols) continue;
            keel::Array<keel::f64> levels = !ds.levels.empty() ? ds.levels.clone() : niceTicks(zlo3, zhi3, 10);
            const keel::f64 lw = keel::max(0.85, (ds.lineWidth > 0.0 ? ds.lineWidth : 0.9) * ptToPx);
            auto cxAt = [&](keel::usize c) { return ds.x.empty() ? keel::as<keel::f64>(c + 1) : ds.x[keel::min(c, ds.x.size() - 1)]; };
            auto cyAt = [&](keel::usize r) { return ds.y.empty() ? keel::as<keel::f64>(r + 1) : ds.y[keel::min(r, ds.y.size() - 1)]; };
            for (keel::f64 lv : levels) {
                if (!keel::is_finite(lv)) continue;
                const keel::f64 zPlane = ds.contourAtZMin ? zlo3 : lv;
                const RenderRgb lc = zColor(lv);
                for (keel::usize r = 0; r + 1 < ds.zRows; ++r) {
                    const keel::f64 y0 = cyAt(r), y1 = cyAt(r + 1);
                    for (keel::usize c = 0; c + 1 < ds.zCols; ++c) {
                        const keel::f64 z0 = ds.z[r * ds.zCols + c];
                        const keel::f64 z1 = ds.z[r * ds.zCols + c + 1];
                        const keel::f64 z2 = ds.z[(r + 1) * ds.zCols + c + 1];
                        const keel::f64 z3 = ds.z[(r + 1) * ds.zCols + c];
                        if (!keel::is_finite(z0) || !keel::is_finite(z1) || !keel::is_finite(z2) || !keel::is_finite(z3)) continue;
                        const keel::f64 x0 = cxAt(c), x1 = cxAt(c + 1);
                        keel::f64 px[4], py[4];
                        keel::i32 cnt = 0;
                        auto edgePt = [&](keel::f64 ax0, keel::f64 ay0, keel::f64 az0, keel::f64 ax1, keel::f64 ay1, keel::f64 az1) {
                            const keel::f64 dz = az1 - az0;
                            const keel::f64 t = keel::abs(dz) > 1e-15 ? keel::clamp((lv - az0) / dz, 0.0, 1.0) : 0.5;
                            projPx(ax0 + t * (ax1 - ax0), ay0 + t * (ay1 - ay0), zPlane, px[cnt], py[cnt]);
                            ++cnt;
                        };
                        if ((z0 < lv) != (z1 < lv)) edgePt(x0, y0, z0, x1, y0, z1);
                        if ((z1 < lv) != (z2 < lv)) edgePt(x1, y0, z1, x1, y1, z2);
                        if ((z2 < lv) != (z3 < lv)) edgePt(x1, y1, z2, x0, y1, z3);
                        if ((z3 < lv) != (z0 < lv)) edgePt(x0, y1, z3, x0, y0, z0);
                        if (cnt >= 2) addSeg(out, px[0], py[0], px[1], py[1], lc, lw, ds.lineStyle);
                        if (cnt == 4) addSeg(out, px[2], py[2], px[3], py[3], lc, lw, ds.lineStyle);
                    }
                }
            }
        } else if ((ds.kind == RenderChartKind::Waterfall || ds.kind == RenderChartKind::Polygon) && !ds.z.empty()) {
            const keel::usize nf = ds.xRows > 0 ? ds.xRows : 1;
            const keel::usize vpf = ds.xCols > 0 ? ds.xCols : ds.x.size();
            if (vpf < 3) continue;
            struct Face3 { keel::Array<keel::f64> px, py; keel::f64 depth, zAvg; };
            keel::Array<Face3> faces;
            faces.reserve(nf);
            for (keel::usize f = 0; f < nf; ++f) {
                Face3 fc;
                keel::f64 dsum = 0.0, zsum = 0.0;
                keel::usize valid = 0;
                const keel::usize base = f * vpf;
                for (keel::usize k = 0; k < vpf && (base + k) < ds.x.size() && (base + k) < ds.y.size() && (base + k) < ds.z.size(); ++k) {
                    const keel::f64 xv = ds.x[base + k], yv = ds.y[base + k], zv = ds.z[base + k];
                    if (!keel::is_finite(xv) || !keel::is_finite(yv) || !keel::is_finite(zv)) continue;
                    keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
                    proj(xv, yv, zv, sx, sy, d);
                    fc.px.push_back(PX(sx)); fc.py.push_back(PY(sy));
                    dsum += d; zsum += zv; ++valid;
                }
                if (valid >= 3) {
                    fc.depth = dsum / keel::as<keel::f64>(valid);
                    fc.zAvg = zsum / keel::as<keel::f64>(valid);
                    faces.push_back(keel::move(fc));
                }
            }
            keel::sort(faces.begin(), faces.end(), [](const Face3 &a, const Face3 &b) { return a.depth < b.depth; });
            const keel::f64 ew = keel::max(0.85, (ds.lineWidth > 0.0 ? ds.lineWidth : 0.8) * ptToPx);
            const RenderRgb fixedFill = ds.hasFaceColor ? ds.faceColor : plotBoxBgFor(darkSurface);
            const bool isWaterfall = (ds.kind == RenderChartKind::Waterfall);
            const bool whiteFace = !ds.hasFaceColor || (ds.faceColor.r >= 250u && ds.faceColor.g >= 250u && ds.faceColor.b >= 250u);
            for (const auto &fc : faces) {
                if (!ds.faceNone) {
                    const RenderRgb fillCol = (isWaterfall && whiteFace) ? plotBoxBgFor(darkSurface) : fixedFill;
                    addPoly(out, fc.px.as_ref(), fc.py.as_ref(), fillCol, true);
                }
                if (!ds.edgeNone) {
                    if (isWaterfall) {
                        addLine(out, fc.px.as_ref(), fc.py.as_ref(), ds.hasEdgeColor ? ds.edgeColor : zColor(fc.zAvg), ew);
                    } else {
                        keel::Array<keel::f64> edgeX = fc.px.clone(), edgeY = fc.py.clone();
                        edgeX.push_back(fc.px[0]); edgeY.push_back(fc.py[0]);
                        addLine(out, edgeX.as_ref(), edgeY.as_ref(), ds.hasEdgeColor ? ds.edgeColor : zColor(fc.zAvg), ew);
                    }
                }
            }
        }
    }

    // 3. 3D Line / Plot3, Scatter3, Stem3, Quiver3 curves.
    keel::usize p3Idx = 0;
    for (const auto &ds : ax.datasets) {
        if (!ds.visible || !is3dDataset(ax, ds)) continue;
        if (ds.kind != RenderChartKind::Mesh && ds.kind != RenderChartKind::Plot3 &&
            ds.kind != RenderChartKind::Scatter && ds.kind != RenderChartKind::Stem &&
            ds.kind != RenderChartKind::Quiver)
            continue;
        const keel::usize n = keel::min(keel::min(ds.x.size(), ds.y.size()), ds.z.size());
        const RenderRgb baseCol = ds.hasColor ? ds.color : seriesPalette()[p3Idx % seriesPalette().size()];
        ++p3Idx;
        const keel::f64 lwPts = ds.lineWidth > 0.0 ? ds.lineWidth : 0.8;
        const keel::f64 lw = keel::max(0.75, lwPts * ptToPx);
        const keel::f64 ms = (ds.markerSize > 0.0 ? ds.markerSize : 6.0) * ptToPx;

        if (ds.kind == RenderChartKind::Scatter) {
            const keel::StringRef mk = ds.marker.empty() ? keel::StringRef("o") : ds.marker.as_ref();
            keel::f64 scLo = clo3, scHi = chi3;
            if (!ax.hasCLim && ds.cdataCols == 1 && !ds.cdata.empty()) {
                scLo = +keel::kInf; scHi = -keel::kInf;
                for (keel::f64 cv : ds.cdata) {
                    if (keel::is_finite(cv)) { scLo = keel::min(scLo, cv); scHi = keel::max(scHi, cv); }
                }
                if (!(scHi > scLo)) { scLo = clo3; scHi = chi3; }
            }
            const keel::f64 scSpan = (scHi > scLo) ? (scHi - scLo) : 1.0;
            for (keel::usize k = 0; k < n; ++k) {
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k])) continue;
                keel::f64 px = 0.0, py = 0.0;
                projPx(ds.x[k], ds.y[k], ds.z[k], px, py);
                const keel::f64 sz = (k < ds.sizes.size() && ds.sizes[k] > 0.0) ? keel::max(2.5, keel::sqrt(ds.sizes[k]) * ptToPx) : ms;
                RenderRgb ptCol = baseCol;
                if (ds.cdataCols == 1 && k < ds.cdata.size() && keel::is_finite(ds.cdata[k])) {
                    ptCol = sampleColormap((ds.cdata[k] - scLo) / scSpan, ax.colormapName.as_ref(), ax.customColormap.as_ref());
                }
                const bool filled = ds.hasMarkerFaceColor || ds.markerFaceAuto || ds.markerFaceFlat;
                addMarker(out, px, py, sz, ds.hasMarkerEdgeColor ? ds.markerEdgeColor : ptCol, mk,
                          filled, ds.hasMarkerFaceColor ? ds.markerFaceColor : ptCol,
                          ds.markerEdgeNone, lw);
            }
        } else if (ds.kind == RenderChartKind::Stem) {
            const keel::StringRef mk = ds.marker.empty() ? keel::StringRef("o") : ds.marker.as_ref();
            const bool filled = ds.hasMarkerFaceColor || ds.markerFaceAuto || ds.markerFaceFlat;
            for (keel::usize k = 0; k < n; ++k) {
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k])) continue;
                add3dSeg(ds.x[k], ds.y[k], ds.baseValue, ds.x[k], ds.y[k], ds.z[k], baseCol, lw, ds.lineStyle);
                keel::f64 px = 0.0, py = 0.0;
                projPx(ds.x[k], ds.y[k], ds.z[k], px, py);
                addMarker(out, px, py, ms, baseCol, mk, filled, baseCol, false, lw);
            }
        } else if (ds.kind == RenderChartKind::Quiver) {
            const keel::f64 qScale = computeQuiverScale(ds);
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 u = (k < ds.u.size() ? ds.u[k] : 0.0) * qScale;
                const keel::f64 v = (k < ds.v.size() ? ds.v[k] : 0.0) * qScale;
                const keel::f64 w = (k < ds.w.size() ? ds.w[k] : 0.0) * qScale;
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k]) ||
                    !keel::is_finite(u) || !keel::is_finite(v) || !keel::is_finite(w)) continue;
                keel::f64 p0x = 0.0, p0y = 0.0, p1x = 0.0, p1y = 0.0;
                projPx(ds.x[k], ds.y[k], ds.z[k], p0x, p0y);
                projPx(ds.x[k] + u, ds.y[k] + v, ds.z[k] + w, p1x, p1y);
                addSeg(out, p0x, p0y, p1x, p1y, baseCol, lw);
                const keel::f64 dx = p1x - p0x, dy = p1y - p0y;
                const keel::f64 len = keel::hypot(dx, dy);
                if (len > 1.0) {
                    const keel::f64 hl = keel::min(len * 0.40, keel::max(3.5 * uiScale, len * 0.28));
                    const keel::f64 ux = dx / len, uy = dy / len;
                    const keel::f64 c1 = keel::cos(0.38), s1 = keel::sin(0.38);
                    addSeg(out, p1x - hl * (ux * c1 - uy * s1), p1y - hl * (uy * c1 + ux * s1), p1x, p1y, baseCol, lw);
                    addSeg(out, p1x - hl * (ux * c1 + uy * s1), p1y - hl * (uy * c1 - ux * s1), p1x, p1y, baseCol, lw);
                }
            }
        } else if (ds.kind == RenderChartKind::Plot3) {
            keel::Array<keel::f64> lx, ly;
            lx.reserve(n);
            ly.reserve(n);
            for (keel::usize k = 0; k < n; ++k) {
                if (keel::is_finite(ds.x[k]) && keel::is_finite(ds.y[k]) && keel::is_finite(ds.z[k])) {
                    keel::f64 px = 0.0, py = 0.0;
                    projPx(ds.x[k], ds.y[k], ds.z[k], px, py);
                    lx.push_back(px);
                    ly.push_back(py);
                } else {
                    if (lx.size() >= 2)
                        addLine(out, lx, ly, baseCol, lw, ds.lineStyle);
                    lx.clear();
                    ly.clear();
                }
            }
            if (lx.size() >= 2)
                addLine(out, lx, ly, baseCol, lw, ds.lineStyle);
        } else {
            for (keel::usize k = 0; k + 1 < n; ++k) {
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k])
                    || !keel::is_finite(ds.x[k + 1]) || !keel::is_finite(ds.y[k + 1]) || !keel::is_finite(ds.z[k + 1]))
                    continue;
                add3dSeg(ds.x[k], ds.y[k], ds.z[k], ds.x[k + 1], ds.y[k + 1], ds.z[k + 1], zColor(ds.z[k]), lw);
            }
        }
    }

    for (const auto &ds : ax.datasets) {
        if (!ds.visible || ds.kind != RenderChartKind::Text || ds.x.empty() || ds.y.empty()) continue;
        const keel::f64 zv = ds.z.empty() ? 0.0 : ds.z[0];
        if (!keel::is_finite(ds.x[0]) || !keel::is_finite(ds.y[0]) || !keel::is_finite(zv)) continue;
        keel::f64 px = 0.0, py = 0.0;
        projPx(ds.x[0], ds.y[0], zv, px, py);
        renderTextDatasetAtScreenPt(ax, ds, px, py, plot, ptToPx, out);
    }

    // 4. 3D Front Rulers, Tick Marks, Tick Labels, Axis Labels, and Box='on' Front Edges.
    if (ax.axisVisible) {
        const keel::f64 baseFS = ax.fontSize > 0.0 ? ax.fontSize : 10.0;
        const keel::f64 tickFS = baseFS * ptToPx;
        const keel::f64 tickLen = 6.0 * uiScale;
        const keel::f64 tickGap = 5.0 * uiScale;

        auto resolveLblFont = [&](const RenderFontStyle &fs, keel::f64 &szPx,
                                  keel::StringRef &fam, bool &bld, bool &itl) noexcept {
            const keel::f64 pt = (fs.hasCustom && fs.sizePt > 0.0)
                                     ? fs.sizePt
                                     : (baseFS * ax.labelFontSizeMultiplier);
            szPx = pt * ptToPx;
            fam = (fs.hasCustom && !fs.family.empty()) ? fs.family.as_ref() : ax.fontName.as_ref();
            bld = fs.hasCustom ? fs.bold : ax.fontBold;
            itl = fs.hasCustom ? fs.italic : ax.fontItalic;
        };

        // X, Y, Z ruler lines
        add3dSeg(xlo3, by[frontY], bz[backZ], xhi3, by[frontY], bz[backZ], axisCol, boxW);
        add3dSeg(bx[frontX], ylo3, bz[backZ], bx[frontX], yhi3, bz[backZ], axisCol, boxW);
        add3dSeg(bx[zCornerX], by[zCornerY], zlo3, bx[zCornerX], by[zCornerY], zhi3, axisCol, boxW);

        if (ax.boxOn) {
            add3dSeg(xlo3, by[frontY], bz[frontZ], xhi3, by[frontY], bz[frontZ], axisCol, boxW);
            add3dSeg(bx[frontX], ylo3, bz[frontZ], bx[frontX], yhi3, bz[frontZ], axisCol, boxW);
            add3dSeg(bx[frontX], by[frontY], zlo3, bx[frontX], by[frontY], zhi3, axisCol, boxW);
        }

        // Compute outward unit screen vectors for X and Y rulers (extending outward from floor).
        auto unitVec = [](keel::f64 ax0, keel::f64 ay0, keel::f64 ax1, keel::f64 ay1,
                          keel::f64 &ux, keel::f64 &uy) noexcept {
            const keel::f64 dx = ax1 - ax0, dy = ay1 - ay0;
            const keel::f64 len = keel::hypot(dx, dy);
            if (len > 1e-9) { ux = dx / len; uy = dy / len; }
            else { ux = 0.0; uy = 1.0; }
        };

        // X ruler ticks & label
        keel::f64 xBackPx = 0.0, xBackPy = 0.0, xFrontPx = 0.0, xFrontPy = 0.0;
        projPx(0.5 * (xlo3 + xhi3), by[backY], bz[backZ], xBackPx, xBackPy);
        projPx(0.5 * (xlo3 + xhi3), by[frontY], bz[backZ], xFrontPx, xFrontPy);
        keel::f64 xux = 0.0, xuy = 1.0;
        unitVec(xBackPx, xBackPy, xFrontPx, xFrontPy, xux, xuy);
        const RenderHAlign xHa = (xux > 0.25) ? RenderHAlign::Left
                               : (xux < -0.25) ? RenderHAlign::Right : RenderHAlign::Center;
        const TextVAlign xVa = (xuy > 0.15) ? TextVAlign::Top
                             : (xuy < -0.15) ? TextVAlign::Baseline : TextVAlign::Middle;
        const keel::f64 xDy = (xuy > 0.0) ? keel::max(xuy * (tickLen + tickGap), 5.0 * uiScale)
                            : (xuy < 0.0) ? keel::min(xuy * (tickLen + tickGap), -5.0 * uiScale) : 0.0;
        for (keel::usize k = 0; k < tx.size(); ++k) {
            const keel::f64 v = tx[k];
            if (v < xlo3 - xEps || v > xhi3 + xEps) continue;
            keel::f64 px = 0.0, py = 0.0;
            projPx(v, by[frontY], bz[backZ], px, py);
            addSeg(out, px, py, px + xux * tickLen, py + xuy * tickLen, axisCol, boxW);
            const keel::String lab = (k < ax.xTickLabels.size()) ? ax.xTickLabels[k].clone() : tickLabel(v);
            addAlignedText(out, lab, px + xux * (tickLen + tickGap), py + xDy,
                           tickFS, textCol, xHa, xVa, false, ax.fontBold, ax.fontName, ax.fontItalic);
        }
        if (!ax.xlabel.empty()) {
            keel::f64 lFS = 0.0; keel::StringRef lFam; bool lB = false, lI = false;
            resolveLblFont(ax.xlabelFont, lFS, lFam, lB, lI);
            const keel::f64 off = tickLen + tickGap + 36.0 * uiScale;
            addAlignedText(out, ax.xlabel, xFrontPx + xux * off, xFrontPy + xuy * off + 8.0 * uiScale,
                           lFS, textCol, RenderHAlign::Center, TextVAlign::Top,
                           false, lB, lFam, lI);
        }

        // Y ruler ticks & label
        keel::f64 yBackPx = 0.0, yBackPy = 0.0, yFrontPx = 0.0, yFrontPy = 0.0;
        projPx(bx[backX], 0.5 * (ylo3 + yhi3), bz[backZ], yBackPx, yBackPy);
        projPx(bx[frontX], 0.5 * (ylo3 + yhi3), bz[backZ], yFrontPx, yFrontPy);
        keel::f64 yux = 0.0, yuy = 1.0;
        unitVec(yBackPx, yBackPy, yFrontPx, yFrontPy, yux, yuy);
        const RenderHAlign yHa = (yux > 0.25) ? RenderHAlign::Left
                               : (yux < -0.25) ? RenderHAlign::Right : RenderHAlign::Center;
        const TextVAlign yVa = (yuy > 0.15) ? TextVAlign::Top
                             : (yuy < -0.15) ? TextVAlign::Baseline : TextVAlign::Middle;
        const keel::f64 yDy = (yuy > 0.0) ? keel::max(yuy * (tickLen + tickGap), 5.0 * uiScale)
                            : (yuy < 0.0) ? keel::min(yuy * (tickLen + tickGap), -5.0 * uiScale) : 0.0;
        for (keel::usize k = 0; k < ty.size(); ++k) {
            const keel::f64 v = ty[k];
            if (v < ylo3 - yEps || v > yhi3 + yEps) continue;
            keel::f64 px = 0.0, py = 0.0;
            projPx(bx[frontX], v, bz[backZ], px, py);
            addSeg(out, px, py, px + yux * tickLen, py + yuy * tickLen, axisCol, boxW);
            const keel::String lab = (k < ax.yTickLabels.size()) ? ax.yTickLabels[k].clone() : tickLabel(v);
            addAlignedText(out, lab, px + yux * (tickLen + tickGap), py + yDy,
                           tickFS, textCol, yHa, yVa, false, ax.fontBold, ax.fontName, ax.fontItalic);
        }
        if (!ax.ylabel.empty()) {
            keel::f64 lFS = 0.0; keel::StringRef lFam; bool lB = false, lI = false;
            resolveLblFont(ax.ylabelFont, lFS, lFam, lB, lI);
            const keel::f64 off = tickLen + tickGap + 36.0 * uiScale;
            addAlignedText(out, ax.ylabel, yFrontPx + yux * off, yFrontPy + yuy * off + 8.0 * uiScale,
                           lFS, textCol, RenderHAlign::Center, TextVAlign::Top,
                           false, lB, lFam, lI);
        }

        // Z ruler ticks & vertical Z-label (leftmost vertical corner).
        // Baseline-anchor Z ticks slightly above each tick line so the bottom Z-tick
        // stays clearly separated from the adjacent X/Y floor corner label below.
        keel::f64 maxZTickW = 0.0;
        keel::f64 zMidX = 0.0, zMidY = 0.0;
        projPx(bx[zCornerX], by[zCornerY], 0.5 * (zlo3 + zhi3), zMidX, zMidY);
        for (keel::usize k = 0; k < tz.size(); ++k) {
            const keel::f64 v = tz[k];
            if (v < zlo3 - zEps || v > zhi3 + zEps) continue;
            keel::f64 px = 0.0, py = 0.0;
            projPx(bx[zCornerX], by[zCornerY], v, px, py);
            addSeg(out, px, py, px - tickLen, py, axisCol, boxW);
            const keel::String lab = (k < ax.zTickLabels.size()) ? ax.zTickLabels[k].clone() : tickLabel(v);
            const keel::f64 tw = addAlignedText(out, lab, px - tickLen - tickGap, py - 1.5 * uiScale,
                                                tickFS, textCol, RenderHAlign::Right, TextVAlign::Baseline,
                                                false, ax.fontBold, ax.fontName, ax.fontItalic);
            if (tw > maxZTickW) maxZTickW = tw;
        }
        if (!ax.zlabel.empty()) {
            keel::f64 lFS = 0.0; keel::StringRef lFam; bool lB = false, lI = false;
            resolveLblFont(ax.zlabelFont, lFS, lFam, lB, lI);
            addAlignedText(out, ax.zlabel, zMidX - tickLen - tickGap - maxZTickW - 10.0 * uiScale, zMidY,
                           lFS, textCol, RenderHAlign::Center, TextVAlign::Baseline,
                           true, lB, lFam, lI);
        }
    }
}

} // namespace numkit::figrender::detail
