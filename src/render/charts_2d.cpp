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
