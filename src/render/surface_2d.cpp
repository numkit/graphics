// src/render/surface_2d.cpp
// Watertight top-down 2D surface triangle rasterizer with boundary edge antialiasing.
#include "render/render_internal.hpp"

#include <keel/array.h>
#include <keel/math.h>

namespace numkit::figrender::detail {

namespace {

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

} // namespace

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

} // namespace numkit::figrender::detail
