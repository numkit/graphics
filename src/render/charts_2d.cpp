// src/graphics/render/render_charts2d.cpp
#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/math.h>
#include <keel/array.h>

namespace numkit::figrender::detail {

namespace {

keel::f64 gridMinStep(keel::Array<keel::f64> &vals)
{
    if (vals.size() < 2)
        return 1.0;
    keel::sort(vals.begin(), vals.end());
    const keel::f64 span = vals.back() - vals.front();
    if (!(span > 0.0))
        return 1.0;
    keel::f64 minStep = span;
    const keel::f64 eps = span * 1e-9;
    for (keel::usize i = 1; i < vals.size(); ++i) {
        const keel::f64 d = vals[i] - vals[i - 1];
        if (d > eps && d < minStep)
            minStep = d;
    }
    return minStep > 0.0 ? minStep : 1.0;
}

RenderRgb rgbFromUnitTriplet(keel::f64 r, keel::f64 g, keel::f64 b) noexcept
{
    auto c255 = [](keel::f64 d) noexcept -> keel::u8 {
        if (!keel::is_finite(d) || d <= 0.0) return 0u;
        if (d >= 1.0) return 255u;
        return keel::as<keel::u8>(keel::round_i64(d * 255.0));
    };
    return RenderRgb(c255(r), c255(g), c255(b));
}

struct SurfVert2D {
    keel::f64 rx = 0.0;
    keel::f64 ry = 0.0;
    keel::f64 normC = 0.0;
    bool posOk = false;
    bool cOk = false;
};

keel::f64 surfCoordX2D(const RenderDataset &ds, keel::usize r, keel::usize c, keel::usize cols) noexcept
{
    if (ds.xRows > 0 && ds.xCols > 0 && ds.x.size() >= (r + 1) * cols)
        return ds.x[r * cols + c];
    if (c < ds.x.size())
        return ds.x[c];
    return keel::as<keel::f64>(c + 1);
}

keel::f64 surfCoordY2D(const RenderDataset &ds, keel::usize r, keel::usize c, keel::usize cols) noexcept
{
    if (ds.yRows > 0 && ds.yCols > 0 && ds.y.size() >= (r + 1) * cols)
        return ds.y[r * cols + c];
    if (r < ds.y.size())
        return ds.y[r];
    return keel::as<keel::f64>(r + 1);
}

bool isTopLeftEdge2D(keel::i64 dx, keel::i64 dy) noexcept
{
    return (dy == 0 && dx > 0) || (dy < 0);
}

void rasterizeSurfTri2D(
    keel::Array<keel::u8> &rgba,
    keel::i32 pw,
    keel::i32 ph,
    const keel::StaticArray<RenderRgb, 256> &lut,
    SurfVert2D v0,
    SurfVert2D v1,
    SurfVert2D v2,
    bool isInterp,
    RenderRgb flatCol,
    keel::u8 baseAlpha
) noexcept
{
    const keel::f64 maxCoord = 5.0e7;
    if (keel::abs(v0.rx) > maxCoord || keel::abs(v0.ry) > maxCoord
        || keel::abs(v1.rx) > maxCoord || keel::abs(v1.ry) > maxCoord
        || keel::abs(v2.rx) > maxCoord || keel::abs(v2.ry) > maxCoord)
        return;

    const keel::f64 minFx = keel::min(v0.rx, keel::min(v1.rx, v2.rx));
    const keel::f64 maxFx = keel::max(v0.rx, keel::max(v1.rx, v2.rx));
    const keel::f64 minFy = keel::min(v0.ry, keel::min(v1.ry, v2.ry));
    const keel::f64 maxFy = keel::max(v0.ry, keel::max(v1.ry, v2.ry));
    if (maxFx < 0.0 || minFx >= keel::as<keel::f64>(pw)
        || maxFy < 0.0 || minFy >= keel::as<keel::f64>(ph))
        return;

    keel::i64 x0 = keel::round_i64(v0.rx * 16.0);
    keel::i64 y0 = keel::round_i64(v0.ry * 16.0);
    keel::i64 x1 = keel::round_i64(v1.rx * 16.0);
    keel::i64 y1 = keel::round_i64(v1.ry * 16.0);
    keel::i64 x2 = keel::round_i64(v2.rx * 16.0);
    keel::i64 y2 = keel::round_i64(v2.ry * 16.0);
    keel::f64 c0 = v0.normC, c1 = v1.normC, c2 = v2.normC;

    keel::i64 area2 = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
    if (area2 == 0) return;
    if (area2 < 0) {
        keel::swap(x1, x2);
        keel::swap(y1, y2);
        keel::swap(c1, c2);
        area2 = -area2;
    }

    const keel::i32 minX = keel::max(0, keel::as<keel::i32>(keel::floor(minFx)));
    const keel::i32 maxX = keel::min(pw - 1, keel::as<keel::i32>(keel::ceil(maxFx)));
    const keel::i32 minY = keel::max(0, keel::as<keel::i32>(keel::floor(minFy)));
    const keel::i32 maxY = keel::min(ph - 1, keel::as<keel::i32>(keel::ceil(maxFy)));
    if (minX > maxX || minY > maxY) return;

    const keel::i64 dx0 = x1 - x0, dy0 = y1 - y0;
    const keel::i64 dx1 = x2 - x1, dy1 = y2 - y1;
    const keel::i64 dx2 = x0 - x2, dy2 = y0 - y2;
    const keel::i64 bias0 = isTopLeftEdge2D(dx0, dy0) ? 0 : -1;
    const keel::i64 bias1 = isTopLeftEdge2D(dx1, dy1) ? 0 : -1;
    const keel::i64 bias2 = isTopLeftEdge2D(dx2, dy2) ? 0 : -1;

    const keel::i64 stepX0 = -dy0 * 16, stepY0 = dx0 * 16;
    const keel::i64 stepX1 = -dy1 * 16, stepY1 = dx1 * 16;
    const keel::i64 stepX2 = -dy2 * 16, stepY2 = dx2 * 16;
    const keel::i64 px0 = keel::as<keel::i64>(minX) * 16 + 8;
    const keel::i64 py0 = keel::as<keel::i64>(minY) * 16 + 8;

    keel::i64 eRow0 = dx0 * (py0 - y0) - dy0 * (px0 - x0) + bias0;
    keel::i64 eRow1 = dx1 * (py0 - y1) - dy1 * (px0 - x1) + bias1;
    keel::i64 eRow2 = dx2 * (py0 - y2) - dy2 * (px0 - x2) + bias2;

    const keel::f64 invArea2 = 1.0 / keel::as<keel::f64>(area2);
    const keel::f64 cStepX = isInterp
        ? ((c1 - c0) * keel::as<keel::f64>(stepX2) + (c2 - c0) * keel::as<keel::f64>(stepX0)) * invArea2
        : 0.0;
    const keel::f64 cStepY = isInterp
        ? ((c1 - c0) * keel::as<keel::f64>(stepY2) + (c2 - c0) * keel::as<keel::f64>(stepY0)) * invArea2
        : 0.0;
    keel::f64 cRow = isInterp
        ? (c0 + ((c1 - c0) * keel::as<keel::f64>(eRow2 - bias2)
                 + (c2 - c0) * keel::as<keel::f64>(eRow0 - bias0)) * invArea2)
        : 0.0;

    for (keel::i32 py = minY; py <= maxY; ++py) {
        keel::i64 e0 = eRow0, e1 = eRow1, e2 = eRow2;
        keel::f64 cVal = cRow;
        const keel::usize rowOff = keel::as<keel::usize>(py) * keel::as<keel::usize>(pw) * 4u;
        for (keel::i32 px = minX; px <= maxX; ++px) {
            if ((e0 | e1 | e2) >= 0) {
                const keel::usize o = rowOff + keel::as<keel::usize>(px) * 4u;
                RenderRgb col = flatCol;
                if (isInterp) {
                    const keel::f64 tc = keel::clamp(cVal, 0.0, 1.0);
                    const keel::usize li = keel::as<keel::usize>(keel::round_i64(tc * 255.0));
                    col = lut[li < 256u ? li : 255u];
                }
                rgba[o + 0u] = col.r;
                rgba[o + 1u] = col.g;
                rgba[o + 2u] = col.b;
                rgba[o + 3u] = baseAlpha;
            }
            e0 += stepX0;
            e1 += stepX1;
            e2 += stepX2;
            cVal += cStepX;
        }
        eRow0 += stepY0;
        eRow1 += stepY1;
        eRow2 += stepY2;
        cRow += cStepY;
    }
}

void antiAliasSurfEdge2D(
    keel::Array<keel::u8> &rgba,
    keel::i32 pw,
    keel::i32 ph,
    const keel::StaticArray<RenderRgb, 256> &lut,
    SurfVert2D a,
    SurfVert2D b,
    keel::f64 inX,
    keel::f64 inY,
    bool isInterp,
    keel::f64 flatNormC,
    keel::u8 baseAlpha
) noexcept
{
    if (baseAlpha == 0u) return;
    const keel::f64 dx = b.rx - a.rx;
    const keel::f64 dy = b.ry - a.ry;
    const keel::f64 lenSq = dx * dx + dy * dy;
    if (!(lenSq > 1e-6)) return;
    const keel::f64 len = keel::sqrt(lenSq);
    const keel::f64 ux = dx / len, uy = dy / len;
    keel::f64 nx = -uy, ny = ux;
    if (nx * (inX - a.rx) + ny * (inY - a.ry) > 0.0) {
        nx = -nx;
        ny = -ny;
    }

    const keel::f64 pad = 1.25;
    const keel::i32 minX = keel::max(0, keel::as<keel::i32>(keel::floor(keel::min(a.rx, b.rx) - pad)));
    const keel::i32 maxX = keel::min(pw - 1, keel::as<keel::i32>(keel::ceil(keel::max(a.rx, b.rx) + pad)));
    const keel::i32 minY = keel::max(0, keel::as<keel::i32>(keel::floor(keel::min(a.ry, b.ry) - pad)));
    const keel::i32 maxY = keel::min(ph - 1, keel::as<keel::i32>(keel::ceil(keel::max(a.ry, b.ry) + pad)));
    if (minX > maxX || minY > maxY) return;

    const keel::f64 invLen = 1.0 / len;
    for (keel::i32 py = minY; py <= maxY; ++py) {
        const keel::f64 cy = keel::as<keel::f64>(py) + 0.5;
        keel::i32 rowMinX = minX;
        keel::i32 rowMaxX = maxX;
        if (keel::abs(dy) > 0.25) {
            const keel::f64 xAtY = a.rx + (cy - a.ry) * (dx / dy);
            const keel::f64 halfSpanX = (0.95 * len) / keel::abs(dy) + 1.5;
            rowMinX = keel::max(minX, keel::as<keel::i32>(keel::floor(xAtY - halfSpanX)));
            rowMaxX = keel::min(maxX, keel::as<keel::i32>(keel::ceil(xAtY + halfSpanX)));
        }
        const keel::usize rowOff = keel::as<keel::usize>(py) * keel::as<keel::usize>(pw) * 4u;
        for (keel::i32 px = rowMinX; px <= rowMaxX; ++px) {
            const keel::usize o = rowOff + keel::as<keel::usize>(px) * 4u;
            const keel::u8 curA = rgba[o + 3u];
            if (curA >= baseAlpha) continue;
            const keel::f64 cx = keel::as<keel::f64>(px) + 0.5;
            const keel::f64 vx = cx - a.rx, vy = cy - a.ry;
            const keel::f64 sProj = vx * ux + vy * uy;
            if (sProj < -0.75 || sProj > len + 0.75) continue;
            const keel::f64 dOut = vx * nx + vy * ny;
            if (dOut <= -0.5 || dOut >= 0.85) continue;
            keel::f64 cov = keel::clamp(0.85 - dOut, 0.0, 1.0);
            if (sProj < 0.0) cov *= keel::clamp(1.0 + sProj / 0.75, 0.0, 1.0);
            else if (sProj > len) cov *= keel::clamp(1.0 - (sProj - len) / 0.75, 0.0, 1.0);
            const keel::u8 fringeA = keel::as<keel::u8>(
                keel::clamp<keel::i64>(keel::round_i64(keel::as<keel::f64>(baseAlpha) * cov), 0, 255));
            if (fringeA <= curA) continue;
            const keel::f64 tc = isInterp
                ? keel::clamp(a.normC + keel::clamp(sProj * invLen, 0.0, 1.0) * (b.normC - a.normC), 0.0, 1.0)
                : flatNormC;
            const keel::usize li = keel::as<keel::usize>(keel::round_i64(tc * 255.0));
            const RenderRgb col = lut[li < 256u ? li : 255u];
            rgba[o + 0u] = col.r;
            rgba[o + 1u] = col.g;
            rgba[o + 2u] = col.b;
            rgba[o + 3u] = fringeA;
        }
    }
}

void renderSurface2dDataset(
    const RenderAxes &ax,
    const RenderDataset &ds,
    const PlotTransform &tf,
    keel::f64 lw,
    keel::Array<Cmd> &out,
    bool darkSurface
)
{
    const keel::usize rows = ds.zRows;
    const keel::usize cols = ds.zCols;
    if (rows < 2 || cols < 2 || ds.z.size() < rows * cols)
        return;

    const bool hasC = (!ds.cdata.empty() && ds.cdataCols == 1 && ds.cdata.size() >= rows * cols);
    keel::f64 clo = ax.cLo;
    keel::f64 chi = ax.cHi;
    if (!ax.hasCLim) {
        if (hasC && ds.cmax > ds.cmin) {
            clo = ds.cmin;
            chi = ds.cmax;
        } else {
            dataRange(hasC ? ds.cdata.as_ref() : ds.z.as_ref(), clo, chi);
        }
    }
    if (!keel::is_finite(clo) || !keel::is_finite(chi) || !(chi > clo)) {
        clo = 0.0;
        chi = 1.0;
    }

    const keel::u8 baseAlpha = keel::as<keel::u8>(
        keel::clamp<keel::i64>(keel::round_i64(keel::clamp(ds.faceAlpha, 0.0, 1.0) * 255.0), 0, 255));
    const bool drawFill = !ds.faceNone && baseAlpha > 0u;
    const bool drawEdge = !ds.edgeNone && ds.lineStyle != RenderLineStyle::None;
    const bool isFixed = ds.hasFaceColor && !ds.faceFlat && !ds.faceInterp;
    const bool isInterp = ds.faceInterp;

    if (drawFill) {
        const keel::i32 pw = keel::max(1, keel::as<keel::i32>(keel::round_i64(tf.plot.x1 - tf.plot.x0)));
        const keel::i32 ph = keel::max(1, keel::as<keel::i32>(keel::round_i64(tf.plot.y1 - tf.plot.y0)));
        keel::StaticArray<RenderRgb, 256> lut{};
        if (isFixed) {
            for (keel::usize i = 0; i < 256u; ++i) lut[i] = ds.faceColor;
        } else {
            const keel::StringRef cmap = ax.colormapName.empty() ? keel::StringRef("parula") : ax.colormapName.as_ref();
            for (keel::usize i = 0; i < 256u; ++i) {
                lut[i] = sampleColormap(keel::as<keel::f64>(i) / 255.0, cmap, ax.customColormap.as_ref());
            }
        }

        const keel::f64 invSpan = (chi > clo) ? (1.0 / (chi - clo)) : 0.0;
        keel::Array<SurfVert2D> verts;
        verts.resize(rows * cols);
        for (keel::usize r = 0; r < rows; ++r) {
            for (keel::usize c = 0; c < cols; ++c) {
                const keel::usize idx = r * cols + c;
                const keel::f64 xv = surfCoordX2D(ds, r, c, cols);
                const keel::f64 yv = surfCoordY2D(ds, r, c, cols);
                const keel::f64 zv = ds.z[idx];
                SurfVert2D v{};
                if (keel::is_finite(xv) && keel::is_finite(yv) && keel::is_finite(zv)
                    && (!tf.xr.log || xv > 0.0) && (!tf.yr.log || yv > 0.0)) {
                    const keel::f64 sx = tf.X(xv);
                    const keel::f64 sy = tf.Y(yv);
                    if (keel::is_finite(sx) && keel::is_finite(sy)) {
                        v.rx = sx - tf.plot.x0;
                        v.ry = sy - tf.plot.y0;
                        v.posOk = true;
                    }
                }
                if (isFixed) {
                    v.cOk = true;
                } else {
                    const keel::f64 cv = hasC ? ds.cdata[idx] : zv;
                    if (keel::is_finite(cv)) {
                        v.normC = keel::clamp((cv - clo) * invSpan, 0.0, 1.0);
                        v.cOk = true;
                    }
                }
                verts[idx] = v;
            }
        }

        const keel::usize cellR = rows - 1;
        const keel::usize cellC = cols - 1;
        keel::Array<keel::u8> cellValid;
        cellValid.resize(cellR * cellC, 0u);
        for (keel::usize r = 0; r < cellR; ++r) {
            for (keel::usize c = 0; c < cellC; ++c) {
                const SurfVert2D &v00 = verts[r * cols + c];
                const SurfVert2D &v01 = verts[r * cols + (c + 1)];
                const SurfVert2D &v11 = verts[(r + 1) * cols + (c + 1)];
                const SurfVert2D &v10 = verts[(r + 1) * cols + c];
                if (!v00.posOk || !v01.posOk || !v11.posOk || !v10.posOk) continue;
                const bool cOk = isFixed ? true : (isInterp ? (v00.cOk && v01.cOk && v11.cOk && v10.cOk) : v00.cOk);
                if (cOk) cellValid[r * cellC + c] = 1u;
            }
        }

        keel::Array<keel::u8> rgba;
        rgba.resize(keel::as<keel::usize>(pw) * keel::as<keel::usize>(ph) * 4u, 0u);
        for (keel::usize r = 0; r < cellR; ++r) {
            for (keel::usize c = 0; c < cellC; ++c) {
                if (!cellValid[r * cellC + c]) continue;
                const SurfVert2D &v00 = verts[r * cols + c];
                const SurfVert2D &v01 = verts[r * cols + (c + 1)];
                const SurfVert2D &v11 = verts[(r + 1) * cols + (c + 1)];
                const SurfVert2D &v10 = verts[(r + 1) * cols + c];
                const keel::usize li = keel::as<keel::usize>(keel::round_i64(keel::clamp(v00.normC, 0.0, 1.0) * 255.0));
                const RenderRgb fc = lut[li < 256u ? li : 255u];
                rasterizeSurfTri2D(rgba, pw, ph, lut, v00, v01, v11, isInterp, fc, baseAlpha);
                rasterizeSurfTri2D(rgba, pw, ph, lut, v00, v11, v10, isInterp, fc, baseAlpha);
            }
        }
        for (keel::usize r = 0; r < cellR; ++r) {
            for (keel::usize c = 0; c < cellC; ++c) {
                if (!cellValid[r * cellC + c]) continue;
                const bool topB = (r == 0) || !cellValid[(r - 1) * cellC + c];
                const bool botB = (r + 1 == cellR) || !cellValid[(r + 1) * cellC + c];
                const bool leftB = (c == 0) || !cellValid[r * cellC + (c - 1)];
                const bool rightB = (c + 1 == cellC) || !cellValid[r * cellC + (c + 1)];
                if (!topB && !botB && !leftB && !rightB) continue;
                const SurfVert2D &v00 = verts[r * cols + c];
                const SurfVert2D &v01 = verts[r * cols + (c + 1)];
                const SurfVert2D &v11 = verts[(r + 1) * cols + (c + 1)];
                const SurfVert2D &v10 = verts[(r + 1) * cols + c];
                const keel::f64 inX = 0.25 * (v00.rx + v01.rx + v11.rx + v10.rx);
                const keel::f64 inY = 0.25 * (v00.ry + v01.ry + v11.ry + v10.ry);
                const keel::f64 fc = keel::clamp(v00.normC, 0.0, 1.0);
                if (topB) antiAliasSurfEdge2D(rgba, pw, ph, lut, v00, v01, inX, inY, isInterp, fc, baseAlpha);
                if (botB) antiAliasSurfEdge2D(rgba, pw, ph, lut, v10, v11, inX, inY, isInterp, fc, baseAlpha);
                if (leftB) antiAliasSurfEdge2D(rgba, pw, ph, lut, v00, v10, inX, inY, isInterp, fc, baseAlpha);
                if (rightB) antiAliasSurfEdge2D(rgba, pw, ph, lut, v01, v11, inX, inY, isInterp, fc, baseAlpha);
            }
        }

        Cmd img;
        img.kind = Cmd::Kind::Image;
        img.img = keel::move(rgba);
        img.imgW = pw;
        img.imgH = ph;
        img.rgbDirect = true;
        img.hasAlpha = true;
        img.fillColor = plotBoxBgFor(darkSurface);
        img.xs.push_back(tf.plot.x0);
        img.xs.push_back(tf.plot.x1);
        img.ys.push_back(tf.plot.y0);
        img.ys.push_back(tf.plot.y1);
        out.push_back(keel::move(img));
    }

    if (drawEdge) {
        const RenderRgb ec = ds.hasEdgeColor ? ds.edgeColor : RenderRgb(0, 0, 0);
        const keel::f64 ew = keel::max(0.5, lw * 0.75);
        keel::Array<keel::f64> px, py;
        for (keel::usize r = 0; r < rows; ++r) {
            px.clear();
            py.clear();
            for (keel::usize c = 0; c < cols; ++c) {
                const keel::f64 xv = surfCoordX2D(ds, r, c, cols);
                const keel::f64 yv = surfCoordY2D(ds, r, c, cols);
                if (!keel::is_finite(xv) || !keel::is_finite(yv) || !keel::is_finite(ds.z[r * cols + c])) {
                    if (px.size() >= 2) addClippedLine(out, px, py, tf.plot, ec, ew, ds.lineStyle);
                    px.clear(); py.clear();
                    continue;
                }
                px.push_back(tf.X(xv));
                py.push_back(tf.Y(yv));
            }
            if (px.size() >= 2) addClippedLine(out, px, py, tf.plot, ec, ew, ds.lineStyle);
        }
        for (keel::usize c = 0; c < cols; ++c) {
            px.clear();
            py.clear();
            for (keel::usize r = 0; r < rows; ++r) {
                const keel::f64 xv = surfCoordX2D(ds, r, c, cols);
                const keel::f64 yv = surfCoordY2D(ds, r, c, cols);
                if (!keel::is_finite(xv) || !keel::is_finite(yv) || !keel::is_finite(ds.z[r * cols + c])) {
                    if (px.size() >= 2) addClippedLine(out, px, py, tf.plot, ec, ew, ds.lineStyle);
                    px.clear(); py.clear();
                    continue;
                }
                px.push_back(tf.X(xv));
                py.push_back(tf.Y(yv));
            }
            if (px.size() >= 2) addClippedLine(out, px, py, tf.plot, ec, ew, ds.lineStyle);
        }
    }
}

} // namespace

keel::f64 computeQuiverScale(const RenderDataset &ds)
{
    if (!ds.quiverAutoScale)
        return 1.0;
    const keel::usize n = keel::min(ds.x.empty() ? ds.y.size() : keel::min(ds.x.size(), ds.y.size()),
                                    keel::min(ds.u.size(), ds.v.size()));
    if (n == 0)
        return 1.0;

    keel::Array<keel::f64> ux, uy;
    ux.reserve(n);
    uy.reserve(n);
    for (keel::usize k = 0; k < n; ++k) {
        const keel::f64 xv = ds.x.empty() ? keel::as<keel::f64>(k + 1) : ds.x[k];
        const keel::f64 yv = ds.y[k];
        if (keel::is_finite(xv)) ux.push_back(xv);
        if (keel::is_finite(yv)) uy.push_back(yv);
    }
    const keel::f64 delx = gridMinStep(ux);
    const keel::f64 dely = gridMinStep(uy);
    const keel::f64 delDiag = keel::hypot(delx, dely);

    keel::f64 maxLen = 0.0;
    for (keel::usize k = 0; k < n; ++k) {
        const keel::f64 u = ds.u[k], v = ds.v[k];
        if (!keel::is_finite(u) || !keel::is_finite(v))
            continue;
        const keel::f64 len = keel::hypot(u, v);
        if (len > maxLen)
            maxLen = len;
    }
    if (!(maxLen > 1e-12))
        return 1.0;
    const keel::f64 factor = (keel::is_finite(ds.quiverAutoScaleFactor) && ds.quiverAutoScaleFactor > 0.0)
                                 ? ds.quiverAutoScaleFactor : 0.9;
    return (factor * 0.9 * delDiag) / maxLen;
}

void render2dSeries(const RenderAxes &ax, const PlotTransform &tf,
                    keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out,
                    bool darkSurface)
{
    // Pre-scan visible Bar datasets for grouped offsets, stacked baselines, and category spacing.
    keel::usize totalBars = 0;
    keel::usize maxBarN = 0;
    keel::f64 barDx = 1.0;
    keel::f64 minBarStep = 1e300;
    for (const auto &ds : ax.datasets) {
        if (!ds.visible || ds.kind != RenderChartKind::Bar)
            continue;
        ++totalBars;
        const keel::usize bn = ds.x.empty() ? ds.y.size() : keel::min(ds.x.size(), ds.y.size());
        if (bn > maxBarN) maxBarN = bn;
        for (keel::usize j = 1; j < bn; ++j) {
            const keel::f64 xPrev = ds.x.empty() ? keel::as<keel::f64>(j) : ds.x[j - 1];
            const keel::f64 xCur = ds.x.empty() ? keel::as<keel::f64>(j + 1) : ds.x[j];
            const keel::f64 d = keel::abs(xCur - xPrev);
            if (d > 1e-12 && d < minBarStep) minBarStep = d;
        }
    }
    if (minBarStep < 1e299) barDx = minBarStep;
    keel::Array<keel::f64> barPosStack;
    keel::Array<keel::f64> barNegStack;
    bool barStackInit = false;
    keel::usize barIdx = 0;

    keel::usize maxAreaN = 0;
    for (const auto &ds : ax.datasets) {
        if (!ds.visible || ds.kind != RenderChartKind::Area)
            continue;
        const keel::usize an = ds.x.empty() ? ds.y.size() : keel::min(ds.x.size(), ds.y.size());
        if (an > maxAreaN) maxAreaN = an;
    }
    keel::Array<keel::f64> areaPosStack;
    keel::Array<keel::f64> areaNegStack;
    bool areaStackInit = false;

    keel::usize seriesIdx = 0;
    for (const auto &ds : ax.datasets) {
        if (!ds.visible || is3dDataset(ax, ds)
            || ds.kind == RenderChartKind::ImageIndexed
            || ds.kind == RenderChartKind::ImageRgb
            || ds.kind == RenderChartKind::Text)
            continue;

        const RenderRgb col = ds.hasColor ? ds.color : seriesPalette()[seriesIdx % seriesPalette().size()];
        ++seriesIdx;
        const keel::f64 lwPts = ds.lineWidth > 0.0 ? ds.lineWidth : 1.0;
        const keel::f64 lw = keel::max(0.75, lwPts * ptToPx);

        if (is2dFlatSurface(ax, ds)) {
            renderSurface2dDataset(ax, ds, tf, lw, out, darkSurface);
            continue;
        }
        if (ds.kind == RenderChartKind::Contour) {
            renderContourDataset(ax, ds, tf, lw, out);
            continue;
        }

        const keel::usize n = ds.x.empty() ? ds.y.size() : keel::min(ds.x.size(), ds.y.size());
        if (n == 0)
            continue;
        auto xAt = [&](keel::usize k) -> keel::f64 {
            return ds.x.empty() ? keel::as<keel::f64>(k + 1) : ds.x[k];
        };

        const bool rightY = ax.yyEnabled && ds.rightYAxis;
        const AxisRange &YRs = tf.yRange(rightY);
        const keel::f64 ms = (ds.markerSize > 0.0 ? ds.markerSize : 6.0) * ptToPx;
        const RenderRgb mkEdge = ds.hasMarkerEdgeColor ? ds.markerEdgeColor : col;
        const bool mkHasFill = ds.hasMarkerFaceColor || ds.markerFaceAuto;
        const RenderRgb mkFill = ds.hasMarkerFaceColor ? ds.markerFaceColor : col;
        const keel::f64 mkStrokeW = keel::max(1.0, lwPts * ptToPx);

        auto emitMarkers = [&](keel::StringRef kindStr) {
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 xv = xAt(k), yv = ds.y[k];
                if (!validPoint(tf, rightY, xv, yv)) continue;
                const keel::f64 mx = tf.X(xv), my = tf.Ys(yv, rightY);
                if (tf.markerInPlot(mx, my))
                    addMarker(out, mx, my, ms, mkEdge, kindStr, mkHasFill, mkFill,
                              ds.markerEdgeNone, mkStrokeW);
            }
        };

        switch (ds.kind) {
        case RenderChartKind::Line: {
            if (ds.isConstantLine) {
                const keel::f64 val = ds.constantLineY ? ds.y[0] : ds.x[0];
                if (keel::is_finite(val)) {
                    const RenderRgb clCol = adaptInkForSurface(col, darkSurface);
                    const RenderRgb lblCol = adaptInkForSurface(ds.hasLabelColor ? ds.labelColor : col, darkSurface);
                    if (ds.constantLineY) {
                        const keel::f64 sy = tf.Ys(val, rightY);
                        if (ds.lineStyle != RenderLineStyle::None)
                            addClippedSeg(out, tf.plot.x0, sy, tf.plot.x1, sy, tf.plot, clCol, lw, ds.lineStyle);
                        if (!ds.constantLineLabel.empty() && sy >= tf.plot.y0 - 2.0 && sy <= tf.plot.y1 + 2.0) {
                            const keel::f64 fsPx = (ds.fontSize > 0.0 ? ds.fontSize : 10.0) * ptToPx;
                            keel::f64 lx = tf.plot.x1 - 5.0 * uiScale;
                            if (ds.halign == RenderHAlign::Left) lx = tf.plot.x0 + 5.0 * uiScale;
                            else if (ds.halign == RenderHAlign::Center) lx = 0.5 * (tf.plot.x0 + tf.plot.x1);
                            keel::f64 ly = sy - 4.0 * uiScale;
                            TextVAlign va = TextVAlign::Baseline;
                            if (ds.valign == RenderVAlign::Middle) { ly = sy; va = TextVAlign::Middle; }
                            else if (ds.valign == RenderVAlign::Bottom) { ly = sy + 4.0 * uiScale; va = TextVAlign::Top; }
                            else if (ly - fsPx < tf.plot.y0 + 1.0) { ly = sy + 4.0 * uiScale; va = TextVAlign::Top; }
                            addAlignedText(out, ds.constantLineLabel, lx, ly, fsPx, lblCol,
                                           ds.halign, va, false, ds.fontBold, ds.fontName, ds.fontItalic);
                        }
                    } else {
                        const keel::f64 sx = tf.X(val);
                        if (ds.lineStyle != RenderLineStyle::None)
                            addClippedSeg(out, sx, tf.plot.y0, sx, tf.plot.y1, tf.plot, clCol, lw, ds.lineStyle);
                        if (!ds.constantLineLabel.empty() && sx >= tf.plot.x0 - 2.0 && sx <= tf.plot.x1 + 2.0) {
                            const keel::f64 fsPx = (ds.fontSize > 0.0 ? ds.fontSize : 10.0) * ptToPx;
                            keel::f64 ly = tf.plot.y0 + 4.0 * uiScale;
                            TextVAlign va = TextVAlign::Top;
                            if (ds.valign == RenderVAlign::Middle) { ly = 0.5 * (tf.plot.y0 + tf.plot.y1); va = TextVAlign::Middle; }
                            else if (ds.valign == RenderVAlign::Bottom) { ly = tf.plot.y1 - 4.0 * uiScale; va = TextVAlign::Baseline; }
                            keel::f64 lx = sx + 4.0 * uiScale;
                            RenderHAlign ha = RenderHAlign::Left;
                            if (ds.halign == RenderHAlign::Left) { lx = sx - 4.0 * uiScale; ha = RenderHAlign::Right; }
                            else if (ds.halign == RenderHAlign::Center) { lx = sx; ha = RenderHAlign::Center; }
                            addAlignedText(out, ds.constantLineLabel, lx, ly, fsPx, lblCol,
                                           ha, va, false, ds.fontBold, ds.fontName, ds.fontItalic);
                        }
                    }
                }
                break;
            }
            keel::Array<keel::f64> px, py;
            auto flushRun = [&]() {
                if (ds.lineStyle != RenderLineStyle::None && px.size() >= 2)
                    addClippedLine(out, px, py, tf.plot, col, lw, ds.lineStyle);
                px.clear();
                py.clear();
            };
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 xv = xAt(k), yv = ds.y[k];
                if (validPoint(tf, rightY, xv, yv)) {
                    px.push_back(tf.X(xv));
                    py.push_back(tf.Ys(yv, rightY));
                } else {
                    flushRun();
                }
            }
            flushRun();
            if (!ds.marker.empty())
                emitMarkers(ds.marker);
            break;
        }
        case RenderChartKind::Stairs: {
            keel::Array<keel::f64> px, py;
            auto flushRun = [&]() {
                if (ds.lineStyle != RenderLineStyle::None && px.size() >= 2)
                    addClippedLine(out, px, py, tf.plot, col, lw, ds.lineStyle);
                px.clear();
                py.clear();
            };
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 xv = xAt(k), yv = ds.y[k];
                if (!validPoint(tf, rightY, xv, yv)) {
                    flushRun();
                    continue;
                }
                if (!px.empty()) {
                    px.push_back(tf.X(xv));
                    py.push_back(py.back());
                }
                px.push_back(tf.X(xv));
                py.push_back(tf.Ys(yv, rightY));
            }
            flushRun();
            if (!ds.marker.empty())
                emitMarkers(ds.marker);
            break;
        }
        case RenderChartKind::Stem: {
            const keel::f64 base = 0.0;
            if (!YRs.log && base >= YRs.lo && base <= YRs.hi) {
                for (keel::usize k = 0; k < n; ++k) {
                    const keel::f64 xv = xAt(k), yv = ds.y[k];
                    if (!validPoint(tf, rightY, xv, yv)) continue;
                    addClippedSeg(out, tf.X(xv), tf.Ys(base, rightY),
                                  tf.X(xv), tf.Ys(yv, rightY),
                                  tf.plot, col, lw, ds.lineStyle);
                }
            }
            emitMarkers(ds.marker.empty() ? keel::StringRef("o") : ds.marker.as_ref());
            break;
        }
        case RenderChartKind::Scatter: {
            const keel::StringRef mk = ds.marker.empty() ? keel::StringRef("o") : ds.marker.as_ref();
            keel::f64 cLo = ax.hasCLim ? ax.cLo : +keel::kInf;
            keel::f64 cHi = ax.hasCLim ? ax.cHi : -keel::kInf;
            if (!ax.hasCLim && ds.cdataCols == 1 && !ds.cdata.empty()) {
                for (keel::f64 cv : ds.cdata) {
                    if (keel::is_finite(cv)) {
                        cLo = keel::min(cLo, cv);
                        cHi = keel::max(cHi, cv);
                    }
                }
                if (!(cHi > cLo)) { cLo = 0.0; cHi = 1.0; }
            }
            const keel::f64 cSpan = (cHi > cLo) ? (cHi - cLo) : 1.0;
            const bool hasPerPointC = !ds.cdata.empty();

            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 xv = xAt(k), yv = ds.y[k];
                if (!validPoint(tf, rightY, xv, yv)) continue;
                const keel::f64 mx = tf.X(xv), my = tf.Ys(yv, rightY);
                if (!tf.markerInPlot(mx, my)) continue;
                const keel::f64 sz = (k < ds.sizes.size() && ds.sizes[k] > 0.0)
                                         ? keel::max(2.5, keel::sqrt(ds.sizes[k]) * ptToPx)
                                         : ms;

                RenderRgb ptCol = col;
                if (hasPerPointC) {
                    if (ds.cdataCols == 3 && (k * 3 + 2) < ds.cdata.size()) {
                        ptCol = rgbFromUnitTriplet(ds.cdata[k * 3], ds.cdata[k * 3 + 1], ds.cdata[k * 3 + 2]);
                    } else if (ds.cdataCols == 1 && k < ds.cdata.size() && keel::is_finite(ds.cdata[k])) {
                        ptCol = sampleColormap((ds.cdata[k] - cLo) / cSpan,
                                               ax.colormapName.as_ref(),
                                               ax.customColormap.as_ref());
                    }
                }

                const bool ptHasFill = ds.hasMarkerFaceColor || ds.markerFaceAuto || ds.markerFaceFlat;
                const RenderRgb ptFill = ds.hasMarkerFaceColor ? ds.markerFaceColor : ptCol;
                const RenderRgb ptEdge = ds.hasMarkerEdgeColor ? ds.markerEdgeColor : ptCol;
                const bool ptNoEdge = ds.markerEdgeNone || (ds.markerFaceFlat && !ds.hasMarkerEdgeColor);
                addMarker(out, mx, my, sz, ptEdge, mk, ptHasFill, ptFill, ptNoEdge, mkStrokeW);
            }
            break;
        }
        case RenderChartKind::Histogram: {
            RenderRgb face = ds.hasFaceColor ? ds.faceColor : RenderRgb(0x00, 0x72, 0xbd);
            if (ds.faceAlpha < 1.0) {
                const keel::f64 a = keel::min(1.0, keel::max(0.0, ds.faceAlpha));
                face = RenderRgb(keel::as<keel::u8>(keel::round_i64(a * face.r + (1.0 - a) * 255.0)),
                                 keel::as<keel::u8>(keel::round_i64(a * face.g + (1.0 - a) * 255.0)),
                                 keel::as<keel::u8>(keel::round_i64(a * face.b + (1.0 - a) * 255.0)));
            }
            keel::f64 bw = ds.binWidth;
            if (!(bw > 0.0) && n > 1)
                bw = keel::abs(xAt(1) - xAt(0));
            const keel::f64 yBase = tf.Ys(keel::min(keel::max(0.0, YRs.lo), YRs.hi), rightY);
            const RenderRgb edge = ds.hasEdgeColor ? ds.edgeColor : RenderRgb(0x21, 0x21, 0x21);
            const keel::f64 edgeW = keel::max(0.75, 0.65 * uiScale);
            for (keel::usize k = 0; k < n; ++k) {
                if (!keel::is_finite(ds.y[k]) || ds.y[k] == 0.0)
                    continue;
                const keel::f64 x0p = keel::max(tf.plot.x0, tf.X(xAt(k) - bw * 0.5));
                const keel::f64 x1p = keel::min(tf.plot.x1, tf.X(xAt(k) + bw * 0.5));
                const keel::f64 yTop = keel::max(tf.plot.y0, keel::min(tf.plot.y1, tf.Ys(ds.y[k], rightY)));
                const keel::f64 py0 = keel::min(yBase, yTop);
                const keel::f64 py1 = keel::max(yBase, yTop);
                if (x1p > x0p && py1 > py0) {
                    addRectPoly(out, x0p, py0, x1p, py1, face, true);
                    if (!ds.edgeNone)
                        addRectLine(out, x0p, py0, x1p, py1, edge, edgeW);
                }
            }
            break;
        }
        case RenderChartKind::Bar: {
            const keel::usize curBar = barIdx++;
            if (ds.barStacked && !barStackInit) {
                barPosStack.resize(maxBarN, ds.baseValue);
                barNegStack.resize(maxBarN, ds.baseValue);
                barStackInit = true;
            }
            const bool isGrouped = !ds.barStacked && totalBars > 1;
            const keel::f64 bwRatio = (keel::is_finite(ds.barWidth) && ds.barWidth > 0.0) ? ds.barWidth : 0.8;
            keel::f64 halfDataW = 0.5 * bwRatio * barDx;
            keel::f64 catOffset = 0.0;
            if (isGrouped) {
                const keel::f64 m = keel::as<keel::f64>(totalBars);
                const keel::f64 groupW = keel::min(0.8, m / (m + 1.5));
                const keel::f64 slotW = groupW / m;
                halfDataW = 0.5 * bwRatio * slotW * barDx;
                catOffset = (-0.5 * groupW + (keel::as<keel::f64>(curBar) + 0.5) * slotW) * barDx;
            }
            const RenderRgb face = ds.hasFaceColor ? ds.faceColor : col;
            const RenderRgb edge = ds.hasEdgeColor ? ds.edgeColor : RenderRgb(0x21, 0x21, 0x21);
            const keel::f64 edgeW = keel::max(0.75, 0.65 * uiScale);

            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 cat = xAt(k);
                const keel::f64 val = ds.y[k];
                if (!keel::is_finite(cat) || !keel::is_finite(val))
                    continue;
                keel::f64 v0 = ds.baseValue;
                keel::f64 v1 = val;
                if (ds.barStacked && k < barPosStack.size()) {
                    if (val >= 0.0) {
                        v0 = barPosStack[k];
                        v1 = v0 + val;
                        barPosStack[k] = v1;
                    } else {
                        v0 = barNegStack[k];
                        v1 = v0 + val;
                        barNegStack[k] = v1;
                    }
                }
                const keel::f64 cCenter = cat + catOffset;
                keel::f64 px0 = 0.0, px1 = 0.0, py0 = 0.0, py1 = 0.0;
                if (ds.barHorizontal) {
                    const keel::f64 xa = tf.X(v0), xb = tf.X(v1);
                    const keel::f64 ya = tf.Ys(cCenter - halfDataW, rightY);
                    const keel::f64 yb = tf.Ys(cCenter + halfDataW, rightY);
                    px0 = keel::max(tf.plot.x0, keel::min(xa, xb));
                    px1 = keel::min(tf.plot.x1, keel::max(xa, xb));
                    py0 = keel::max(tf.plot.y0, keel::min(ya, yb));
                    py1 = keel::min(tf.plot.y1, keel::max(ya, yb));
                } else {
                    const keel::f64 xa = tf.X(cCenter - halfDataW), xb = tf.X(cCenter + halfDataW);
                    const keel::f64 ya = tf.Ys(v0, rightY), yb = tf.Ys(v1, rightY);
                    px0 = keel::max(tf.plot.x0, keel::min(xa, xb));
                    px1 = keel::min(tf.plot.x1, keel::max(xa, xb));
                    py0 = keel::max(tf.plot.y0, keel::min(ya, yb));
                    py1 = keel::min(tf.plot.y1, keel::max(ya, yb));
                }
                if (px1 > px0 && py1 > py0) {
                    addRectPoly(out, px0, py0, px1, py1, face, true);
                    if (!ds.edgeNone) {
                        addRectLine(out, px0, py0, px1, py1, edge, edgeW);
                    }
                }
            }
            break;
        }
        case RenderChartKind::Quiver: {
            const keel::f64 qScale = computeQuiverScale(ds);
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 u = (k < ds.u.size() ? ds.u[k] : 0.0) * qScale;
                const keel::f64 v = (k < ds.v.size() ? ds.v[k] : 0.0) * qScale;
                const keel::f64 xv = xAt(k), yv = ds.y[k];
                if (!keel::is_finite(u) || !keel::is_finite(v)
                    || !validPoint(tf, rightY, xv, yv) || !validPoint(tf, rightY, xv + u, yv + v))
                    continue;
                const keel::f64 x0 = tf.X(xv), y0 = tf.Ys(yv, rightY);
                const keel::f64 x1 = tf.X(xv + u), y1 = tf.Ys(yv + v, rightY);
                addClippedSeg(out, x0, y0, x1, y1, tf.plot, col, lw);
                const keel::f64 dx = x1 - x0, dy = y1 - y0;
                const keel::f64 len = keel::hypot(dx, dy);
                if (len < 1e-9) continue;
                const keel::f64 hl = keel::min(len * 0.42, keel::max(2.5 * uiScale, len * 0.30));
                const keel::f64 ux = dx / len, uy = dy / len;
                const keel::f64 c1 = keel::cos(0.36), s1 = keel::sin(0.36);
                addClippedSeg(out, x1 - hl * (ux * c1 - uy * s1), y1 - hl * (uy * c1 + ux * s1),
                              x1, y1, tf.plot, col, lw);
                addClippedSeg(out, x1 - hl * (ux * c1 + uy * s1), y1 - hl * (uy * c1 - ux * s1),
                              x1, y1, tf.plot, col, lw);
            }
            break;
        }
        case RenderChartKind::Polygon: {
            const RenderRgb face = ds.hasFaceColor ? ds.faceColor : col;
            const RenderRgb edge = ds.hasEdgeColor ? ds.edgeColor : RenderRgb(0x21, 0x21, 0x21);
            const keel::f64 edgeW = keel::max(0.75, 0.65 * uiScale);
            keel::Array<keel::f64> px, py;
            auto flushRing = [&]() {
                if (px.size() >= 3) {
                    addPoly(out, px, py, face, true);
                    if (!ds.edgeNone && ds.lineStyle != RenderLineStyle::None) {
                        keel::Array<keel::f64> ex = px.clone(), ey = py.clone();
                        ex.push_back(px[0]);
                        ey.push_back(py[0]);
                        addClippedLine(out, ex, ey, tf.plot, edge, edgeW, ds.lineStyle);
                    }
                }
                px.clear();
                py.clear();
            };
            for (keel::usize k = 0; k < n; ++k) {
                if (validPoint(tf, rightY, xAt(k), ds.y[k])) {
                    px.push_back(tf.X(xAt(k)));
                    py.push_back(tf.Ys(ds.y[k], rightY));
                } else {
                    flushRing();
                }
            }
            flushRing();
            break;
        }
        case RenderChartKind::Area: {
            if (!areaStackInit) {
                areaPosStack.resize(maxAreaN, ds.baseValue);
                areaNegStack.resize(maxAreaN, ds.baseValue);
                areaStackInit = true;
            }
            const RenderRgb face = ds.hasFaceColor ? ds.faceColor : col;
            const RenderRgb edge = ds.hasEdgeColor ? ds.edgeColor : RenderRgb(0x21, 0x21, 0x21);
            const keel::f64 edgeW = keel::max(0.75, 0.65 * uiScale);

            keel::Array<keel::f64> topX, topY, botX, botY;
            topX.reserve(n); topY.reserve(n);
            botX.reserve(n); botY.reserve(n);
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 xv = xAt(k), yv = ds.y[k];
                if (!keel::is_finite(xv) || !keel::is_finite(yv))
                    continue;
                keel::f64 bVal = ds.baseValue;
                keel::f64 tVal = yv;
                if (k < areaPosStack.size()) {
                    if (yv >= 0.0) {
                        bVal = areaPosStack[k];
                        tVal = bVal + yv;
                        areaPosStack[k] = tVal;
                    } else {
                        bVal = areaNegStack[k];
                        tVal = bVal + yv;
                        areaNegStack[k] = tVal;
                    }
                }
                if (!validPoint(tf, rightY, xv, bVal) || !validPoint(tf, rightY, xv, tVal))
                    continue;
                const keel::f64 sx = keel::clamp(tf.X(xv), tf.plot.x0, tf.plot.x1);
                const keel::f64 syTop = keel::clamp(tf.Ys(tVal, rightY), tf.plot.y0, tf.plot.y1);
                const keel::f64 syBot = keel::clamp(tf.Ys(bVal, rightY), tf.plot.y0, tf.plot.y1);
                topX.push_back(sx); topY.push_back(syTop);
                botX.push_back(sx); botY.push_back(syBot);
            }
            if (topX.size() >= 2) {
                keel::Array<keel::f64> px, py;
                px.reserve(topX.size() * 2 + 1);
                py.reserve(topY.size() * 2 + 1);
                for (keel::usize k = 0; k < topX.size(); ++k) {
                    px.push_back(topX[k]);
                    py.push_back(topY[k]);
                }
                for (keel::usize k = botX.size(); k-- > 0;) {
                    px.push_back(botX[k]);
                    py.push_back(botY[k]);
                }
                addPoly(out, px, py, face, true);
                if (!ds.edgeNone && ds.lineStyle != RenderLineStyle::None) {
                    px.push_back(px[0]);
                    py.push_back(py[0]);
                    addLine(out, px, py, edge, edgeW, ds.lineStyle);
                }
            }
            break;
        }
        case RenderChartKind::ErrorBar: {
            // Connecting curve (if LineStyle ~= 'none')
            if (ds.lineStyle != RenderLineStyle::None) {
                keel::Array<keel::f64> px, py;
                auto flushRun = [&]() {
                    if (px.size() >= 2)
                        addClippedLine(out, px, py, tf.plot, col, lw, ds.lineStyle);
                    px.clear();
                    py.clear();
                };
                for (keel::usize k = 0; k < n; ++k) {
                    const keel::f64 xv = xAt(k), yv = ds.y[k];
                    if (validPoint(tf, rightY, xv, yv)) {
                        px.push_back(tf.X(xv));
                        py.push_back(tf.Ys(yv, rightY));
                    } else {
                        flushRun();
                    }
                }
                flushRun();
            }
            const keel::f64 cap = 4.0 * uiScale;
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 xv = xAt(k), yv = ds.y[k];
                const keel::f64 loV = yv - (k < ds.eNeg.size() ? ds.eNeg[k] : 0.0);
                const keel::f64 hiV = yv + (k < ds.ePos.size() ? ds.ePos[k] : 0.0);
                if (!validPoint(tf, rightY, xv, loV) || !validPoint(tf, rightY, xv, hiV))
                    continue;
                const keel::f64 pxk = tf.X(xv);
                const keel::f64 yLoP = tf.Ys(loV, rightY);
                const keel::f64 yHiP = tf.Ys(hiV, rightY);
                addClippedSeg(out, pxk, yLoP, pxk, yHiP, tf.plot, col, lw);
                addClippedSeg(out, pxk - cap, yLoP, pxk + cap, yLoP, tf.plot, col, lw);
                addClippedSeg(out, pxk - cap, yHiP, pxk + cap, yHiP, tf.plot, col, lw);
            }
            if (!ds.marker.empty())
                emitMarkers(ds.marker);
            break;
        }
        default:
            break;
        }
    }
}


} // namespace numkit::figrender::detail
