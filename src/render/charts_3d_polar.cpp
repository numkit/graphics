// src/graphics/render/render_3d_polar.cpp
//
// Polar axes renderer and orthographic 3-D renderer (surf / mesh / waterfall / plot3).

#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/function.h>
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
        bool full2D = false;

        keel::f64 xAt(keel::usize rr, keel::usize cc) const noexcept
        {
            return full2D ? gx[rr * c + cc] : gx[cc];
        }
        keel::f64 yAt(keel::usize rr, keel::usize cc) const noexcept
        {
            return full2D ? gy[rr * c + cc] : gy[rr];
        }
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
            const bool x2D = (ds.xRows == g.r && ds.xCols == g.c && ds.x.size() >= g.r * g.c);
            const bool y2D = (ds.yRows == g.r && ds.yCols == g.c && ds.y.size() >= g.r * g.c);
            if (x2D || y2D) {
                g.full2D = true;
                g.gx.resize(g.r * g.c);
                g.gy.resize(g.r * g.c);
                for (keel::usize rr = 0; rr < g.r; ++rr) {
                    for (keel::usize cc = 0; cc < g.c; ++cc) {
                        const keel::usize o = rr * g.c + cc;
                        g.gx[o] = x2D ? ds.x[o]
                            : (ds.x.empty() ? keel::as<keel::f64>(cc + 1) : ds.x[keel::min(cc, ds.x.size() - 1)]);
                        g.gy[o] = y2D ? ds.y[o]
                            : (ds.y.empty() ? keel::as<keel::f64>(rr + 1) : ds.y[keel::min(rr, ds.y.size() - 1)]);
                    }
                }
            } else {
                g.gx.reserve(g.c);
                g.gy.reserve(g.r);
                for (keel::usize cc = 0; cc < g.c; ++cc)
                    g.gx.push_back(ds.x.empty() ? keel::as<keel::f64>(cc + 1)
                        : ((ds.xRows > 1 && ds.xCols == g.c) ? ds.x[cc] : ds.x[keel::min(cc, ds.x.size() - 1)]));
                for (keel::usize rr = 0; rr < g.r; ++rr)
                    g.gy.push_back(ds.y.empty() ? keel::as<keel::f64>(rr + 1)
                        : ((ds.yRows == g.r && ds.yCols > 1) ? ds.y[rr * ds.yCols] : ds.y[keel::min(rr, ds.y.size() - 1)]));
            }
            for (keel::usize rr = 0; rr < g.r; ++rr)
                for (keel::usize cc = 0; cc < g.c; ++cc) {
                    acc(xlo3, xhi3, g.xAt(rr, cc));
                    acc(ylo3, yhi3, g.yAt(rr, cc));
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

    // Standard right-handed orthographic camera view(az, el) OR explicit CameraPosition/Target/Up/ViewAngle:
    const keel::f64 az = ax.viewAz * (keel::kPi / 180.0);
    const keel::f64 el = ax.viewEl * (keel::kPi / 180.0);
    const keel::f64 sAz = keel::sin(az), cAz = keel::cos(az);
    const keel::f64 sEl = keel::sin(el), cEl = keel::cos(el);
    keel::f64 ex =  sAz * cEl;
    keel::f64 ey = -cAz * cEl;
    keel::f64 ez =  sEl;

    const keel::f64 darX = (ax.hasDataAspectRatio && ax.dataAspectX > 0.0) ? ax.dataAspectX : 1.0;
    const keel::f64 darY = (ax.hasDataAspectRatio && ax.dataAspectY > 0.0) ? ax.dataAspectY : 1.0;
    const keel::f64 darZ = (ax.hasDataAspectRatio && ax.dataAspectZ > 0.0) ? ax.dataAspectZ : 1.0;
    keel::f64 camRight[3] = {cAz, sAz, 0.0};
    keel::f64 camUpV[3] = {-sAz * sEl, cAz * sEl, cEl};
    keel::f64 camViewDir[3] = {ex, ey, ez};
    keel::f64 camHalfSpan = 0.5;
    keel::f64 camDist = keel::max(1.5, 0.5 / keel::tan(0.5 * keel::clamp(ax.camViewAngle, 1.0, 150.0) * (keel::kPi / 180.0)));
    if (ax.hasExplicitCamera) {
        const keel::f64 dx = (ax.camPos[0] - ax.camTarget[0]) / darX;
        const keel::f64 dy = (ax.camPos[1] - ax.camTarget[1]) / darY;
        const keel::f64 dz = (ax.camPos[2] - ax.camTarget[2]) / darZ;
        const keel::f64 dist = keel::max(1e-9, keel::sqrt(dx * dx + dy * dy + dz * dz));
        camDist = dist;
        camViewDir[0] = dx / dist; camViewDir[1] = dy / dist; camViewDir[2] = dz / dist;
        ex = camViewDir[0]; ey = camViewDir[1]; ez = camViewDir[2];
        keel::f64 ux = ax.camUp[0] / darX, uy = ax.camUp[1] / darY, uz = ax.camUp[2] / darZ;
        keel::f64 rx = uy * camViewDir[2] - uz * camViewDir[1];
        keel::f64 ry = uz * camViewDir[0] - ux * camViewDir[2];
        keel::f64 rz = ux * camViewDir[1] - uy * camViewDir[0];
        keel::f64 rlen = keel::sqrt(rx * rx + ry * ry + rz * rz);
        if (rlen < 1e-9) {
            ux = 0.0; uy = 0.0; uz = 1.0;
            rx = uy * camViewDir[2] - uz * camViewDir[1];
            ry = uz * camViewDir[0] - ux * camViewDir[2];
            rz = ux * camViewDir[1] - uy * camViewDir[0];
            rlen = keel::max(1e-9, keel::sqrt(rx * rx + ry * ry + rz * rz));
        }
        camRight[0] = rx / rlen; camRight[1] = ry / rlen; camRight[2] = rz / rlen;
        camUpV[0] = camViewDir[1] * camRight[2] - camViewDir[2] * camRight[1];
        camUpV[1] = camViewDir[2] * camRight[0] - camViewDir[0] * camRight[2];
        camUpV[2] = camViewDir[0] * camRight[1] - camViewDir[1] * camRight[0];
        const keel::f64 vaRad = keel::clamp(ax.camViewAngle, 0.1, 175.0) * (keel::kPi / 180.0);
        camHalfSpan = keel::max(1e-9, dist * keel::tan(0.5 * vaRad));
    }

    auto norm3 = [](keel::f64 v, keel::f64 lo, keel::f64 hi) noexcept {
        return hi > lo ? (v - lo) / (hi - lo) - 0.5 : 0.0;
    };
    auto proj = [&](keel::f64 x, keel::f64 y, keel::f64 z,
                    keel::f64 &sx, keel::f64 &sy, keel::f64 &depth) noexcept {
        if (ax.hasExplicitCamera) {
            const keel::f64 px = (x - ax.camTarget[0]) / darX;
            const keel::f64 py = (y - ax.camTarget[1]) / darY;
            const keel::f64 pz = (z - ax.camTarget[2]) / darZ;
            sx    = px * camRight[0] + py * camRight[1] + pz * camRight[2];
            sy    = px * camUpV[0]   + py * camUpV[1]   + pz * camUpV[2];
            depth = px * camViewDir[0] + py * camViewDir[1] + pz * camViewDir[2];
        } else {
            const keel::f64 xn = norm3(x, xlo3, xhi3);
            const keel::f64 yn = norm3(y, ylo3, yhi3);
            const keel::f64 zn = norm3(z, zlo3, zhi3);
            sx    =  xn * cAz + yn * sAz;
            sy    = (-xn * sAz + yn * cAz) * sEl + zn * cEl;
            depth =  xn * ex + yn * ey + zn * ez; // larger => closer to camera
        }
        if (ax.perspective && camDist > 1e-6) {
            const keel::f64 persp = camDist / keel::max(camDist * 0.05, camDist - depth);
            sx *= persp;
            sy *= persp;
        }
    };

    keel::f64 minSx = +keel::kInf, maxSx = -keel::kInf;
    keel::f64 minSy = +keel::kInf, maxSy = -keel::kInf;
    if (ax.hasExplicitCamera) {
        minSx = -camHalfSpan; maxSx = camHalfSpan;
        minSy = -camHalfSpan; maxSy = camHalfSpan;
    } else {
        for (keel::i32 corner = 0; corner < 8; ++corner) {
            keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
            proj((corner & 1) ? xhi3 : xlo3, (corner & 2) ? yhi3 : ylo3,
                 (corner & 4) ? zhi3 : zlo3, sx, sy, d);
            minSx = keel::min(minSx, sx); maxSx = keel::max(maxSx, sx);
            minSy = keel::min(minSy, sy); maxSy = keel::max(maxSy, sy);
        }
    }
    const keel::f64 spanX = keel::max(1e-9, maxSx - minSx);
    const keel::f64 spanY = keel::max(1e-9, maxSy - minSy);
    const bool stretchToFill = !ax.hasExplicitCamera && !ax.hasDataAspectRatio && !ax.hasPlotBoxAspectRatio;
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

    // 2. Unified Painter Depth-Sorted 3D Primitives (Surfaces, Patches, Lines, Markers) + Blinn-Phong Lighting
    const RenderRgb defaultSurfEdge(38u, 38u, 38u);
    auto rgbFrom01 = [](keel::f64 r, keel::f64 g, keel::f64 b) noexcept -> RenderRgb {
        return RenderRgb(
            keel::as<keel::u8>(keel::clamp(keel::round_i64(r * 255.0), keel::i64(0), keel::i64(255))),
            keel::as<keel::u8>(keel::clamp(keel::round_i64(g * 255.0), keel::i64(0), keel::i64(255))),
            keel::as<keel::u8>(keel::clamp(keel::round_i64(b * 255.0), keel::i64(0), keel::i64(255)))
        );
    };
    auto shadeLitFace = [&](RenderRgb base, const RenderDataset &ds,
                            keel::f64 nx, keel::f64 ny, keel::f64 nz,
                            keel::f64 cx, keel::f64 cy, keel::f64 cz) noexcept -> RenderRgb {
        if (ds.faceLightingNone || ax.lights.empty())
            return base;
        const keel::f64 nl = keel::sqrt(nx * nx + ny * ny + nz * nz);
        if (nl <= 1e-12)
            return base;
        keel::f64 fnx = nx / nl, fny = ny / nl, fnz = nz / nl;
        if (fnx * camViewDir[0] + fny * camViewDir[1] + fnz * camViewDir[2] < 0.0) {
            fnx = -fnx; fny = -fny; fnz = -fnz;
        }
        const keel::f64 br = keel::as<keel::f64>(base.r) / 255.0;
        const keel::f64 bg = keel::as<keel::f64>(base.g) / 255.0;
        const keel::f64 bb = keel::as<keel::f64>(base.b) / 255.0;
        keel::f64 accR = br * ds.ambientStrength;
        keel::f64 accG = bg * ds.ambientStrength;
        keel::f64 accB = bb * ds.ambientStrength;
        for (const auto &lt : ax.lights) {
            const keel::f64 lxRaw = lt.infinite ? lt.dir[0] : (lt.dir[0] - cx);
            const keel::f64 lyRaw = lt.infinite ? lt.dir[1] : (lt.dir[1] - cy);
            const keel::f64 lzRaw = lt.infinite ? lt.dir[2] : (lt.dir[2] - cz);
            const keel::f64 ll = keel::sqrt(lxRaw * lxRaw + lyRaw * lyRaw + lzRaw * lzRaw);
            if (ll <= 1e-12) continue;
            const keel::f64 lx = lxRaw / ll, ly = lyRaw / ll, lz = lzRaw / ll;
            const keel::f64 ndotl = keel::max(0.0, fnx * lx + fny * ly + fnz * lz);
            if (ndotl > 0.0) {
                accR += br * lt.color[0] * ds.diffuseStrength * ndotl;
                accG += bg * lt.color[1] * ds.diffuseStrength * ndotl;
                accB += bb * lt.color[2] * ds.diffuseStrength * ndotl;
                if (ds.specularStrength > 0.0) {
                    const keel::f64 hxRaw = lx + camViewDir[0];
                    const keel::f64 hyRaw = ly + camViewDir[1];
                    const keel::f64 hzRaw = lz + camViewDir[2];
                    const keel::f64 hl = keel::sqrt(hxRaw * hxRaw + hyRaw * hyRaw + hzRaw * hzRaw);
                    if (hl > 1e-12) {
                        const keel::f64 ndoth = keel::max(0.0, (fnx * hxRaw + fny * hyRaw + fnz * hzRaw) / hl);
                        const keel::f64 sp = ds.specularStrength * keel::pow(ndoth, keel::max(1.0, ds.specularExponent)) * 0.55;
                        accR += lt.color[0] * sp;
                        accG += lt.color[1] * sp;
                        accB += lt.color[2] * sp;
                    }
                }
            }
        }
        return rgbFrom01(accR, accG, accB);
    };

    struct PainterItem {
        enum class Kind : keel::u8 { Quad = 0, Poly, Seg, Mark };
        Kind kind = Kind::Quad;
        keel::f64 depth = 0.0;
        keel::f64 px[4] = {};
        keel::f64 py[4] = {};
        keel::f64 qz[4] = {};
        keel::Array<keel::f64> polyX;
        keel::Array<keel::f64> polyY;
        RenderRgb faceCol{};
        RenderRgb edgeCol{};
        keel::f64 strokeW = 1.0;
        keel::f64 markSize = 6.0;
        RenderLineStyle lineStyle = RenderLineStyle::Solid;
        keel::StringRef marker{};
        bool drawFace = false;
        bool drawEdge = false;
        bool edgeFlat = false;
        bool closePolyEdge = true;
    };
    keel::Array<PainterItem> items;

    for (const auto &g : grids) {
        if (g.ds->kind == RenderChartKind::Waterfall) {
            for (keel::usize rr = 0; rr < g.r; ++rr) {
                for (keel::usize cc = 0; cc + 1 < g.c; ++cc) {
                    const keel::f64 z0 = g.ds->z[rr * g.c + cc];
                    const keel::f64 z1 = g.ds->z[rr * g.c + cc + 1];
                    if (!keel::is_finite(z0) || !keel::is_finite(z1)) continue;
                    keel::f64 sx0 = 0.0, sy0 = 0.0, d0 = 0.0, sx1 = 0.0, sy1 = 0.0, d1 = 0.0;
                    proj(g.xAt(rr, cc), g.yAt(rr, cc), z0, sx0, sy0, d0);
                    proj(g.xAt(rr, cc + 1), g.yAt(rr, cc + 1), z1, sx1, sy1, d1);
                    PainterItem it;
                    it.kind = PainterItem::Kind::Seg;
                    it.depth = 0.5 * (d0 + d1) + 1e-4;
                    it.px[0] = PX(sx0); it.py[0] = PY(sy0);
                    it.px[1] = PX(sx1); it.py[1] = PY(sy1);
                    it.edgeCol = zColor(z0);
                    it.strokeW = 1.2 * uiScale;
                    items.push_back(keel::move(it));
                }
            }
            continue;
        }
        if (g.r < 2 || g.c < 2)
            continue;
        const keel::f64 lwPts = g.ds->lineWidth > 0.0 ? g.ds->lineWidth : 0.5;
        const keel::f64 edgeW = keel::max(0.75, lwPts * ptToPx);
        const RenderRgb fixedEdgeCol = g.ds->hasEdgeColor ? g.ds->edgeColor : defaultSurfEdge;
        const bool hasRgbC = (g.ds->cdataCols == 3 && g.ds->cdata.size() >= g.r * g.c * 3);
        const bool hasScalarC = (g.ds->cdataCols == 1 && g.ds->cdata.size() >= g.r * g.c);
        for (keel::usize rr = 0; rr + 1 < g.r; ++rr) {
            for (keel::usize cc = 0; cc + 1 < g.c; ++cc) {
                const keel::usize i00 = rr * g.c + cc;
                const keel::usize i01 = rr * g.c + cc + 1;
                const keel::usize i11 = (rr + 1) * g.c + cc + 1;
                const keel::usize i10 = (rr + 1) * g.c + cc;
                const keel::f64 z00 = g.ds->z[i00], z01 = g.ds->z[i01], z11 = g.ds->z[i11], z10 = g.ds->z[i10];
                if (!keel::is_finite(z00) || !keel::is_finite(z10)
                    || !keel::is_finite(z01) || !keel::is_finite(z11))
                    continue;
                const keel::f64 qx[4] = {g.xAt(rr, cc), g.xAt(rr, cc + 1), g.xAt(rr + 1, cc + 1), g.xAt(rr + 1, cc)};
                const keel::f64 qy[4] = {g.yAt(rr, cc), g.yAt(rr, cc + 1), g.yAt(rr + 1, cc + 1), g.yAt(rr + 1, cc)};
                const keel::f64 qz[4] = {z00, z01, z11, z10};
                PainterItem it;
                it.kind = PainterItem::Kind::Quad;
                it.depth = 0.0;
                for (keel::i32 k = 0; k < 4; ++k) {
                    keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
                    proj(qx[k], qy[k], qz[k], sx, sy, d);
                    it.px[k] = PX(sx);
                    it.py[k] = PY(sy);
                    it.qz[k] = qz[k];
                    it.depth += d;
                }
                it.depth *= 0.25;
                RenderRgb baseCol = g.ds->hasFaceColor ? g.ds->faceColor : zColor(z00);
                if (!g.ds->hasFaceColor) {
                    if (hasRgbC) {
                        if (g.ds->faceInterp) {
                            const keel::f64 rAvg = 0.25 * (g.ds->cdata[i00 * 3] + g.ds->cdata[i01 * 3] + g.ds->cdata[i11 * 3] + g.ds->cdata[i10 * 3]);
                            const keel::f64 gAvg = 0.25 * (g.ds->cdata[i00 * 3 + 1] + g.ds->cdata[i01 * 3 + 1] + g.ds->cdata[i11 * 3 + 1] + g.ds->cdata[i10 * 3 + 1]);
                            const keel::f64 bAvg = 0.25 * (g.ds->cdata[i00 * 3 + 2] + g.ds->cdata[i01 * 3 + 2] + g.ds->cdata[i11 * 3 + 2] + g.ds->cdata[i10 * 3 + 2]);
                            baseCol = rgbFrom01(rAvg, gAvg, bAvg);
                        } else {
                            baseCol = rgbFrom01(g.ds->cdata[i00 * 3], g.ds->cdata[i00 * 3 + 1], g.ds->cdata[i00 * 3 + 2]);
                        }
                    } else if (hasScalarC) {
                        const keel::f64 cv = g.ds->faceInterp
                            ? 0.25 * (g.ds->cdata[i00] + g.ds->cdata[i01] + g.ds->cdata[i11] + g.ds->cdata[i10])
                            : g.ds->cdata[i00];
                        baseCol = zColor(cv);
                    }
                }
                // Quad normal via diagonals (qx[2]-qx[0]) x (qx[3]-qx[1]) handles degenerate cone apexes!
                const keel::f64 ux = qx[2] - qx[0], uy = qy[2] - qy[0], uz = qz[2] - qz[0];
                const keel::f64 vx = qx[3] - qx[1], vy = qy[3] - qy[1], vz = qz[3] - qz[1];
                const keel::f64 nx = uy * vz - uz * vy;
                const keel::f64 ny = uz * vx - ux * vz;
                const keel::f64 nz = ux * vy - uy * vx;
                const keel::f64 cx = 0.25 * (qx[0] + qx[1] + qx[2] + qx[3]);
                const keel::f64 cy = 0.25 * (qy[0] + qy[1] + qy[2] + qy[3]);
                const keel::f64 cz = 0.25 * (qz[0] + qz[1] + qz[2] + qz[3]);
                it.faceCol = shadeLitFace(baseCol, *g.ds, nx, ny, nz, cx, cy, cz);
                it.edgeCol = fixedEdgeCol;
                it.strokeW = edgeW;
                it.drawFace = !g.ds->faceNone;
                it.drawEdge = !g.ds->edgeNone;
                it.edgeFlat = g.ds->edgeFlat;
                items.push_back(keel::move(it));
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
                        keel::f64 px[4], py[4], dp[4];
                        keel::i32 cnt = 0;
                        auto edgePt = [&](keel::f64 ax0, keel::f64 ay0, keel::f64 az0, keel::f64 ax1, keel::f64 ay1, keel::f64 az1) {
                            const keel::f64 dz = az1 - az0;
                            const keel::f64 t = keel::abs(dz) > 1e-15 ? keel::clamp((lv - az0) / dz, 0.0, 1.0) : 0.5;
                            keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
                            proj(ax0 + t * (ax1 - ax0), ay0 + t * (ay1 - ay0), zPlane, sx, sy, d);
                            px[cnt] = PX(sx); py[cnt] = PY(sy); dp[cnt] = d;
                            ++cnt;
                        };
                        if ((z0 < lv) != (z1 < lv)) edgePt(x0, y0, z0, x1, y0, z1);
                        if ((z1 < lv) != (z2 < lv)) edgePt(x1, y0, z1, x1, y1, z2);
                        if ((z2 < lv) != (z3 < lv)) edgePt(x1, y1, z2, x0, y1, z3);
                        if ((z3 < lv) != (z0 < lv)) edgePt(x0, y1, z3, x0, y0, z0);
                        if (cnt >= 2) {
                            PainterItem it;
                            it.kind = PainterItem::Kind::Seg;
                            it.depth = 0.5 * (dp[0] + dp[1]) + 1e-4;
                            it.px[0] = px[0]; it.py[0] = py[0]; it.px[1] = px[1]; it.py[1] = py[1];
                            it.edgeCol = lc; it.strokeW = lw; it.lineStyle = ds.lineStyle;
                            items.push_back(keel::move(it));
                        }
                        if (cnt == 4) {
                            PainterItem it;
                            it.kind = PainterItem::Kind::Seg;
                            it.depth = 0.5 * (dp[2] + dp[3]) + 1e-4;
                            it.px[0] = px[2]; it.py[0] = py[2]; it.px[1] = px[3]; it.py[1] = py[3];
                            it.edgeCol = lc; it.strokeW = lw; it.lineStyle = ds.lineStyle;
                            items.push_back(keel::move(it));
                        }
                    }
                }
            }
        } else if ((ds.kind == RenderChartKind::Waterfall || ds.kind == RenderChartKind::Polygon) && !ds.z.empty()) {
            const keel::usize nf = ds.xRows > 0 ? ds.xRows : 1;
            const keel::usize vpf = ds.xCols > 0 ? ds.xCols : ds.x.size();
            if (vpf < 3) continue;
            const keel::f64 ew = keel::max(0.85, (ds.lineWidth > 0.0 ? ds.lineWidth : 0.8) * ptToPx);
            const RenderRgb fixedFill = ds.hasFaceColor ? ds.faceColor : plotBoxBgFor(darkSurface);
            const bool isWaterfall = (ds.kind == RenderChartKind::Waterfall);
            const bool whiteFace = !ds.hasFaceColor || (ds.faceColor.r >= 250u && ds.faceColor.g >= 250u && ds.faceColor.b >= 250u);
            const bool hasRgbFv = (ds.cdataCols == 3 && ds.cdata.size() >= nf * vpf * 3);
            const bool hasScalarFv = (ds.cdataCols == 1 && ds.cdata.size() >= nf * vpf);

            for (keel::usize f = 0; f < nf; ++f) {
                PainterItem it;
                it.kind = PainterItem::Kind::Poly;
                keel::f64 dsum = 0.0, zsum = 0.0;
                keel::f64 wx[4] = {}, wy[4] = {}, wz[4] = {};
                keel::f64 rSum = 0.0, gSum = 0.0, bSum = 0.0, cSum = 0.0;
                keel::usize valid = 0;
                const keel::usize base = f * vpf;
                for (keel::usize k = 0; k < vpf && (base + k) < ds.x.size() && (base + k) < ds.y.size() && (base + k) < ds.z.size(); ++k) {
                    const keel::f64 xv = ds.x[base + k], yv = ds.y[base + k], zv = ds.z[base + k];
                    if (!keel::is_finite(xv) || !keel::is_finite(yv) || !keel::is_finite(zv)) continue;
                    keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
                    proj(xv, yv, zv, sx, sy, d);
                    it.polyX.push_back(PX(sx)); it.polyY.push_back(PY(sy));
                    if (valid < 4) { wx[valid] = xv; wy[valid] = yv; wz[valid] = zv; }
                    if (hasRgbFv) {
                        rSum += ds.cdata[(base + k) * 3 + 0];
                        gSum += ds.cdata[(base + k) * 3 + 1];
                        bSum += ds.cdata[(base + k) * 3 + 2];
                    } else if (hasScalarFv) {
                        cSum += ds.cdata[base + k];
                    }
                    dsum += d; zsum += zv; ++valid;
                }
                if (valid >= 3) {
                    const keel::f64 invV = 1.0 / keel::as<keel::f64>(valid);
                    it.depth = dsum * invV;
                    const keel::f64 zAvg = zsum * invV;
                    RenderRgb fillCol = (isWaterfall && whiteFace) ? plotBoxBgFor(darkSurface) : fixedFill;
                    if (!ds.hasFaceColor && (ds.faceFlat || ds.faceInterp)) {
                        if (hasRgbFv) {
                            fillCol = ds.faceInterp
                                ? rgbFrom01(rSum * invV, gSum * invV, bSum * invV)
                                : rgbFrom01(ds.cdata[base * 3], ds.cdata[base * 3 + 1], ds.cdata[base * 3 + 2]);
                        } else if (hasScalarFv) {
                            fillCol = zColor(ds.faceInterp ? (cSum * invV) : ds.cdata[base]);
                        } else {
                            fillCol = zColor(zAvg);
                        }
                    }
                    if (!isWaterfall) {
                        keel::f64 ux = wx[1] - wx[0], uy = wy[1] - wy[0], uz = wz[1] - wz[0];
                        keel::f64 vx = wx[2] - wx[0], vy = wy[2] - wy[0], vz = wz[2] - wz[0];
                        if (valid >= 4) {
                            ux = wx[2] - wx[0]; uy = wy[2] - wy[0]; uz = wz[2] - wz[0];
                            vx = wx[3] - wx[1]; vy = wy[3] - wy[1]; vz = wz[3] - wz[1];
                        }
                        fillCol = shadeLitFace(fillCol, ds,
                                               uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx,
                                               wx[0], wy[0], wz[0]);
                    }
                    it.faceCol = fillCol;
                    it.edgeCol = ds.hasEdgeColor ? ds.edgeColor : zColor(zAvg);
                    it.strokeW = ew;
                    it.drawFace = !ds.faceNone;
                    it.drawEdge = !ds.edgeNone;
                    it.closePolyEdge = !isWaterfall;
                    items.push_back(keel::move(it));
                }
            }
        }
    }

    // 3. 3D Line / Plot3, Scatter3, Stem3, Quiver3 curves (depth-sorted alongside 3D surfaces!).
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
                keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
                proj(ds.x[k], ds.y[k], ds.z[k], sx, sy, d);
                const keel::f64 sz = (k < ds.sizes.size() && ds.sizes[k] > 0.0) ? keel::max(2.5, keel::sqrt(ds.sizes[k]) * ptToPx) : ms;
                RenderRgb ptCol = baseCol;
                if (ds.cdataCols == 3 && (k * 3 + 2) < ds.cdata.size()) {
                    ptCol = rgbFrom01(ds.cdata[k * 3], ds.cdata[k * 3 + 1], ds.cdata[k * 3 + 2]);
                } else if (ds.cdataCols == 1 && k < ds.cdata.size() && keel::is_finite(ds.cdata[k])) {
                    ptCol = sampleColormap((ds.cdata[k] - scLo) / scSpan, ax.colormapName.as_ref(), ax.customColormap.as_ref());
                }
                PainterItem it;
                it.kind = PainterItem::Kind::Mark;
                it.depth = d + 0.02;
                it.px[0] = PX(sx); it.py[0] = PY(sy);
                it.markSize = sz;
                it.edgeCol = ds.hasMarkerEdgeColor ? ds.markerEdgeColor : ptCol;
                it.faceCol = ds.hasMarkerFaceColor ? ds.markerFaceColor : ptCol;
                it.drawFace = ds.hasMarkerFaceColor || ds.markerFaceAuto || ds.markerFaceFlat;
                it.drawEdge = !ds.markerEdgeNone;
                it.strokeW = lw;
                it.marker = mk;
                items.push_back(keel::move(it));
            }
        } else if (ds.kind == RenderChartKind::Stem) {
            const keel::StringRef mk = ds.marker.empty() ? keel::StringRef("o") : ds.marker.as_ref();
            const bool filled = ds.hasMarkerFaceColor || ds.markerFaceAuto || ds.markerFaceFlat;
            for (keel::usize k = 0; k < n; ++k) {
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k])) continue;
                keel::f64 sx0 = 0.0, sy0 = 0.0, d0 = 0.0, sx1 = 0.0, sy1 = 0.0, d1 = 0.0;
                proj(ds.x[k], ds.y[k], ds.baseValue, sx0, sy0, d0);
                proj(ds.x[k], ds.y[k], ds.z[k], sx1, sy1, d1);
                PainterItem seg;
                seg.kind = PainterItem::Kind::Seg;
                seg.depth = 0.5 * (d0 + d1) + 1e-4;
                seg.px[0] = PX(sx0); seg.py[0] = PY(sy0); seg.px[1] = PX(sx1); seg.py[1] = PY(sy1);
                seg.edgeCol = baseCol; seg.strokeW = lw; seg.lineStyle = ds.lineStyle;
                items.push_back(keel::move(seg));

                PainterItem mkIt;
                mkIt.kind = PainterItem::Kind::Mark;
                mkIt.depth = d1 + 0.02;
                mkIt.px[0] = PX(sx1); mkIt.py[0] = PY(sy1);
                mkIt.markSize = ms; mkIt.edgeCol = baseCol; mkIt.faceCol = baseCol;
                mkIt.drawFace = filled; mkIt.drawEdge = true; mkIt.strokeW = lw; mkIt.marker = mk;
                items.push_back(keel::move(mkIt));
            }
        } else if (ds.kind == RenderChartKind::Quiver) {
            const keel::f64 qScale = computeQuiverScale(ds);
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 u = (k < ds.u.size() ? ds.u[k] : 0.0) * qScale;
                const keel::f64 v = (k < ds.v.size() ? ds.v[k] : 0.0) * qScale;
                const keel::f64 w = (k < ds.w.size() ? ds.w[k] : 0.0) * qScale;
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k]) ||
                    !keel::is_finite(u) || !keel::is_finite(v) || !keel::is_finite(w)) continue;
                keel::f64 sx0 = 0.0, sy0 = 0.0, d0 = 0.0, sx1 = 0.0, sy1 = 0.0, d1 = 0.0;
                proj(ds.x[k], ds.y[k], ds.z[k], sx0, sy0, d0);
                proj(ds.x[k] + u, ds.y[k] + v, ds.z[k] + w, sx1, sy1, d1);
                const keel::f64 p0x = PX(sx0), p0y = PY(sy0), p1x = PX(sx1), p1y = PY(sy1);
                const keel::f64 dAvg = 0.5 * (d0 + d1) + 1e-4;
                auto pushQSeg = [&](keel::f64 ax0, keel::f64 ay0, keel::f64 ax1, keel::f64 ay1, keel::f64 dp) {
                    PainterItem s;
                    s.kind = PainterItem::Kind::Seg; s.depth = dp;
                    s.px[0] = ax0; s.py[0] = ay0; s.px[1] = ax1; s.py[1] = ay1;
                    s.edgeCol = baseCol; s.strokeW = lw;
                    items.push_back(keel::move(s));
                };
                pushQSeg(p0x, p0y, p1x, p1y, dAvg);
                const keel::f64 dx = p1x - p0x, dy = p1y - p0y;
                const keel::f64 len = keel::hypot(dx, dy);
                if (len > 1.0) {
                    const keel::f64 hl = keel::min(len * 0.40, keel::max(3.5 * uiScale, len * 0.28));
                    const keel::f64 ux = dx / len, uy = dy / len;
                    const keel::f64 c1 = keel::cos(0.38), s1 = keel::sin(0.38);
                    pushQSeg(p1x - hl * (ux * c1 - uy * s1), p1y - hl * (uy * c1 + ux * s1), p1x, p1y, d1 + 1e-4);
                    pushQSeg(p1x - hl * (ux * c1 + uy * s1), p1y - hl * (uy * c1 - ux * s1), p1x, p1y, d1 + 1e-4);
                }
            }
        } else if (ds.kind == RenderChartKind::Plot3) {
            if (ds.lineStyle != RenderLineStyle::None) {
                for (keel::usize k = 0; k + 1 < n; ++k) {
                    if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k])
                        || !keel::is_finite(ds.x[k + 1]) || !keel::is_finite(ds.y[k + 1]) || !keel::is_finite(ds.z[k + 1]))
                        continue;
                    keel::f64 sx0 = 0.0, sy0 = 0.0, d0 = 0.0, sx1 = 0.0, sy1 = 0.0, d1 = 0.0;
                    proj(ds.x[k], ds.y[k], ds.z[k], sx0, sy0, d0);
                    proj(ds.x[k + 1], ds.y[k + 1], ds.z[k + 1], sx1, sy1, d1);
                    PainterItem seg;
                    seg.kind = PainterItem::Kind::Seg;
                    seg.depth = 0.5 * (d0 + d1) + 0.01;
                    seg.px[0] = PX(sx0); seg.py[0] = PY(sy0);
                    seg.px[1] = PX(sx1); seg.py[1] = PY(sy1);
                    seg.edgeCol = baseCol; seg.strokeW = lw; seg.lineStyle = ds.lineStyle;
                    items.push_back(keel::move(seg));
                }
            }
            if (!ds.marker.empty()) {
                const bool filled = ds.hasMarkerFaceColor || ds.markerFaceAuto || ds.markerFaceFlat;
                for (keel::usize k = 0; k < n; ++k) {
                    if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k])) continue;
                    keel::f64 sx = 0.0, sy = 0.0, d = 0.0;
                    proj(ds.x[k], ds.y[k], ds.z[k], sx, sy, d);
                    PainterItem mkIt;
                    mkIt.kind = PainterItem::Kind::Mark;
                    mkIt.depth = d + 0.02;
                    mkIt.px[0] = PX(sx); mkIt.py[0] = PY(sy);
                    mkIt.markSize = ms;
                    mkIt.edgeCol = ds.hasMarkerEdgeColor ? ds.markerEdgeColor : baseCol;
                    mkIt.faceCol = ds.hasMarkerFaceColor ? ds.markerFaceColor : baseCol;
                    mkIt.drawFace = filled;
                    mkIt.drawEdge = !ds.markerEdgeNone;
                    mkIt.strokeW = lw;
                    mkIt.marker = ds.marker.as_ref();
                    items.push_back(keel::move(mkIt));
                }
            }
        } else {
            for (keel::usize k = 0; k + 1 < n; ++k) {
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || !keel::is_finite(ds.z[k])
                    || !keel::is_finite(ds.x[k + 1]) || !keel::is_finite(ds.y[k + 1]) || !keel::is_finite(ds.z[k + 1]))
                    continue;
                keel::f64 sx0 = 0.0, sy0 = 0.0, d0 = 0.0, sx1 = 0.0, sy1 = 0.0, d1 = 0.0;
                proj(ds.x[k], ds.y[k], ds.z[k], sx0, sy0, d0);
                proj(ds.x[k + 1], ds.y[k + 1], ds.z[k + 1], sx1, sy1, d1);
                PainterItem seg;
                seg.kind = PainterItem::Kind::Seg;
                seg.depth = 0.5 * (d0 + d1) + 0.01;
                seg.px[0] = PX(sx0); seg.py[0] = PY(sy0);
                seg.px[1] = PX(sx1); seg.py[1] = PY(sy1);
                seg.edgeCol = zColor(ds.z[k]); seg.strokeW = lw;
                items.push_back(keel::move(seg));
            }
        }
    }

    keel::sort(items.begin(), items.end(), [](const PainterItem &a, const PainterItem &b) {
        return a.depth < b.depth;
    });
    for (const auto &it : items) {
        switch (it.kind) {
        case PainterItem::Kind::Quad:
            if (it.drawFace) {
                const keel::f64 qxs[4] = {it.px[0], it.px[1], it.px[2], it.px[3]};
                const keel::f64 qys[4] = {it.py[0], it.py[1], it.py[2], it.py[3]};
                addPoly(out, qxs, qys, it.faceCol, true);
            }
            if (it.drawEdge) {
                if (it.edgeFlat) {
                    for (keel::i32 e = 0; e < 4; ++e) {
                        const keel::i32 en = (e + 1) & 3;
                        addSeg(out, it.px[e], it.py[e], it.px[en], it.py[en],
                               zColor(0.5 * (it.qz[e] + it.qz[en])), it.strokeW);
                    }
                } else {
                    const keel::f64 exs[5] = {it.px[0], it.px[1], it.px[2], it.px[3], it.px[0]};
                    const keel::f64 eys[5] = {it.py[0], it.py[1], it.py[2], it.py[3], it.py[0]};
                    addLine(out, exs, eys, it.edgeCol, it.strokeW);
                }
            }
            break;
        case PainterItem::Kind::Poly:
            if (it.drawFace)
                addPoly(out, it.polyX.as_ref(), it.polyY.as_ref(), it.faceCol, true);
            if (it.drawEdge) {
                if (!it.closePolyEdge) {
                    addLine(out, it.polyX.as_ref(), it.polyY.as_ref(), it.edgeCol, it.strokeW);
                } else if (!it.polyX.empty()) {
                    keel::Array<keel::f64> edgeX = it.polyX.clone(), edgeY = it.polyY.clone();
                    edgeX.push_back(it.polyX[0]); edgeY.push_back(it.polyY[0]);
                    addLine(out, edgeX.as_ref(), edgeY.as_ref(), it.edgeCol, it.strokeW);
                }
            }
            break;
        case PainterItem::Kind::Seg:
            addSeg(out, it.px[0], it.py[0], it.px[1], it.py[1], it.edgeCol, it.strokeW, it.lineStyle);
            break;
        case PainterItem::Kind::Mark:
            addMarker(out, it.px[0], it.py[0], it.markSize, it.edgeCol, it.marker,
                      it.drawFace, it.faceCol, !it.drawEdge, it.strokeW);
            break;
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
    keel::Function<void(keel::f64, keel::f64, keel::f64, keel::f64 &, keel::f64 &)> projFn(projPx);
    render3dFrontChrome(ax, xlo3, xhi3, ylo3, yhi3, zlo3, zhi3,
                        backX, backY, backZ, zCornerX, zCornerY,
                        tx.as_ref(), ty.as_ref(), tz.as_ref(),
                        projFn, uiScale, ptToPx, darkSurface, out);
}

} // namespace numkit::figrender::detail
