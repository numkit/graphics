// src/graphics/render/render_axes_display.cpp
#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/math.h>
#include <keel/number.h>
#include <keel/utf8.h>
#include <keel/array.h>

namespace numkit::figrender::detail {

void computeAxesBounds(const RenderAxes &ax, PlotTransform &tf, bool &has3dOut)
{
    keel::f64 xlo = +keel::kInf, xhi = -keel::kInf;
    keel::f64 ylo = +keel::kInf, yhi = -keel::kInf;
    keel::f64 y2lo = +keel::kInf, y2hi = -keel::kInf;
    keel::i32 imgCount = 0, seriesCount = 0;
    has3dOut = false;

    for (const auto &ds : ax.datasets) {
        if (!ds.visible) continue;
        if (is3dDataset(ax, ds)) { has3dOut = true; continue; }
        if (ds.kind == RenderChartKind::ImageIndexed || ds.kind == RenderChartKind::ImageRgb) {
            ++imgCount;
            keel::f64 e0 = 0.0, e1 = 1.0, pd = 0.5;
            imageEdges(ds.x.as_ref(), ds.imageCols ? ds.imageCols : 1, e0, e1, pd);
            xlo = keel::min(xlo, e0 - pd); xhi = keel::max(xhi, e1 + pd);
            imageEdges(ds.y.as_ref(), ds.imageRows ? ds.imageRows : 1, e0, e1, pd);
            ylo = keel::min(ylo, e0 - pd); yhi = keel::max(yhi, e1 + pd);
            continue;
        }
        if (is2dFlatSurface(ax, ds)) {
            ++imgCount;
            if (!ds.x.empty()) {
                keel::f64 a = 0.0, b = 0.0;
                dataRange(ds.x.as_ref(), a, b);
                if (keel::is_finite(a) && keel::is_finite(b)) {
                    xlo = keel::min(xlo, a); xhi = keel::max(xhi, b);
                }
            } else if (ds.zCols > 0) {
                xlo = keel::min(xlo, 1.0); xhi = keel::max(xhi, keel::as<keel::f64>(ds.zCols));
            }
            if (!ds.y.empty()) {
                keel::f64 a = 0.0, b = 0.0;
                dataRange(ds.y.as_ref(), a, b);
                if (keel::is_finite(a) && keel::is_finite(b)) {
                    ylo = keel::min(ylo, a); yhi = keel::max(yhi, b);
                }
            } else if (ds.zRows > 0) {
                ylo = keel::min(ylo, 1.0); yhi = keel::max(yhi, keel::as<keel::f64>(ds.zRows));
            }
            continue;
        }
        if (ds.kind == RenderChartKind::Text) continue;
        if (ds.isConstantLine) {
            const bool isRightY = ax.yyEnabled && ds.rightYAxis;
            keel::f64 &curYlo = isRightY ? y2lo : ylo;
            keel::f64 &curYhi = isRightY ? y2hi : yhi;
            if (ds.constantLineY && !ds.y.empty() && keel::is_finite(ds.y[0])) {
                curYlo = keel::min(curYlo, ds.y[0]);
                curYhi = keel::max(curYhi, ds.y[0]);
            } else if (!ds.constantLineY && !ds.x.empty() && keel::is_finite(ds.x[0])) {
                xlo = keel::min(xlo, ds.x[0]);
                xhi = keel::max(xhi, ds.x[0]);
            }
            continue;
        }
        ++seriesCount;

        if (ds.kind == RenderChartKind::Bar && ds.barHorizontal) {
            // Horizontal barh: XData holds categories (Y axis), YData holds values (X axis).
            if (!ds.y.empty()) {
                keel::f64 a = 0.0, b = 0.0;
                dataRange(ds.y.as_ref(), a, b);
                xlo = keel::min(xlo, keel::min(a, ds.baseValue));
                xhi = keel::max(xhi, keel::max(b, ds.baseValue));
            }
            if (!ds.x.empty()) {
                keel::f64 a = 0.0, b = 0.0;
                dataRange(ds.x.as_ref(), a, b);
                const bool isRightY = ax.yyEnabled && ds.rightYAxis;
                keel::f64 &curYlo = isRightY ? y2lo : ylo;
                keel::f64 &curYhi = isRightY ? y2hi : yhi;
                curYlo = keel::min(curYlo, a - 0.5);
                curYhi = keel::max(curYhi, b + 0.5);
            }
            continue;
        }

        if (!ds.x.empty()) {
            keel::f64 a = 0.0, b = 0.0;
            dataRange(ds.x.as_ref(), a, b);
            xlo = keel::min(xlo, a); xhi = keel::max(xhi, b);
        } else if (ds.kind == RenderChartKind::Contour && ds.zCols > 0) {
            xlo = keel::min(xlo, 1.0); xhi = keel::max(xhi, keel::as<keel::f64>(ds.zCols));
        } else if (!ds.y.empty()) {
            xlo = keel::min(xlo, 1.0); xhi = keel::max(xhi, keel::as<keel::f64>(ds.y.size()));
        }

        const bool isRightY = ax.yyEnabled && ds.rightYAxis;
        keel::f64 &curYlo = isRightY ? y2lo : ylo;
        keel::f64 &curYhi = isRightY ? y2hi : yhi;
        if (!ds.y.empty()) {
            keel::f64 a = 0.0, b = 0.0;
            dataRange(ds.y.as_ref(), a, b);
            curYlo = keel::min(curYlo, a); curYhi = keel::max(curYhi, b);
        } else if (ds.kind == RenderChartKind::Contour && ds.zRows > 0) {
            curYlo = keel::min(curYlo, 1.0); curYhi = keel::max(curYhi, keel::as<keel::f64>(ds.zRows));
        }
        if (ds.kind == RenderChartKind::Quiver) {
            const keel::f64 qScale = computeQuiverScale(ds);
            const keel::usize nq = keel::min(ds.x.size(), ds.y.size());
            for (keel::usize k = 0; k < nq && k < ds.u.size(); ++k) {
                const keel::f64 tx = ds.x[k] + ds.u[k] * qScale;
                if (keel::is_finite(tx)) { xlo = keel::min(xlo, tx); xhi = keel::max(xhi, tx); }
            }
            for (keel::usize k = 0; k < nq && k < ds.v.size(); ++k) {
                const keel::f64 ty = ds.y[k] + ds.v[k] * qScale;
                if (keel::is_finite(ty)) { curYlo = keel::min(curYlo, ty); curYhi = keel::max(curYhi, ty); }
            }
        }
        if (ds.kind == RenderChartKind::ErrorBar) {
            for (keel::usize k = 0; k < ds.eNeg.size() && k < ds.y.size(); ++k)
                curYlo = keel::min(curYlo, ds.y[k] - ds.eNeg[k]);
            for (keel::usize k = 0; k < ds.ePos.size() && k < ds.y.size(); ++k)
                curYhi = keel::max(curYhi, ds.y[k] + ds.ePos[k]);
        }
        if (ds.kind == RenderChartKind::Stem) {
            curYlo = keel::min(curYlo, ds.baseValue); curYhi = keel::max(curYhi, ds.baseValue);
        }
    }

    if (!(xhi > xlo))  { xlo = 0.0; xhi = 1.0; }
    if (!(yhi > ylo))  { const keel::f64 m = keel::is_finite(ylo)  ? ylo  : 0.5; ylo  = m - 0.5; yhi  = m + 0.5; }
    if (!(y2hi > y2lo)){ const keel::f64 m = keel::is_finite(y2lo) ? y2lo : 0.5; y2lo = m - 0.5; y2hi = m + 0.5; }
    if (ax.hasXLim)  { xlo = ax.xLo;   xhi = ax.xHi; }
    if (ax.hasYLim)  { ylo = ax.yLo;   yhi = ax.yHi; }
    if (ax.hasY2Lim) { y2lo = ax.y2Lo; y2hi = ax.y2Hi; }

    auto padAuto = [](keel::f64 &lo, keel::f64 &hi, bool explicitLim) {
        if (explicitLim) return;
        const keel::f64 d = (hi - lo) * 0.05;
        lo -= d; hi += d;
    };
    if (!(imgCount > 0 && seriesCount == 0)) {
        padAuto(xlo, xhi, ax.hasXLim);
        padAuto(ylo, yhi, ax.hasYLim);
        padAuto(y2lo, y2hi, ax.hasY2Lim);
    }
    if (ax.xLog)  { xlo  = keel::max(xlo,  1e-12); if (!(xhi  > xlo))  xhi  = xlo  * 100.0; }
    if (ax.yLog)  { ylo  = keel::max(ylo,  1e-12); if (!(yhi  > ylo))  yhi  = ylo  * 100.0; }
    if (ax.y2Log) { y2lo = keel::max(y2lo, 1e-12); if (!(y2hi > y2lo)) y2hi = y2lo * 100.0; }

    tf.xr  = AxisRange{xlo, xhi, ax.xLog};
    tf.yr  = AxisRange{ylo, yhi, ax.yLog};
    tf.yr2 = AxisRange{y2lo, y2hi, ax.y2Log};
}

void renderCartesianAxes(const RenderAxes &ax, Rect box, bool directPlotRect,
                         keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out,
                         bool darkSurface)
{
    keel::String cbSide = ax.colorbarLocation.clone();
    cbSide.to_ascii_lower_in_place();
    if (cbSide.size() > 7 && cbSide.substr(cbSide.size() - 7) == "outside")
        cbSide = keel::String::from(cbSide.substr(0, cbSide.size() - 7));
    if (cbSide.empty() || cbSide == "best")
        cbSide = ax.colorbarLocation.empty() ? keel::String{} : keel::String::from("east");

    Rect plot = box;
    if (directPlotRect) {
        if (!ax.subtitle.empty() && plot.y0 < 45.0 * uiScale) {
            plot.y0 += 8.0 * uiScale;
        } else if (ax.title.find('\n') != keel::kInvalidIndex && plot.y0 < 45.0 * uiScale) {
            plot.y0 += 6.4 * uiScale;
        }
    } else {
        keel::f64 ml = 64.0, mr = 14.0, mt = 20.0, mb = 48.0;
        if (!ax.title.empty()) mt += 18.0;
        if (!ax.subtitle.empty()) mt += 14.0;
        if (!cbSide.empty() && cbSide != "none") {
            if (cbSide == "east")       mr += 48.0;
            else if (cbSide == "west")  ml += 48.0;
            else if (cbSide == "south") mb += 48.0;
            else if (cbSide == "north") mt += 34.0;
        }
        if (ax.yyEnabled) mr += 48.0;
        plot = Rect{box.x0 + ml, box.y0 + mt, box.x1 - mr, box.y1 - mb};
        if (!ax.axisVisible) {
            plot = Rect{box.x0 + 4.0, box.y0 + 4.0, box.x1 - 4.0, box.y1 - 4.0};
            if (!ax.title.empty()) plot.y0 += 18.0;
        }
    }

    if (ax.polar) {
        renderPolarAxes(ax, plot, uiScale, ptToPx, out, darkSurface);
        return;
    }

    PlotTransform tf;
    tf.plot = plot;
    bool has3d = false;
    computeAxesBounds(ax, tf, has3d);

    auto shrinkPlotToAspect = [&](keel::f64 targetAspect) {
        const keel::f64 curW = tf.plot.x1 - tf.plot.x0;
        const keel::f64 curH = tf.plot.y1 - tf.plot.y0;
        if (!(targetAspect > 0.0) || !(curW > 0.0) || !(curH > 0.0))
            return;
        const keel::f64 pxAspect = curW / curH;
        if (pxAspect > targetAspect) {
            const keel::f64 w = curH * targetAspect;
            const keel::f64 cx = (tf.plot.x0 + tf.plot.x1) * 0.5;
            tf.plot.x0 = cx - w * 0.5; tf.plot.x1 = cx + w * 0.5;
        } else {
            const keel::f64 h = curW / targetAspect;
            const keel::f64 cy = (tf.plot.y0 + tf.plot.y1) * 0.5;
            tf.plot.y0 = cy - h * 0.5; tf.plot.y1 = cy + h * 0.5;
        }
    };

    if (ax.hasPlotBoxAspectRatio && ax.plotBoxAspectX > 0.0 && ax.plotBoxAspectY > 0.0) {
        shrinkPlotToAspect(ax.plotBoxAspectX / ax.plotBoxAspectY);
    } else if (ax.hasDataAspectRatio && ax.dataAspectX > 0.0 && ax.dataAspectY > 0.0
               && !tf.xr.log && !tf.yr.log) {
        const keel::f64 darRatio = ax.dataAspectX / ax.dataAspectY;
        const keel::f64 curW = tf.plot.x1 - tf.plot.x0;
        const keel::f64 curH = tf.plot.y1 - tf.plot.y0;
        const keel::f64 dx = tf.xr.hi - tf.xr.lo;
        const keel::f64 dy = tf.yr.hi - tf.yr.lo;
        if (curW > 0.0 && curH > 0.0 && dx > 0.0 && dy > 0.0) {
            if (ax.dataAspectExpandLimits) {
                const keel::f64 targetDataAspect = darRatio * (curW / curH);
                const keel::f64 curDataAspect = dx / dy;
                if (curDataAspect < targetDataAspect * (1.0 - 1e-6)) {
                    const keel::f64 cx = 0.5 * (tf.xr.lo + tf.xr.hi);
                    const keel::f64 half = 0.5 * dy * targetDataAspect;
                    tf.xr.lo = cx - half;
                    tf.xr.hi = cx + half;
                } else if (curDataAspect > targetDataAspect * (1.0 + 1e-6)) {
                    const keel::f64 cy = 0.5 * (tf.yr.lo + tf.yr.hi);
                    const keel::f64 half = 0.5 * dx / targetDataAspect;
                    tf.yr.lo = cy - half;
                    tf.yr.hi = cy + half;
                }
            } else {
                shrinkPlotToAspect((dx / dy) / darRatio);
            }
        }
    }

    tf.px0 = tf.plot.x0; tf.px1 = tf.plot.x1;
    tf.py0 = tf.plot.y1; tf.py1 = tf.plot.y0;
    if (ax.xReverse) keel::swap(tf.px0, tf.px1);
    if (ax.yReverse) keel::swap(tf.py0, tf.py1);

    const keel::f64 rawFsScale = keel::max(0.6, (ax.fontSize > 0.0 ? ax.fontSize : 10.0) / 10.0);
    const keel::f64 xFsScale = 1.0 + 0.95 * (rawFsScale - 1.0);
    const keel::f64 yFsScale = 1.0 + 0.35 * (rawFsScale - 1.0);
    const bool isMonoAx = ax.fontName.equals_ignore_ascii_case("courier")
                          || ax.fontName.equals_ignore_ascii_case("courier new")
                          || ax.fontName.equals_ignore_ascii_case("fixedwidth")
                          || ax.fontName.equals_ignore_ascii_case("monospace");
    const keel::f64 plotWPt = (tf.plot.x1 - tf.plot.x0) / (keel::max(uiScale, 1e-6) * xFsScale * (isMonoAx ? 1.18 : 1.0));
    const keel::f64 plotHPt = (tf.plot.y1 - tf.plot.y0) / (keel::max(uiScale, 1e-6) * yFsScale);
    const keel::Array<keel::f64> tx = !ax.xTicks.empty()
                                          ? ax.xTicks.clone()
                                          : (tf.xr.log ? logTicks(tf.xr.lo, tf.xr.hi)
                                                       : niceTicksForAxis(tf.xr.lo, tf.xr.hi, plotWPt, true));
    const keel::Array<keel::f64> ty = !ax.yTicks.empty()
                                          ? ax.yTicks.clone()
                                          : (tf.yr.log ? logTicks(tf.yr.lo, tf.yr.hi)
                                                       : niceTicksForAxis(tf.yr.lo, tf.yr.hi, plotHPt, false));
    if (!has3d) {
        if (darkSurface && ax.axisVisible) {
            addRectPoly(out, tf.plot.x0, tf.plot.y0, tf.plot.x1, tf.plot.y1, plotBoxBgFor(true), true);
        }
        renderAxesGrid(ax, tf, tx.as_ref(), ty.as_ref(), uiScale, out, darkSurface);
    }

    // Images under lines
    for (const auto &ds : ax.datasets) {
        if (!ds.visible || (ds.kind != RenderChartKind::ImageIndexed && ds.kind != RenderChartKind::ImageRgb))
            continue;
        const keel::usize cols = ds.imageCols ? ds.imageCols : 1;
        const keel::usize rows = ds.imageRows ? ds.imageRows : 1;
        keel::f64 xe0 = 0.0, xe1 = 1.0, ye0 = 0.0, ye1 = 1.0, pd = 0.5;
        imageEdges(ds.x.as_ref(), cols, xe0, xe1, pd);
        imageEdges(ds.y.as_ref(), rows, ye0, ye1, pd);

        Cmd c;
        c.kind = Cmd::Kind::Image;
        c.img = ds.imagePixels.clone();
        c.imgW = keel::as<keel::i32>(cols);
        c.imgH = keel::as<keel::i32>(rows);
        if (ds.kind == RenderChartKind::ImageRgb) {
            c.rgbDirect = true;
        } else {
            c.qLo = ds.cmin; c.qHi = ds.cmax;
            c.climLo = ax.hasCLim ? ax.cLo : ds.cmin;
            c.climHi = ax.hasCLim ? ax.cHi : ds.cmax;
            c.cmap = ax.colormapName.empty() ? keel::String::from("parula") : ax.colormapName.clone();
            c.customCmap = ax.customColormap.clone();
        }
        c.xs.push_back(tf.X(xe0)); c.xs.push_back(tf.X(xe1));
        c.ys.push_back(tf.Y(ye0)); c.ys.push_back(tf.Y(ye1));
        out.push_back(keel::move(c));
    }

    if (has3d)
        render3dContent(ax, tf.plot, uiScale, ptToPx, out, darkSurface);
    render2dSeries(ax, tf, uiScale, ptToPx, out, darkSurface);

    if (!has3d) {
        for (const auto &ds : ax.datasets) {
            if (!ds.visible || ds.kind != RenderChartKind::Text)
                continue;
            renderTextDataset(ax, ds, tf, ptToPx, out);
        }
    }

    renderAxesChrome(ax, tf, tx.as_ref(), ty.as_ref(), has3d, uiScale, ptToPx, out, darkSurface);
    keel::f64 rightXTickOverhangPx = 0.0;
    if (ax.axisVisible && !has3d && !tx.empty()) {
        const keel::f64 baseFS = ax.fontSize > 0.0 ? ax.fontSize : 10.0;
        const keel::f64 tickFS = baseFS * ptToPx;
        const keel::f64 plotW = tf.plot.x1 - tf.plot.x0;
        const keel::f64 xEps = (tf.xr.hi - tf.xr.lo) * 1e-6;
        if (plotW > 0.0) {
            for (keel::usize k = 0; k < tx.size(); ++k) {
                const keel::f64 v = tx[k];
                if (v < tf.xr.lo - xEps || v > tf.xr.hi + xEps)
                    continue;
                const keel::f64 u = (tf.X(v) - tf.plot.x0) / plotW;
                keel::String lab;
                if (k < ax.xTickLabels.size())
                    lab = ax.xTickLabels[k].clone();
                else if (ax.xTickFormat.size() > 1 && ax.xTickFormat[0] == '%')
                    lab = formatTickSpec(ax.xTickFormat.as_ref(), v);
                else
                    lab = tickLabel(v);
                const keel::f64 over = gfx::layout::tickLabelRightOverhangPx(
                    lab, u, plotW, tickFS, ax.fontBold, ax.fontItalic, ax.fontName, ax.xTickRotation);
                if (over > rightXTickOverhangPx)
                    rightXTickOverhangPx = over;
            }
        }
    }
    renderColorbar(ax, tf.plot, cbSide.as_ref(), rightXTickOverhangPx, uiScale, ptToPx, out, darkSurface);
    renderLegend(ax, tf.plot, uiScale, ptToPx, out, darkSurface);
}

keel::Array<Cmd> buildFigureDisplayList(const FigureState &fig, keel::i32 W, keel::i32 H)
{
    keel::Array<Cmd> out;
    const bool darkFig = isDarkRgb(fig.bgColor);
    const keel::f64 refW = fig.figWidth > 0.0 ? fig.figWidth : 560.0;
    const keel::f64 uiScale = keel::max(0.75, keel::as<keel::f64>(W) / refW);
    const keel::f64 ptToPx = uiScale * (4.0 / 3.0);

    keel::f64 topShift = 0.0;
    if (!fig.superTitle.empty()) {
        const keel::f64 stFS = (fig.superTitleFontSize > 0.0 ? fig.superTitleFontSize : 14.0) * ptToPx;
        const keel::f64 stCapH = fontCapHeightPx(stFS, fig.superTitleBold, fig.superTitleItalic, fig.superTitleFontName);
        keel::f64 stTop = (fig.superTitleFromTiled ? 14.0 : 19.0) * uiScale;
        keel::f64 stX = keel::as<keel::f64>(W) * 0.5;
        if (fig.superTitleFromTiled && !fig.axes.empty()) {
            keel::f64 minL = +keel::kInf, maxR = -keel::kInf;
            keel::f64 minPlotY0 = +keel::kInf;
            keel::f64 maxTopAxTitlePx = 0.0;
            for (const auto &ax : fig.axes) {
                if (ax.hasPosition) {
                    const keel::f64 y0 = (1.0 - ax.posBottom - ax.posHeight) * keel::as<keel::f64>(H);
                    if (y0 < minPlotY0)
                        minPlotY0 = y0;
                    minL = keel::min(minL, ax.posLeft * keel::as<keel::f64>(W));
                    const keel::f64 axR = (ax.posLeft + ax.posWidth) * keel::as<keel::f64>(W);
                    maxR = keel::max(maxR, axR);
                }
            }
            for (const auto &ax : fig.axes) {
                if (!ax.hasPosition)
                    continue;
                const keel::f64 y0 = (1.0 - ax.posBottom - ax.posHeight) * keel::as<keel::f64>(H);
                if (y0 <= minPlotY0 + 4.0 * uiScale) {
                    keel::f64 blk = 0.0;
                    const keel::f64 baseFS = ax.fontSize > 0.0 ? ax.fontSize : 10.0;
                    const keel::f64 tMult = ax.titleFontSizeMultiplier > 0.0 ? ax.titleFontSizeMultiplier : 1.1;
                    if (!ax.title.empty()) {
                        const keel::f64 tPt = (ax.titleFont.hasCustom && ax.titleFont.sizePt > 0.0)
                                                  ? ax.titleFont.sizePt : (baseFS * tMult);
                        blk += 6.4 * uiScale + tPt * ptToPx * 0.85;
                    }
                    if (!ax.subtitle.empty()) {
                        const keel::f64 sPt = (ax.subtitleFont.hasCustom && ax.subtitleFont.sizePt > 0.0)
                                                  ? ax.subtitleFont.sizePt : (baseFS * tMult);
                        blk += 9.0 * uiScale + sPt * ptToPx * 0.80;
                    }
                    if (blk > maxTopAxTitlePx)
                        maxTopAxTitlePx = blk;
                }
            }
            if (maxR > minL)
                stX = keel::clamp(0.5 * (minL + maxR), keel::as<keel::f64>(W) * 0.45, keel::as<keel::f64>(W) * 0.55);
            if (minPlotY0 < keel::as<keel::f64>(H)) {
                const keel::f64 availTop = minPlotY0 - maxTopAxTitlePx;
                stTop = keel::clamp((availTop - stCapH) * 0.5, 4.0 * uiScale, 14.0 * uiScale);
            }
        }
        addAlignedText(out, fig.superTitle, stX, stTop,
                       stFS, textColFor(darkFig), RenderHAlign::Center, TextVAlign::Top, false,
                       fig.superTitleBold, fig.superTitleFontName, fig.superTitleItalic);
        if (!fig.superTitleFromTiled) {
            bool anyNearTop = false;
            bool anyPolar = false;
            for (const auto &ax : fig.axes) {
                if (ax.polar) anyPolar = true;
                if (!ax.hasPosition || (ax.posBottom + ax.posHeight > 0.88)) {
                    anyNearTop = true;
                }
            }
            if (anyNearTop || anyPolar)
                topShift = (anyPolar ? 28.0 : 21.0) * uiScale;
        }
    }

    for (const auto &ax : fig.axes) {
        if (ax.hasPosition) {
            Rect plot{
                ax.posLeft * keel::as<keel::f64>(W),
                (1.0 - ax.posBottom - ax.posHeight) * keel::as<keel::f64>(H),
                (ax.posLeft + ax.posWidth) * keel::as<keel::f64>(W),
                (1.0 - ax.posBottom) * keel::as<keel::f64>(H),
            };
            if (topShift > 0.0) {
                const keel::f64 scaleY = keel::max(1.0, keel::as<keel::f64>(H) - topShift)
                                         / keel::as<keel::f64>(H);
                plot.y0 = topShift + plot.y0 * scaleY;
                plot.y1 = topShift + plot.y1 * scaleY;
            }
            renderCartesianAxes(ax, plot, /*directPlotRect=*/true, uiScale, ptToPx, out, darkFig);
        } else {
            const Rect box{10.0, 10.0 + topShift,
                           keel::as<keel::f64>(W) - 10.0, keel::as<keel::f64>(H) - 10.0};
            renderCartesianAxes(ax, box, /*directPlotRect=*/false, uiScale, ptToPx, out, darkFig);
        }
    }

    renderFigureAnnotations(fig, W, H, uiScale, ptToPx, out);
    return out;
}


} // namespace numkit::figrender::detail
