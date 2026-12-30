// src/render/charts_3d_chrome.cpp
//
// 3-D front rulers, tick marks, tick labels, axis labels, and Box='on' front edges.

#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/array.h>
#include <keel/function.h>
#include <keel/math.h>

namespace numkit::figrender::detail {

void render3dFrontChrome(
    const RenderAxes &ax,
    keel::f64 xlo3, keel::f64 xhi3,
    keel::f64 ylo3, keel::f64 yhi3,
    keel::f64 zlo3, keel::f64 zhi3,
    keel::i32 backX, keel::i32 backY, keel::i32 backZ,
    keel::i32 zCornerX, keel::i32 zCornerY,
    keel::ArrayRef<keel::f64> tx,
    keel::ArrayRef<keel::f64> ty,
    keel::ArrayRef<keel::f64> tz,
    const keel::Function<void(keel::f64, keel::f64, keel::f64, keel::f64 &, keel::f64 &)> &projPx,
    keel::f64 uiScale, keel::f64 ptToPx, bool darkSurface,
    keel::Array<Cmd> &out
)
{
    if (!ax.axisVisible)
        return;

    const RenderRgb axisCol = axisColFor(darkSurface);
    const RenderRgb textCol = textColFor(darkSurface);
    const keel::f64 boxW = keel::max(0.75, ax.lineWidth * uiScale);
    const keel::f64 xEps = (xhi3 - xlo3) * 1e-6;
    const keel::f64 yEps = (yhi3 - ylo3) * 1e-6;
    const keel::f64 zEps = (zhi3 - zlo3) * 1e-6;
    const keel::f64 bx[2] = {xlo3, xhi3};
    const keel::f64 by[2] = {ylo3, yhi3};
    const keel::f64 bz[2] = {zlo3, zhi3};
    const keel::i32 frontX = 1 - backX;
    const keel::i32 frontY = 1 - backY;
    const keel::i32 frontZ = 1 - backZ;

    auto add3dSeg = [&](keel::f64 x0, keel::f64 y0, keel::f64 z0,
                        keel::f64 x1, keel::f64 y1, keel::f64 z1,
                        RenderRgb col, keel::f64 w) {
        keel::f64 p0x = 0.0, p0y = 0.0, p1x = 0.0, p1y = 0.0;
        projPx(x0, y0, z0, p0x, p0y);
        projPx(x1, y1, z1, p1x, p1y);
        addSeg(out, p0x, p0y, p1x, p1y, col, w);
    };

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

    add3dSeg(xlo3, by[frontY], bz[backZ], xhi3, by[frontY], bz[backZ], axisCol, boxW);
    add3dSeg(bx[frontX], ylo3, bz[backZ], bx[frontX], yhi3, bz[backZ], axisCol, boxW);
    add3dSeg(bx[zCornerX], by[zCornerY], zlo3, bx[zCornerX], by[zCornerY], zhi3, axisCol, boxW);

    if (ax.boxOn) {
        add3dSeg(xlo3, by[frontY], bz[frontZ], xhi3, by[frontY], bz[frontZ], axisCol, boxW);
        add3dSeg(bx[frontX], ylo3, bz[frontZ], bx[frontX], yhi3, bz[frontZ], axisCol, boxW);
        add3dSeg(bx[frontX], by[frontY], zlo3, bx[frontX], by[frontY], zhi3, axisCol, boxW);
    }

    auto unitVec = [](keel::f64 ax0, keel::f64 ay0, keel::f64 ax1, keel::f64 ay1,
                      keel::f64 &ux, keel::f64 &uy) noexcept {
        const keel::f64 dx = ax1 - ax0, dy = ay1 - ay0;
        const keel::f64 len = keel::hypot(dx, dy);
        if (len > 1e-9) { ux = dx / len; uy = dy / len; }
        else { ux = 0.0; uy = 1.0; }
    };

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

} // namespace numkit::figrender::detail
