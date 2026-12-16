// src/graphics/render/render_contour.cpp
#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/math.h>
#include <keel/array.h>

namespace numkit::figrender::detail {

struct TriVert {
    keel::f64 x = 0.0;
    keel::f64 y = 0.0;
    keel::f64 z = 0.0;
};

keel::i32 clipPolyZ(const TriVert *in, keel::i32 inN, keel::f64 thresh, bool keepAbove,
                    TriVert *out) noexcept
{
    if (inN < 3)
        return 0;
    keel::i32 outN = 0;
    auto inside = [&](keel::f64 z) noexcept {
        return keepAbove ? (z >= thresh) : (z <= thresh);
    };
    TriVert prev = in[inN - 1];
    bool prevIn = inside(prev.z);
    for (keel::i32 i = 0; i < inN; ++i) {
        const TriVert cur = in[i];
        const bool curIn = inside(cur.z);
        if (curIn != prevIn) {
            const keel::f64 dz = cur.z - prev.z;
            const keel::f64 t = keel::abs(dz) > 1e-15 ? keel::clamp((thresh - prev.z) / dz, 0.0, 1.0) : 0.5;
            out[outN++] = TriVert{prev.x + t * (cur.x - prev.x),
                                  prev.y + t * (cur.y - prev.y),
                                  thresh};
        }
        if (curIn)
            out[outN++] = cur;
        prev = cur;
        prevIn = curIn;
    }
    return outN;
}

keel::i32 clipPolyRect2D(const keel::f64 *inX, const keel::f64 *inY, keel::i32 inN,
                         const Rect &r, keel::f64 *outX, keel::f64 *outY) noexcept
{
    if (inN < 3)
        return 0;
    keel::f64 bx[16], by[16];
    keel::f64 cx[16], cy[16];
    keel::i32 n = keel::min<keel::i32>(inN, 12);
    for (keel::i32 i = 0; i < n; ++i) {
        bx[i] = inX[i];
        by[i] = inY[i];
    }

    auto clipEdge = [&](keel::i32 edge) {
        if (n < 3) { n = 0; return; }
        auto inside = [&](keel::f64 x, keel::f64 y) noexcept {
            if (edge == 0) return x >= r.x0;
            if (edge == 1) return x <= r.x1;
            if (edge == 2) return y >= r.y0;
            return y <= r.y1;
        };
        auto intersect = [&](keel::f64 x0, keel::f64 y0, keel::f64 x1, keel::f64 y1,
                             keel::f64 &ix, keel::f64 &iy) noexcept {
            if (edge == 0 || edge == 1) {
                const keel::f64 xe = (edge == 0) ? r.x0 : r.x1;
                const keel::f64 dx = x1 - x0;
                const keel::f64 t = keel::abs(dx) > 1e-12 ? (xe - x0) / dx : 0.5;
                ix = xe;
                iy = y0 + t * (y1 - y0);
            } else {
                const keel::f64 ye = (edge == 2) ? r.y0 : r.y1;
                const keel::f64 dy = y1 - y0;
                const keel::f64 t = keel::abs(dy) > 1e-12 ? (ye - y0) / dy : 0.5;
                ix = x0 + t * (x1 - x0);
                iy = ye;
            }
        };
        keel::i32 m = 0;
        keel::f64 px = bx[n - 1], py = by[n - 1];
        bool pin = inside(px, py);
        for (keel::i32 i = 0; i < n; ++i) {
            const keel::f64 qx = bx[i], qy = by[i];
            const bool qin = inside(qx, qy);
            if (qin != pin && m < 15) {
                intersect(px, py, qx, qy, cx[m], cy[m]);
                ++m;
            }
            if (qin && m < 15) {
                cx[m] = qx; cy[m] = qy;
                ++m;
            }
            px = qx; py = qy; pin = qin;
        }
        n = m;
        for (keel::i32 i = 0; i < n; ++i) {
            bx[i] = cx[i];
            by[i] = cy[i];
        }
    };

    for (keel::i32 e = 0; e < 4; ++e)
        clipEdge(e);
    for (keel::i32 i = 0; i < n; ++i) {
        outX[i] = bx[i];
        outY[i] = by[i];
    }
    return n;
}

void renderContourDataset(const RenderAxes &ax, const RenderDataset &ds,
                          const PlotTransform &tf, keel::f64 lw,
                          keel::Array<Cmd> &out)
{
    if (ds.zRows < 2 || ds.zCols < 2 || ds.z.size() < ds.zRows * ds.zCols)
        return;

    keel::f64 zmin = +keel::kInf, zmax = -keel::kInf;
    for (keel::f64 v : ds.z) {
        if (keel::is_finite(v)) {
            zmin = keel::min(zmin, v);
            zmax = keel::max(zmax, v);
        }
    }
    if (!(zmax > zmin))
        return;

    keel::Array<keel::f64> rawLevels = !ds.levels.empty()
                                           ? ds.levels.clone()
                                           : niceTicks(zmin, zmax, 8);
    keel::Array<keel::f64> levels;
    levels.reserve(rawLevels.size());
    for (keel::f64 v : rawLevels) {
        if (keel::is_finite(v))
            levels.push_back(v);
    }
    keel::sort(levels.begin(), levels.end());
    keel::Array<keel::f64> uniqLevels;
    for (keel::f64 v : levels) {
        if (uniqLevels.empty() || v > uniqLevels.back() + 1e-12)
            uniqLevels.push_back(v);
    }
    if (uniqLevels.empty())
        return;

    const keel::f64 cLo = ax.hasCLim ? ax.cLo : zmin;
    const keel::f64 cHi = ax.hasCLim ? ax.cHi : zmax;
    const keel::f64 cSpan = (cHi > cLo) ? (cHi - cLo) : 1.0;

    auto gx = [&](keel::usize c) -> keel::f64 {
        return ds.x.empty() ? keel::as<keel::f64>(c + 1)
                            : ds.x[keel::min(c, ds.x.size() - 1)];
    };
    auto gy = [&](keel::usize r) -> keel::f64 {
        return ds.y.empty() ? keel::as<keel::f64>(r + 1)
                            : ds.y[keel::min(r, ds.y.size() - 1)];
    };

    const bool rightY = ax.yyEnabled && ds.rightYAxis;

    // Pass 1: Filled contour bands (contourf) via 4-triangle cell subdivision + exact z-clipping.
    if (ds.contourFilled) {
        const keel::usize nBands = uniqLevels.size();
        keel::Array<RenderRgb> bandCols;
        bandCols.reserve(nBands);
        for (keel::usize b = 0; b < nBands; ++b) {
            const keel::f64 repVal = (b + 1 == nBands) ? zmax : uniqLevels[b];
            bandCols.push_back(sampleColormap((repVal - cLo) / cSpan,
                                              ax.colormapName.as_ref(),
                                              ax.customColormap.as_ref()));
        }

        for (keel::usize r = 0; r + 1 < ds.zRows; ++r) {
            const keel::f64 y0 = gy(r), y1 = gy(r + 1);
            const keel::f64 ym = 0.5 * (y0 + y1);
            for (keel::usize c = 0; c + 1 < ds.zCols; ++c) {
                const keel::f64 z00 = ds.z[r * ds.zCols + c];
                const keel::f64 z10 = ds.z[r * ds.zCols + (c + 1)];
                const keel::f64 z11 = ds.z[(r + 1) * ds.zCols + (c + 1)];
                const keel::f64 z01 = ds.z[(r + 1) * ds.zCols + c];
                if (!keel::is_finite(z00) || !keel::is_finite(z10)
                    || !keel::is_finite(z11) || !keel::is_finite(z01))
                    continue;
                const keel::f64 x0 = gx(c), x1 = gx(c + 1);
                const keel::f64 xm = 0.5 * (x0 + x1);
                const keel::f64 zm = 0.25 * (z00 + z10 + z11 + z01);

                const TriVert v00{x0, y0, z00};
                const TriVert v10{x1, y0, z10};
                const TriVert v11{x1, y1, z11};
                const TriVert v01{x0, y1, z01};
                const TriVert vm{xm, ym, zm};
                const TriVert tris[4][3] = {
                    {v00, v10, vm},
                    {v10, v11, vm},
                    {v11, v01, vm},
                    {v01, v00, vm},
                };

                for (keel::i32 ti = 0; ti < 4; ++ti) {
                    const TriVert *tri = tris[ti];
                    const keel::f64 tMin = keel::min(tri[0].z, keel::min(tri[1].z, tri[2].z));
                    const keel::f64 tMax = keel::max(tri[0].z, keel::max(tri[1].z, tri[2].z));
                    for (keel::usize b = 0; b < nBands; ++b) {
                        const keel::f64 bLo = uniqLevels[b];
                        const bool hasHi = (b + 1 < nBands);
                        const keel::f64 bHi = hasHi ? uniqLevels[b + 1] : +keel::kInf;
                        if (tMax < bLo || (hasHi && tMin > bHi))
                            continue;

                        TriVert bufA[8], bufB[8];
                        keel::i32 cnt = clipPolyZ(tri, 3, bLo, true, bufA);
                        if (cnt < 3)
                            continue;
                        const TriVert *poly = bufA;
                        if (hasHi) {
                            cnt = clipPolyZ(bufA, cnt, bHi, false, bufB);
                            if (cnt < 3)
                                continue;
                            poly = bufB;
                        }
                        keel::f64 sx[16], sy[16], cx[16], cy[16];
                        bool ok = true;
                        for (keel::i32 k = 0; k < cnt; ++k) {
                            if (!validPoint(tf, rightY, poly[k].x, poly[k].y)) {
                                ok = false;
                                break;
                            }
                            sx[k] = tf.X(poly[k].x);
                            sy[k] = tf.Ys(poly[k].y, rightY);
                        }
                        if (!ok)
                            continue;
                        const keel::i32 clippedN = clipPolyRect2D(sx, sy, cnt, tf.plot, cx, cy);
                        if (clippedN >= 3) {
                            addPoly(out,
                                    keel::ArrayRef<keel::f64>(cx, keel::as<keel::usize>(clippedN)),
                                    keel::ArrayRef<keel::f64>(cy, keel::as<keel::usize>(clippedN)),
                                    bandCols[b], true);
                        }
                    }
                }
            }
        }
    }

    if (ds.contourFilled && ds.edgeNone)
        return;

    auto interpPt = [&](keel::f64 x0, keel::f64 y0, keel::f64 z0,
                        keel::f64 x1, keel::f64 y1, keel::f64 z1,
                        keel::f64 lvl, keel::f64 &ox, keel::f64 &oy) -> bool {
        const keel::f64 dz = z1 - z0;
        const keel::f64 t = keel::abs(dz) > 1e-15 ? (lvl - z0) / dz : 0.5;
        const keel::f64 ix = x0 + t * (x1 - x0);
        const keel::f64 iy = y0 + t * (y1 - y0);
        if (!validPoint(tf, rightY, ix, iy))
            return false;
        ox = tf.X(ix);
        oy = tf.Ys(iy, rightY);
        return true;
    };

    const keel::f64 lineW = ds.contourFilled ? keel::max(0.65, lw * 0.85) : lw;
    const RenderRgb filledEdgeCol = ds.hasEdgeColor ? ds.edgeColor : RenderRgb(0x20, 0x20, 0x20);

    for (keel::f64 lvl : uniqLevels) {
        if (!keel::is_finite(lvl) || lvl < zmin || lvl > zmax)
            continue;
        const RenderRgb col = ds.contourFilled
                                  ? filledEdgeCol
                                  : sampleColormap((lvl - cLo) / cSpan,
                                                   ax.colormapName.as_ref(),
                                                   ax.customColormap.as_ref());
        for (keel::usize r = 0; r + 1 < ds.zRows; ++r) {
            const keel::f64 y0 = gy(r), y1 = gy(r + 1);
            for (keel::usize c = 0; c + 1 < ds.zCols; ++c) {
                const keel::f64 z00 = ds.z[r * ds.zCols + c];
                const keel::f64 z10 = ds.z[r * ds.zCols + (c + 1)];
                const keel::f64 z11 = ds.z[(r + 1) * ds.zCols + (c + 1)];
                const keel::f64 z01 = ds.z[(r + 1) * ds.zCols + c];
                if (!keel::is_finite(z00) || !keel::is_finite(z10)
                    || !keel::is_finite(z11) || !keel::is_finite(z01))
                    continue;
                const keel::f64 x0 = gx(c), x1 = gx(c + 1);

                keel::f64 px[4], py[4];
                keel::i32 cnt = 0;
                if ((z00 < lvl) != (z10 < lvl) && interpPt(x0, y0, z00, x1, y0, z10, lvl, px[cnt], py[cnt])) ++cnt;
                if ((z10 < lvl) != (z11 < lvl) && interpPt(x1, y0, z10, x1, y1, z11, lvl, px[cnt], py[cnt])) ++cnt;
                if ((z11 < lvl) != (z01 < lvl) && interpPt(x1, y1, z11, x0, y1, z01, lvl, px[cnt], py[cnt])) ++cnt;
                if ((z01 < lvl) != (z00 < lvl) && interpPt(x0, y1, z01, x0, y0, z00, lvl, px[cnt], py[cnt])) ++cnt;

                if (cnt >= 2)
                    addClippedSeg(out, px[0], py[0], px[1], py[1], tf.plot, col, lineW);
                if (cnt == 4)
                    addClippedSeg(out, px[2], py[2], px[3], py[3], tf.plot, col, lineW);
            }
        }
    }
}

} // namespace numkit::figrender::detail
