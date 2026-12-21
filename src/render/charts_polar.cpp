// src/render/charts_polar.cpp
// Polar axes renderer (grid, ticks, line/bar/scatter/text series, title, legend).
#include "render/render_internal.hpp"

#include <keel/array.h>
#include <keel/math.h>

namespace numkit::figrender::detail {

void renderPolarAxes(const RenderAxes &ax, const Rect &plot,
                     keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out,
                     bool darkSurface)
{
    const RenderRgb axisCol = axisColFor(darkSurface);
    const RenderRgb textCol = textColFor(darkSurface);
    const RenderRgb gridCol = majorGridColFor(ax, darkSurface);
    keel::f64 rlo = 0.0, rhi = 0.0;
    for (const auto &ds : ax.datasets) {
        if (!ds.visible || ds.kind == RenderChartKind::Text)
            continue;
        for (keel::f64 rv : ds.y) {
            if (keel::is_finite(rv))
                rhi = keel::max(rhi, rv);
        }
    }
    if (ax.hasRLim) {
        rlo = ax.rLo;
        rhi = ax.rHi;
    }
    if (!(rhi > rlo))
        rhi = rlo + 1.0;

    const keel::f64 cx = (plot.x0 + plot.x1) * 0.5;
    const keel::f64 cy = (plot.y0 + plot.y1) * 0.5;
    // Polar circle inscribes the full inner Axes.Position rectangle.
    const keel::f64 R = 0.5 * keel::min(plot.x1 - plot.x0, plot.y1 - plot.y0);
    const keel::f64 theta0 = ax.thetaZeroLocation == "top"    ?  keel::kPi * 0.5
                           : ax.thetaZeroLocation == "left"   ?  keel::kPi
                           : ax.thetaZeroLocation == "bottom" ? -keel::kPi * 0.5
                                                              :  0.0;
    auto polarPt = [&](keel::f64 theta, keel::f64 rho, keel::f64 &px, keel::f64 &py) {
        const keel::f64 rn = ax.rReverse
            ? (keel::max(0.0, (rhi - rho) / (rhi - rlo)) * R)
            : (keel::max(0.0, (rho - rlo) / (rhi - rlo)) * R);
        const keel::f64 ang = theta0 + (ax.thetaClockwise ? -theta : theta);
        px = cx + rn * keel::cos(ang);
        py = cy - rn * keel::sin(ang);
    };

    const keel::f64 baseFS = ax.fontSize > 0.0 ? ax.fontSize : 10.0;
    const keel::f64 tickFS = baseFS * 0.9 * ptToPx;
    const keel::f64 gridW = keel::max(1.0, 0.85 * uiScale);
    const keel::f64 rimW = keel::max(1.0, 0.85 * uiScale);

    if (ax.axisVisible) {
        keel::Array<keel::f64> ox, oy;
        ox.reserve(97);
        oy.reserve(97);
        for (keel::i32 k = 0; k <= 96; ++k) {
            const keel::f64 a = keel::kTau * keel::as<keel::f64>(k) / 96.0;
            ox.push_back(cx + R * keel::cos(a));
            oy.push_back(cy - R * keel::sin(a));
        }
        if (darkSurface) {
            addPoly(out, ox, oy, plotBoxBgFor(true), true);
        }

        const keel::Array<keel::f64> rticks = !ax.rTicks.empty() ? ax.rTicks.clone() : niceTicks(rlo, rhi, 4);
        if (ax.rGrid) {
            for (keel::f64 rv : rticks) {
                if (rv <= rlo || rv >= rhi - 1e-9)
                    continue;
                const keel::f64 rn = (ax.rReverse ? ((rhi - rv) / (rhi - rlo)) : ((rv - rlo) / (rhi - rlo))) * R;
                keel::Array<keel::f64> rx, ry;
                rx.reserve(97);
                ry.reserve(97);
                for (keel::i32 k = 0; k <= 96; ++k) {
                    const keel::f64 a = keel::kTau * keel::as<keel::f64>(k) / 96.0;
                    rx.push_back(cx + rn * keel::cos(a));
                    ry.push_back(cy - rn * keel::sin(a));
                }
                addLine(out, rx, ry, gridCol, gridW, ax.gridLineStyle);
            }
        }

        addLine(out, ox, oy, darkSurface ? axisCol : gridCol, rimW);

        keel::Array<keel::f64> tticks;
        if (!ax.thetaTicks.empty()) {
            tticks = ax.thetaTicks.clone();
        } else {
            for (keel::i32 d = 0; d < 360; d += 30)
                tticks.push_back(keel::as<keel::f64>(d));
        }
        const keel::f64 labelR = R + 10.0 * uiScale;
        for (keel::usize k = 0; k < tticks.size(); ++k) {
            const keel::f64 deg = tticks[k];
            const keel::f64 rad = deg * (keel::kPi / 180.0);
            const keel::f64 screenAng = theta0 + (ax.thetaClockwise ? -rad : rad);
            const keel::f64 dx = keel::cos(screenAng);
            const keel::f64 dy = -keel::sin(screenAng);
            if (ax.thetaGrid) {
                addSeg(out, cx, cy, cx + R * dx, cy + R * dy, gridCol, gridW, ax.gridLineStyle);
            }

            const keel::f64 lx = cx + labelR * dx;
            const keel::f64 ly = cy + labelR * dy;
            const RenderHAlign ha = (dx > 0.2) ? RenderHAlign::Left
                                  : (dx < -0.2) ? RenderHAlign::Right : RenderHAlign::Center;
            const TextVAlign va = (dy > 0.2) ? TextVAlign::Top
                                : (dy < -0.2) ? TextVAlign::Baseline : TextVAlign::Middle;
            const keel::String lab = (k < ax.thetaTickLabels.size())
                                         ? ax.thetaTickLabels[k].clone()
                                         : keel::format("{}\xC2\xB0", tickLabel(deg));
            addAlignedText(out, lab, lx, ly, tickFS, textCol, ha, va, false,
                           ax.fontBold, ax.fontName, ax.fontItalic);
        }

        // Draw R-tick labels along 80 deg screen angle (10 deg right of top) by default,
        // or at the user-configured RAxisLocation angle when explicitly specified.
        const keel::f64 rScreenAng = ax.hasRAxisLocation
                                         ? (theta0 + (ax.thetaClockwise ? -1.0 : 1.0)
                                                         * (ax.rAxisLocationDeg * keel::kPi / 180.0))
                                         : (80.0 * keel::kPi / 180.0);
        for (keel::f64 rv : rticks) {
            if (rv <= rlo || rv > rhi + 1e-9)
                continue;
            const keel::f64 rn = (ax.rReverse ? ((rhi - rv) / (rhi - rlo)) : ((rv - rlo) / (rhi - rlo))) * R;
            const keel::f64 lx = cx + rn * keel::cos(rScreenAng);
            const keel::f64 ly = cy - rn * keel::sin(rScreenAng);
            addAlignedText(out, tickLabel(rv), lx, ly, tickFS, textCol,
                           RenderHAlign::Center, TextVAlign::Middle, false,
                           ax.fontBold, ax.fontName, ax.fontItalic);
        }
    }

    keel::usize pIdx = 0;
    for (const auto &ds : ax.datasets) {
        if (!ds.visible)
            continue;
        const keel::usize n = keel::min(ds.x.size(), ds.y.size());
        if (n == 0)
            continue;
        if (ds.kind == RenderChartKind::Text) {
            if (keel::is_finite(ds.x[0]) && keel::is_finite(ds.y[0])) {
                keel::f64 px = 0.0, py = 0.0;
                polarPt(ds.x[0], ds.y[0], px, py);
                renderTextDatasetAtScreenPt(ax, ds, px, py, Rect{cx - R, cy - R, cx + R, cy + R}, ptToPx, out);
            }
            continue;
        }
        const RenderRgb col = ds.hasColor ? ds.color : seriesPalette()[pIdx % seriesPalette().size()];
        ++pIdx;
        const keel::f64 lwPts = ds.lineWidth > 0.0 ? ds.lineWidth : 1.2;
        const keel::f64 lw = keel::max(0.75, lwPts * ptToPx);
        const keel::f64 ms = (ds.markerSize > 0.0 ? ds.markerSize : 6.0) * ptToPx;
        const RenderRgb mkEdge = ds.hasMarkerEdgeColor ? ds.markerEdgeColor : col;
        const bool mkHasFill = ds.hasMarkerFaceColor || ds.markerFaceAuto;
        const RenderRgb mkFill = ds.hasMarkerFaceColor ? ds.markerFaceColor : col;

        if (ds.kind == RenderChartKind::Bar) {
            const keel::f64 bw = n > 1 ? keel::abs(ds.x[1] - ds.x[0])
                                       : (keel::kTau / keel::as<keel::f64>(keel::max<keel::usize>(1, n)));
            for (keel::usize k = 0; k < n; ++k) {
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]) || ds.y[k] <= rlo)
                    continue;
                keel::Array<keel::f64> wx, wy;
                wx.push_back(cx);
                wy.push_back(cy);
                for (keel::i32 s = 0; s <= 6; ++s) {
                    const keel::f64 th = ds.x[k] - bw * 0.45 + (bw * 0.9 * keel::as<keel::f64>(s)) / 6.0;
                    keel::f64 px = 0.0, py = 0.0;
                    polarPt(th, ds.y[k], px, py);
                    wx.push_back(px);
                    wy.push_back(py);
                }
                addPoly(out, wx, wy, col, true);
            }
        } else if (ds.kind == RenderChartKind::Scatter) {
            for (keel::usize k = 0; k < n; ++k) {
                if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]))
                    continue;
                keel::f64 px = 0.0, py = 0.0;
                polarPt(ds.x[k], ds.y[k], px, py);
                addMarker(out, px, py, ms, mkEdge,
                          ds.marker.empty() ? keel::StringRef("o") : ds.marker.as_ref(),
                          mkHasFill, mkFill, ds.markerEdgeNone, lw);
            }
        } else {
            keel::Array<keel::f64> px, py;
            for (keel::usize k = 0; k < n; ++k) {
                if (keel::is_finite(ds.x[k]) && keel::is_finite(ds.y[k])) {
                    keel::f64 xk = 0.0, yk = 0.0;
                    polarPt(ds.x[k], ds.y[k], xk, yk);
                    px.push_back(xk);
                    py.push_back(yk);
                } else {
                    if (px.size() >= 2)
                        addLine(out, px, py, col, lw, ds.lineStyle);
                    px.clear();
                    py.clear();
                }
            }
            if (px.size() >= 2)
                addLine(out, px, py, col, lw, ds.lineStyle);
            if (!ds.marker.empty()) {
                for (keel::usize k = 0; k < n; ++k) {
                    if (!keel::is_finite(ds.x[k]) || !keel::is_finite(ds.y[k]))
                        continue;
                    keel::f64 xk = 0.0, yk = 0.0;
                    polarPt(ds.x[k], ds.y[k], xk, yk);
                    addMarker(out, xk, yk, ms, mkEdge, ds.marker, mkHasFill, mkFill,
                              ds.markerEdgeNone, lw);
                }
            }
        }
    }

    const Rect circleBox{cx - R, cy - R, cx + R, cy + R};
    const keel::f64 titleAnchorTop = keel::max(18.0 * uiScale, cy - R - 20.0 * uiScale);
    renderTitleAndSubtitle(ax, Rect{cx - R, titleAnchorTop, cx + R, cy + R}, uiScale, ptToPx, out, darkSurface);
    renderLegend(ax, circleBox, uiScale, ptToPx, out, darkSurface);
}

} // namespace numkit::figrender::detail
