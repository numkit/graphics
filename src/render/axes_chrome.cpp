// src/graphics/render/render_axes_chrome.cpp
#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/math.h>
#include <keel/number.h>
#include <keel/utf8.h>
#include <keel/array.h>

namespace numkit::figrender::detail {

void renderColorbar(const RenderAxes &ax, const Rect &plot, keel::StringRef cbSide,
                    keel::f64 rightXTickOverhangPx,
                    keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out,
                    bool darkSurface)
{
    if (cbSide.empty() || cbSide == "none")
        return;
    const RenderRgb axisCol = axisColFor(darkSurface);
    const RenderRgb textCol = textColFor(darkSurface);

    keel::f64 lo = 0.0, hi = 1.0;
    if (ax.hasCLim) {
        lo = ax.cLo;
        hi = ax.cHi;
    } else {
        bool foundC = false;
        keel::f64 fLo = +keel::kInf, fHi = -keel::kInf;
        for (const auto &ds : ax.datasets) {
            if (!ds.visible) continue;
            if (ds.kind == RenderChartKind::ImageIndexed && !ds.imagePixels.empty()) {
                fLo = keel::min(fLo, ds.cmin);
                fHi = keel::max(fHi, ds.cmax);
                foundC = true;
            } else if ((ds.kind == RenderChartKind::Contour || ds.kind == RenderChartKind::Surface
                        || ds.kind == RenderChartKind::Mesh) && (!ds.cdata.empty() || !ds.z.empty())) {
                keel::f64 a = 0.0, b = 0.0;
                const keel::ArrayRef<keel::f64> src = (!ds.cdata.empty() && ds.cdataCols == 1)
                    ? ds.cdata.as_ref()
                    : ds.z.as_ref();
                dataRange(src, a, b);
                if (keel::is_finite(a) && keel::is_finite(b)) {
                    fLo = keel::min(fLo, a);
                    fHi = keel::max(fHi, b);
                    foundC = true;
                }
            } else if (ds.kind == RenderChartKind::Scatter && ds.cdataCols == 1 && !ds.cdata.empty()) {
                keel::f64 a = 0.0, b = 0.0;
                dataRange(ds.cdata.as_ref(), a, b);
                if (keel::is_finite(a) && keel::is_finite(b)) {
                    fLo = keel::min(fLo, a);
                    fHi = keel::max(fHi, b);
                    foundC = true;
                }
            }
        }
        if (foundC && fHi > fLo) {
            lo = fLo;
            hi = fHi;
        }
    }

    const keel::f64 baseFS = ax.fontSize > 0.0 ? ax.fontSize : 10.0;
    const keel::f64 cbPt = (ax.colorbarFont.hasCustom && ax.colorbarFont.sizePt > 0.0)
                               ? ax.colorbarFont.sizePt : (baseFS * gfx::layout::kColorBarFontScale);
    const keel::f64 cbFS = cbPt * ptToPx;
    const keel::StringRef cbFam = (ax.colorbarFont.hasCustom && !ax.colorbarFont.family.empty())
                                      ? ax.colorbarFont.family.as_ref() : ax.fontName.as_ref();
    const bool cbBold = ax.colorbarFont.hasCustom ? ax.colorbarFont.bold : ax.fontBold;
    const bool cbItalic = ax.colorbarFont.hasCustom ? ax.colorbarFont.italic : ax.fontItalic;
    const keel::f64 thick = gfx::layout::kColorBarThickPx * uiScale;
    const bool vert = (cbSide == "east" || cbSide == "west");
    const keel::f64 eastExtra = (cbSide == "east") ? keel::max(0.0, rightXTickOverhangPx) : 0.0;
    const keel::f64 gap = vert
                              ? (gfx::layout::kColorBarGapPx * uiScale + eastExtra)
                              : (cbSide == "north"
                                     ? ((ax.title.empty() ? gfx::layout::kColorBarGapPx : 26.0) * uiScale)
                                     : ((ax.xlabel.empty() ? 22.0 : 38.0) * uiScale));
    const keel::f64 sx = vert ? (cbSide == "west" ? plot.x0 - gap - thick : plot.x1 + gap) : plot.x0;
    const keel::f64 sy = vert ? plot.y0 : (cbSide == "north" ? plot.y0 - gap - thick : plot.y1 + gap);
    const keel::f64 sw = vert ? thick : (plot.x1 - plot.x0);
    const keel::f64 sh = vert ? (plot.y1 - plot.y0) : thick;

    const keel::i32 pw = keel::max(1, keel::as<keel::i32>(keel::round_i64(sw)));
    const keel::i32 ph = keel::max(1, keel::as<keel::i32>(keel::round_i64(sh)));
    keel::Array<keel::u8> grad;
    grad.resize(keel::as<keel::usize>(pw) * keel::as<keel::usize>(ph) * 4u, 255u);
    for (keel::i32 py = 0; py < ph; ++py) {
        for (keel::i32 px = 0; px < pw; ++px) {
            const keel::f64 t = vert ? (1.0 - (keel::as<keel::f64>(py) + 0.5) / keel::as<keel::f64>(ph))
                                     : ((keel::as<keel::f64>(px) + 0.5) / keel::as<keel::f64>(pw));
            const RenderRgb c = sampleColormap(t, ax.colormapName.as_ref(), ax.customColormap.as_ref());
            const keel::usize o = (keel::as<keel::usize>(py) * keel::as<keel::usize>(pw)
                                   + keel::as<keel::usize>(px)) * 4u;
            grad[o] = c.r; grad[o + 1u] = c.g; grad[o + 2u] = c.b;
        }
    }

    Cmd strip;
    strip.kind = Cmd::Kind::Image;
    strip.rgbDirect = true;
    strip.imgW = pw;
    strip.imgH = ph;
    strip.img = keel::move(grad);
    strip.xs.push_back(sx); strip.xs.push_back(sx + keel::as<keel::f64>(pw));
    strip.ys.push_back(sy); strip.ys.push_back(sy + keel::as<keel::f64>(ph));
    out.push_back(keel::move(strip));

    const keel::f64 frameW = keel::max(0.75, 0.75 * uiScale);
    addRectLine(out, sx, sy, sx + sw, sy + sh, axisCol, frameW);

    const keel::f64 span = (hi > lo) ? (hi - lo) : 1.0;
    const keel::f64 cbFsScale = keel::max(0.6, cbPt / 10.0);
    const keel::f64 cbAxisPt = (vert ? sh : sw) / (keel::max(uiScale, 1e-6) * cbFsScale);
    const keel::Array<keel::f64> ticks = !ax.colorbarTicks.empty()
                                             ? ax.colorbarTicks.clone()
                                             : niceTicksForAxis(lo, hi, cbAxisPt, !vert);

    const keel::StringRef tdir = ax.colorbarTickDirection.empty()
                                     ? keel::StringRef("in")
                                     : ax.colorbarTickDirection.as_ref();
    const bool drawTickIn = (tdir == "in" || tdir == "both");
    const bool drawTickOut = (tdir == "out" || tdir == "both");
    const keel::f64 tlen = gfx::layout::kColorBarTickLenPx * uiScale;
    const keel::f64 tickTextGap = (gfx::layout::kColorBarTickTextGapPx
                                   + gfx::layout::colorBarOutwardTickExtraPx(tdir)) * uiScale;

    keel::f64 maxCbTickW = 0.0;
    for (keel::usize k = 0; k < ticks.size(); ++k) {
        const keel::f64 v = ticks[k];
        const keel::f64 t = (v - lo) / span;
        if (t < -1e-9 || t > 1.0 + 1e-9) continue;
        const keel::String lab = (k < ax.colorbarTickLabels.size())
                                     ? ax.colorbarTickLabels[k].clone()
                                     : tickLabel(v);
        if (vert) {
            const keel::f64 pyv = sy + sh - t * sh;
            const bool west = (cbSide == "west");
            if (drawTickIn || drawTickOut) {
                const keel::f64 edge = west ? sx : (sx + sw);
                const keel::f64 xIn = west ? (edge + tlen) : (edge - tlen);
                const keel::f64 xOut = west ? (edge - tlen) : (edge + tlen);
                const keel::f64 xA = drawTickIn ? xIn : edge;
                const keel::f64 xB = drawTickOut ? xOut : edge;
                addSeg(out, xA, pyv, xB, pyv, axisCol, frameW);
            }
            const keel::f64 tw = addAlignedText(out, lab, west ? sx - tickTextGap : sx + sw + tickTextGap, pyv,
                                                cbFS, textCol, west ? RenderHAlign::Right : RenderHAlign::Left,
                                                TextVAlign::Middle, false, cbBold, cbFam, cbItalic);
            if (tw > maxCbTickW)
                maxCbTickW = tw;
        } else {
            const keel::f64 pxv = sx + t * sw;
            const bool north = (cbSide == "north");
            if (drawTickIn || drawTickOut) {
                const keel::f64 edge = north ? sy : (sy + sh);
                const keel::f64 yIn = north ? (edge + tlen) : (edge - tlen);
                const keel::f64 yOut = north ? (edge - tlen) : (edge + tlen);
                const keel::f64 yA = drawTickIn ? yIn : edge;
                const keel::f64 yB = drawTickOut ? yOut : edge;
                addSeg(out, pxv, yA, pxv, yB, axisCol, frameW);
            }
            addAlignedText(out, lab, pxv, north ? sy - tickTextGap : sy + sh + tickTextGap,
                           cbFS, textCol, RenderHAlign::Center,
                           north ? TextVAlign::Baseline : TextVAlign::Top, false, cbBold, cbFam, cbItalic);
        }
    }

    if (!ax.colorbarLabel.empty()) {
        const keel::f64 cbLblPt = (ax.colorbarLabelFont.hasCustom && ax.colorbarLabelFont.sizePt > 0.0)
                                      ? ax.colorbarLabelFont.sizePt : cbPt;
        const keel::f64 cbLblFS = cbLblPt * ptToPx;
        const keel::StringRef cbLblFam = (ax.colorbarLabelFont.hasCustom && !ax.colorbarLabelFont.family.empty())
                                             ? ax.colorbarLabelFont.family.as_ref() : cbFam;
        const bool cbLblBold = ax.colorbarLabelFont.hasCustom ? ax.colorbarLabelFont.bold : cbBold;
        const bool cbLblItalic = ax.colorbarLabelFont.hasCustom ? ax.colorbarLabelFont.italic : cbItalic;
        const keel::f64 cbLblCapH = fontCapHeightPx(cbLblFS, cbLblBold, cbLblItalic, cbLblFam);
        const keel::f64 cbTickCapH = fontCapHeightPx(cbFS, cbBold, cbItalic, cbFam);
        const keel::f64 lblGap = gfx::layout::kColorBarLabelGapPx * uiScale;
        if (vert) {
            const bool west = (cbSide == "west");
            const keel::f64 lx = west
                                     ? (sx - tickTextGap - maxCbTickW - lblGap)
                                     : (sx + sw + tickTextGap + maxCbTickW + lblGap + cbLblCapH);
            addAlignedText(out, ax.colorbarLabel, lx, sy + sh * 0.5, cbLblFS, textCol,
                           RenderHAlign::Center, TextVAlign::Baseline, true,
                           cbLblBold, cbLblFam, cbLblItalic);
        } else {
            const bool north = (cbSide == "north");
            const keel::f64 ly = north
                                     ? (sy - tickTextGap - cbTickCapH - lblGap)
                                     : (sy + sh + tickTextGap + cbTickCapH + lblGap);
            addAlignedText(out, ax.colorbarLabel, sx + sw * 0.5, ly, cbLblFS, textCol,
                           RenderHAlign::Center, north ? TextVAlign::Baseline : TextVAlign::Top, false,
                           cbLblBold, cbLblFam, cbLblItalic);
        }
    }
}

void renderAxesGrid(const RenderAxes &ax, const PlotTransform &tf,
                    keel::ArrayRef<keel::f64> tx, keel::ArrayRef<keel::f64> ty,
                    keel::f64 uiScale, keel::Array<Cmd> &out, bool darkSurface)
{
    if (!ax.axisVisible)
        return;
    const keel::f64 xEps = (tf.xr.hi - tf.xr.lo) * 1e-6;
    const keel::f64 yEps = (tf.yr.hi - tf.yr.lo) * 1e-6;
    auto snapPx = [](keel::f64 p) noexcept { return keel::floor(p) + 0.5; };
    const RenderRgb majorCol = majorGridColFor(ax, darkSurface);
    const RenderRgb minorCol = minorGridColFor(ax, darkSurface);
    const bool drawMinorX = ax.xMinorGrid || (ax.gridMinor && !ax.yMinorGrid) || (ax.xGrid && tf.xr.log);
    const bool drawMinorY = ax.yMinorGrid || (ax.gridMinor && !ax.xMinorGrid) || (ax.yGrid && tf.yr.log);
    if (drawMinorX || drawMinorY) {
        const keel::f64 minorW = keel::max(1.0, 0.85 * uiScale);
        if (drawMinorX) {
            for (keel::f64 v : minorTickPositions(tf.xr, tx)) {
                const keel::f64 px = snapPx(tf.X(v));
                addSeg(out, px, tf.plot.y0, px, tf.plot.y1, minorCol, minorW, ax.minorGridLineStyle);
            }
        }
        if (drawMinorY) {
            for (keel::f64 v : minorTickPositions(tf.yr, ty)) {
                const keel::f64 py = snapPx(tf.Y(v));
                addSeg(out, tf.plot.x0, py, tf.plot.x1, py, minorCol, minorW, ax.minorGridLineStyle);
            }
        }
    }
    const bool drawMajorX = ax.xGrid || (ax.gridMajor && !ax.yGrid);
    const bool drawMajorY = ax.yGrid || (ax.gridMajor && !ax.xGrid);
    if (drawMajorX || drawMajorY) {
        const keel::f64 gridW = keel::max(1.0, 0.85 * uiScale);
        if (drawMajorX) {
            for (keel::f64 v : tx) {
                if (v >= tf.xr.lo - xEps && v <= tf.xr.hi + xEps) {
                    const keel::f64 px = snapPx(tf.X(v));
                    addSeg(out, px, tf.plot.y0, px, tf.plot.y1, majorCol, gridW, ax.gridLineStyle);
                }
            }
        }
        if (drawMajorY) {
            for (keel::f64 v : ty) {
                if (v >= tf.yr.lo - yEps && v <= tf.yr.hi + yEps) {
                    const keel::f64 py = snapPx(tf.Y(v));
                    addSeg(out, tf.plot.x0, py, tf.plot.x1, py, majorCol, gridW, ax.gridLineStyle);
                }
            }
        }
    }
}

void renderAxesChrome(const RenderAxes &ax, const PlotTransform &tf,
                      keel::ArrayRef<keel::f64> tx, keel::ArrayRef<keel::f64> ty,
                      bool has3d, keel::f64 uiScale, keel::f64 ptToPx,
                      keel::Array<Cmd> &out, bool darkSurface)
{
    const RenderRgb axisCol = axisColFor(darkSurface);
    const RenderRgb textCol = textColFor(darkSurface);
    const keel::f64 boxW = keel::max(0.75, ax.lineWidth * uiScale);
    const keel::f64 baseFS = ax.fontSize > 0.0 ? ax.fontSize : 10.0;
    const keel::f64 tickFS = baseFS * ptToPx;
    const keel::f64 lMult = ax.labelFontSizeMultiplier > 0.0 ? ax.labelFontSizeMultiplier : 1.1;
    const keel::f64 tickCapH = fontCapHeightPx(tickFS, ax.fontBold, ax.fontItalic, ax.fontName);
    const keel::f64 tickLen = 5.0 * uiScale;
    const keel::f64 tickGap = gfx::layout::kAxisTickGapPx * uiScale;
    const keel::f64 xEps = (tf.xr.hi - tf.xr.lo) * 1e-6;
    const keel::f64 yEps = (tf.yr.hi - tf.yr.lo) * 1e-6;

    const RenderRgb leftYCol = (ax.yyEnabled && ax.hasYLeftColor) ? adaptInkForSurface(ax.yLeftColor, darkSurface) : axisCol;
    const RenderRgb leftYTextCol = (ax.yyEnabled && ax.hasYLeftColor) ? adaptInkForSurface(ax.yLeftColor, darkSurface) : textCol;
    const RenderRgb rightYCol = (ax.yyEnabled && ax.hasYRightColor) ? adaptInkForSurface(ax.yRightColor, darkSurface) : axisCol;
    const RenderRgb rightYTextCol = (ax.yyEnabled && ax.hasYRightColor) ? adaptInkForSurface(ax.yRightColor, darkSurface) : textCol;

    auto resolveLabelFont = [&](const RenderFontStyle &fs, keel::f64 &fsPxOut,
                                bool &boldOut, bool &italicOut, keel::StringRef &famOut) {
        const keel::f64 pt = (fs.hasCustom && fs.sizePt > 0.0) ? fs.sizePt : (baseFS * lMult);
        fsPxOut = pt * ptToPx;
        boldOut = fs.hasCustom ? fs.bold : ax.fontBold;
        italicOut = fs.hasCustom ? fs.italic : ax.fontItalic;
        famOut = (fs.hasCustom && !fs.family.empty()) ? fs.family.as_ref() : ax.fontName.as_ref();
    };

    auto drawLogOrPlainTick = [&](keel::f64 v, bool isLogAxis, keel::StringRef explicitLab,
                                  keel::f64 x, keel::f64 y, RenderRgb col,
                                  RenderHAlign halign, TextVAlign valign) -> keel::f64 {
        if (isLogAxis && explicitLab.empty() && v > 0.0) {
            const keel::f64 lp = keel::log10(v);
            const keel::i32 p = keel::as<keel::i32>(keel::round_i64(lp));
            if (keel::abs(lp - keel::as<keel::f64>(p)) < 1e-4) {
                char ebuf[32];
                const keel::StringRef expStr = keel::format_i64_to(p, ebuf);
                const keel::f64 expFS = tickFS * 0.72;
                const keel::f64 wBase = measureTextWidthPx("10", tickFS, ax.fontBold, ax.fontItalic, ax.fontName);
                const keel::f64 wExp = measureTextWidthPx(expStr, expFS, ax.fontBold, ax.fontItalic, ax.fontName);
                const keel::f64 totalW = wBase + wExp;
                keel::f64 bx = x;
                if (halign == RenderHAlign::Center) bx = x - totalW * 0.5;
                else if (halign == RenderHAlign::Right) bx = x - totalW;
                keel::f64 baseY = y;
                if (valign == TextVAlign::Top) baseY = y + tickCapH;
                else if (valign == TextVAlign::Middle) baseY = y + tickCapH * 0.36;
                addAlignedText(out, "10", bx, baseY, tickFS, col,
                               RenderHAlign::Left, TextVAlign::Baseline, false, ax.fontBold, ax.fontName, ax.fontItalic);
                addAlignedText(out, expStr, bx + wBase, baseY - tickCapH * 0.48, expFS, col,
                               RenderHAlign::Left, TextVAlign::Baseline, false, ax.fontBold, ax.fontName, ax.fontItalic);
                return totalW;
            }
        }
        const keel::String lab = !explicitLab.empty() ? keel::String::from(explicitLab) : tickLabel(v);
        return addAlignedText(out, lab, x, y, tickFS, col, halign, valign, false, ax.fontBold, ax.fontName, ax.fontItalic);
    };

    if (ax.axisVisible && !has3d) {
        if (ax.yyEnabled) {
            if (ax.boxOn)
                addSeg(out, tf.plot.x0, tf.plot.y0, tf.plot.x1, tf.plot.y0, axisCol, boxW);
            addSeg(out, tf.plot.x0, tf.plot.y1, tf.plot.x1, tf.plot.y1, axisCol, boxW);
            addSeg(out, tf.plot.x0, tf.plot.y0, tf.plot.x0, tf.plot.y1, leftYCol, boxW);
            addSeg(out, tf.plot.x1, tf.plot.y0, tf.plot.x1, tf.plot.y1, rightYCol, boxW);
        } else if (ax.boxOn) {
            addRectLine(out, tf.plot.x0, tf.plot.y0, tf.plot.x1, tf.plot.y1, axisCol, boxW);
        } else {
            addSeg(out, tf.plot.x0, tf.plot.y1, tf.plot.x1, tf.plot.y1, axisCol, boxW);
            addSeg(out, tf.plot.x0, tf.plot.y0, tf.plot.x0, tf.plot.y1, axisCol, boxW);
        }

        const keel::f64 plotWPt = (tf.plot.x1 - tf.plot.x0) / keel::max(uiScale, 1e-6);
        const bool thinLogX = tf.xr.log && ax.xTickLabels.empty() && tx.size() >= 4
                              && (plotWPt / keel::as<keel::f64>(tx.size() - 1) < 68.0);
        keel::f64 maxXTickH = tickCapH;
        for (keel::usize k = 0; k < tx.size(); ++k) {
            const keel::f64 v = tx[k];
            if (v < tf.xr.lo - xEps || v > tf.xr.hi + xEps) continue;
            const keel::f64 p = tf.X(v);
            addSeg(out, p, tf.plot.y1, p, tf.plot.y1 - tickLen, axisCol, boxW);
            if (thinLogX && (k % 2 == 1))
                continue;
            keel::String customLab;
            if (k < ax.xTickLabels.size()) customLab = ax.xTickLabels[k].clone();
            else if (ax.xTickFormat.size() > 1 && ax.xTickFormat[0] == '%')
                customLab = formatTickSpec(ax.xTickFormat.as_ref(), v);
            if (keel::abs(ax.xTickRotation) > 1e-3) {
                const keel::String lab = !customLab.empty() ? customLab.clone() : tickLabel(v);
                keel::String dec = decodeTexToUtf8(lab);
                const keel::f64 tw = measureTextWidthPx(dec, tickFS, ax.fontBold, ax.fontItalic, ax.fontName);
                const keel::f64 rad = ax.xTickRotation * (keel::kPi / 180.0);
                const keel::f64 cs = keel::cos(rad), sn = keel::sin(rad);
                const keel::f64 rotTopY = tf.plot.y1 + tickGap + 1.5 * uiScale;
                const keel::f64 projH = tw * keel::abs(sn) + tickCapH * keel::abs(cs);
                if (projH > maxXTickH) maxXTickH = projH;
                keel::f64 ox = p, oy = rotTopY;
                if (ax.xTickRotation > 0.0 && ax.xTickRotation < 180.0) {
                    // Anchor visual top-right corner of rotated glyph box at (p, rotTopY).
                    ox = p - tw * cs + tickCapH * sn;
                    oy = rotTopY + tw * sn + tickCapH * cs;
                } else {
                    // Anchor visual top-left corner of rotated glyph box at (p, rotTopY).
                    ox = p + tickCapH * sn;
                    oy = rotTopY + tickCapH * cs;
                }
                Cmd cmd;
                cmd.kind = Cmd::Kind::Text;
                cmd.text = keel::move(dec);
                cmd.x = ox; cmd.y = oy;
                cmd.fontSize = tickFS;
                cmd.color = textCol;
                cmd.rotDeg = ax.xTickRotation;
                cmd.rot90 = (keel::abs(ax.xTickRotation - 90.0) < 1e-3);
                cmd.bold = ax.fontBold;
                cmd.italic = ax.fontItalic;
                cmd.fontFamily = ax.fontName.clone();
                out.push_back(keel::move(cmd));
            } else {
                drawLogOrPlainTick(v, tf.xr.log, customLab.as_ref(), p, tf.plot.y1 + tickGap,
                                   textCol, RenderHAlign::Center, TextVAlign::Top);
            }
        }

        keel::f64 maxYTickW = 0.0;
        for (keel::usize k = 0; k < ty.size(); ++k) {
            const keel::f64 v = ty[k];
            if (v < tf.yr.lo - yEps || v > tf.yr.hi + yEps) continue;
            const keel::f64 p = tf.Y(v);
            addSeg(out, tf.plot.x0, p, tf.plot.x0 + tickLen, p, leftYCol, boxW);
            keel::String customLab;
            if (k < ax.yTickLabels.size()) customLab = ax.yTickLabels[k].clone();
            else if (ax.yTickFormat.size() > 1 && ax.yTickFormat[0] == '%')
                customLab = formatTickSpec(ax.yTickFormat.as_ref(), v);
            const keel::f64 tw = drawLogOrPlainTick(v, tf.yr.log, customLab.as_ref(), tf.plot.x0 - tickGap, p,
                                                    leftYTextCol, RenderHAlign::Right, TextVAlign::Middle);
            if (tw > maxYTickW) maxYTickW = tw;
        }

        if (ax.yyEnabled) {
            const keel::f64 plotHPt = (tf.plot.y1 - tf.plot.y0) / keel::max(uiScale, 1e-6);
            const auto ty2 = tf.yr2.log ? logTicks(tf.yr2.lo, tf.yr2.hi)
                                        : niceTicksForAxis(tf.yr2.lo, tf.yr2.hi, plotHPt, false);
            keel::f64 maxY2W = 0.0;
            for (keel::f64 v : ty2) {
                const keel::f64 p = tf.Y2(v);
                addSeg(out, tf.plot.x1 - tickLen, p, tf.plot.x1, p, rightYCol, boxW);
                const keel::f64 tw = drawLogOrPlainTick(v, tf.yr2.log, {}, tf.plot.x1 + tickGap, p,
                                                        rightYTextCol, RenderHAlign::Left, TextVAlign::Middle);
                if (tw > maxY2W) maxY2W = tw;
            }
            if (!ax.ylabel2.empty()) {
                keel::f64 yl2FS = 0.0;
                bool yl2Bold = false, yl2Italic = false;
                keel::StringRef yl2Fam;
                resolveLabelFont(ax.ylabel2Font, yl2FS, yl2Bold, yl2Italic, yl2Fam);
                const keel::f64 yl2CapH = fontCapHeightPx(yl2FS, yl2Bold, yl2Italic, yl2Fam);
                addAlignedText(out, ax.ylabel2, tf.plot.x1 + tickGap + maxY2W + 10.0 * uiScale + yl2CapH,
                               (tf.plot.y0 + tf.plot.y1) * 0.5, yl2FS, rightYTextCol,
                               RenderHAlign::Center, TextVAlign::Baseline, true, yl2Bold, yl2Fam, yl2Italic);
            }
        }

        if (!ax.xlabel.empty()) {
            keel::f64 xlFS = 0.0;
            bool xlBold = false, xlItalic = false;
            keel::StringRef xlFam;
            resolveLabelFont(ax.xlabelFont, xlFS, xlBold, xlItalic, xlFam);
            addAlignedText(out, ax.xlabel, (tf.plot.x0 + tf.plot.x1) * 0.5,
                           tf.plot.y1 + tickGap + maxXTickH + 6.0 * uiScale, xlFS, textCol,
                           RenderHAlign::Center, TextVAlign::Top, false, xlBold, xlFam, xlItalic);
        }
        if (!ax.ylabel.empty()) {
            keel::f64 ylFS = 0.0;
            bool ylBold = false, ylItalic = false;
            keel::StringRef ylFam;
            resolveLabelFont(ax.ylabelFont, ylFS, ylBold, ylItalic, ylFam);
            addAlignedText(out, ax.ylabel, tf.plot.x0 - tickGap - maxYTickW - 7.0 * uiScale,
                           (tf.plot.y0 + tf.plot.y1) * 0.5, ylFS, leftYTextCol,
                           RenderHAlign::Center, TextVAlign::Baseline, true, ylBold, ylFam, ylItalic);
        }
    }

    renderTitleAndSubtitle(ax, tf.plot, uiScale, ptToPx, out, darkSurface);
}

} // namespace numkit::figrender::detail
