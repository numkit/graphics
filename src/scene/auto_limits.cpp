// src/graphics/scene_auto_limits.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_internal.hpp"
#include <numkit/math.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx {

void GraphicsScene::Impl::accumulateBarSeriesBounds(keel::ArrayRef<NodeId> barNodes, bool hasNonBarChart,
                                                    detail::ScannedAxesBounds &out, keel::Allocator *res)
{
    const keel::usize M = barNodes.size();
    const bool isHoriz = asciiEqualNoCase(owner.getProperty(barNodes[0], "Horizontal", res).toString(), "on");
    const bool isStacked = asciiEqualNoCase(owner.getProperty(barNodes[0], "BarLayout", res).toString(), "stacked");
    keel::f64 bw = owner.getProperty(barNodes[0], "BarWidth", res).toScalar();
    if (!keel::is_finite(bw) || !(bw > 0.0)) bw = 0.8;
    keel::f64 bv = owner.getProperty(barNodes[0], "BaseValue", res).toScalar();
    if (!keel::is_finite(bv)) bv = 0.0;

    keel::f64 catMin = 0.0, catMax = 0.0;
    bool anyCat = false;
    keel::f64 dx = 1.0;
    keel::f64 minStep = 1e300;
    keel::usize maxN = 0;

    for (keel::usize bi = 0; bi < M; ++bi) {
        const GraphicsNode *bn = findNode(barNodes[bi]);
        if (!bn) continue;
        const Value *xd = bn->props.get("XData");
        const Value *yd = bn->props.get("YData");
        if (xd && !xd->isEmpty()) {
            detail::scanNumericBounds(*xd, catMin, catMax, anyCat);
            if (xd->numel() > maxN) maxN = xd->numel();
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> xdv = coerce::viewDouble(*xd, scratch);
            for (keel::usize j = 1; j < xdv.size(); ++j) {
                const keel::f64 d = keel::abs(xdv[j] - xdv[j - 1]);
                if (d > 1e-12 && d < minStep) minStep = d;
            }
        }
        if (yd && yd->numel() > maxN) maxN = yd->numel();
    }
    if (minStep < 1e299) dx = minStep;

    keel::f64 valMin = bv, valMax = bv;
    bool anyVal = false;
    if (isStacked && M > 1) {
        keel::Array<keel::f64> posSum(res), negSum(res);
        posSum.resize(maxN, bv);
        negSum.resize(maxN, bv);
        for (keel::usize bi = 0; bi < M; ++bi) {
            const GraphicsNode *bn = findNode(barNodes[bi]);
            if (!bn) continue;
            const Value *yd = bn->props.get("YData");
            if (!yd) continue;
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*yd, scratch);
            for (keel::usize j = 0; j < ydv.size() && j < maxN; ++j) {
                const keel::f64 yv = ydv[j];
                if (!keel::is_finite(yv)) continue;
                anyVal = true;
                if (yv >= 0.0) {
                    posSum[j] += yv;
                    valMax = keel::max(valMax, posSum[j]);
                } else {
                    negSum[j] += yv;
                    valMin = keel::min(valMin, negSum[j]);
                }
            }
        }
    } else {
        for (keel::usize bi = 0; bi < M; ++bi) {
            const GraphicsNode *bn = findNode(barNodes[bi]);
            if (!bn) continue;
            if (const Value *yd = bn->props.get("YData")) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*yd, scratch);
                for (keel::usize j = 0; j < ydv.size(); ++j) {
                    const keel::f64 yv = ydv[j];
                    if (keel::is_finite(yv)) {
                        anyVal = true;
                        valMin = keel::min(valMin, yv);
                        valMax = keel::max(valMax, yv);
                    }
                }
            }
        }
    }

    if (anyCat) {
        keel::f64 pad = 0.5 * dx;
        if (!isStacked && M > 1) {
            const keel::f64 groupW = keel::min(0.8, keel::as<keel::f64>(M) / (keel::as<keel::f64>(M) + 1.5));
            const keel::f64 slotW = groupW / keel::as<keel::f64>(M);
            const keel::f64 singleW = bw * slotW;
            pad = (0.5 * groupW - 0.5 * slotW + 1.5 * singleW) * dx;
        } else {
            const keel::f64 singleW = bw * dx;
            pad = 1.5 * singleW;
        }
        const keel::f64 cLo = catMin - pad;
        const keel::f64 cHi = catMax + pad;
        if (isHoriz) {
            out.barCatAxisY = !hasNonBarChart;
            if (!out.anyY) { out.ymin = cLo; out.ymax = cHi; out.anyY = true; }
            else { out.ymin = keel::min(out.ymin, cLo); out.ymax = keel::max(out.ymax, cHi); }
        } else {
            out.barCatAxisX = !hasNonBarChart;
            if (!out.anyX) { out.xmin = cLo; out.xmax = cHi; out.anyX = true; }
            else { out.xmin = keel::min(out.xmin, cLo); out.xmax = keel::max(out.xmax, cHi); }
        }
    }
    if (anyVal) {
        if (isHoriz) {
            if (!out.anyX) { out.xmin = valMin; out.xmax = valMax; out.anyX = true; }
            else { out.xmin = keel::min(out.xmin, valMin); out.xmax = keel::max(out.xmax, valMax); }
        } else {
            if (!out.anyY) { out.ymin = valMin; out.ymax = valMax; out.anyY = true; }
            else { out.ymin = keel::min(out.ymin, valMin); out.ymax = keel::max(out.ymax, valMax); }
        }
    }
}

void GraphicsScene::Impl::accumulateAreaSeriesBounds(keel::ArrayRef<NodeId> areaNodes,
                                                      detail::ScannedAxesBounds &out, keel::Allocator *res)
{
    keel::f64 bv = owner.getProperty(areaNodes[0], "BaseValue", res).toScalar();
    if (!keel::is_finite(bv)) bv = 0.0;
    keel::usize maxN = 0;
    for (NodeId aid : areaNodes) {
        const GraphicsNode *an = findNode(aid);
        if (!an) continue;
        if (const Value *xd = an->props.get("XData")) {
            detail::scanNumericBounds(*xd, out.xmin, out.xmax, out.anyX);
            if (xd->numel() > maxN) maxN = xd->numel();
        }
        if (const Value *yd = an->props.get("YData")) {
            if (yd->numel() > maxN) maxN = yd->numel();
        }
    }
    keel::Array<keel::f64> posSum(res), negSum(res);
    posSum.resize(maxN, bv);
    negSum.resize(maxN, bv);
    keel::f64 aMin = bv, aMax = bv;
    bool anyA = false;
    for (NodeId aid : areaNodes) {
        const GraphicsNode *an = findNode(aid);
        if (!an) continue;
        const Value *yd = an->props.get("YData");
        if (!yd) continue;
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*yd, scratch);
        for (keel::usize j = 0; j < ydv.size() && j < maxN; ++j) {
            const keel::f64 yv = ydv[j];
            if (!keel::is_finite(yv)) continue;
            anyA = true;
            if (yv >= 0.0) {
                posSum[j] += yv;
                aMax = keel::max(aMax, posSum[j]);
            } else {
                negSum[j] += yv;
                aMin = keel::min(aMin, negSum[j]);
            }
        }
    }
    if (anyA) {
        if (!out.anyY) { out.ymin = aMin; out.ymax = aMax; out.anyY = true; }
        else { out.ymin = keel::min(out.ymin, aMin); out.ymax = keel::max(out.ymax, aMax); }
    }
}

void GraphicsScene::recomputeAxesAutoLimits(NodeId axId, keel::Allocator *mr)
{
    if (impl_->inSyncGuard_)
        return;
    auto *res = mr ? mr : impl_->mr_;
    GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
        return;

    detail::ScannedAxesBounds b;
    if (!impl_->scanAxesDataBounds(axId, *ax, b, res))
        return;

    keel::f64 plotWPt = 434.0, plotHPt = 342.0;
    impl_->computeAxesPlotBoxPt(axId, plotWPt, plotHPt, res);

    auto applyAxis = [&](char axisChar, keel::StringRef limP, keel::StringRef modeP,
                         keel::StringRef methP, keel::StringRef sclP,
                         keel::f64 dmin, keel::f64 dmax, bool any) {
        if (!any)
            return;
        if (!asciiEqualNoCase(getProperty(axId, modeP, res).toString(), "auto"))
            return;
        const keel::String meth = !methP.empty() ? getProperty(axId, methP, res).toString()
                                               : keel::String::from("tight", res);
        const bool isLog = !sclP.empty() && asciiEqualNoCase(getProperty(axId, sclP, res).toString(), "log");
        bool isHoriz = (axisChar == 'x');
        keel::f64 axisPt = isHoriz ? plotWPt : plotHPt;
        if (b.isView3D && (axisChar == 'x' || axisChar == 'y' || axisChar == 'z')) {
            axisPt = numkit::figrender::projected3dAxisPt(
                plotWPt, plotHPt, b.viewAz, b.viewEl, axisChar);
            isHoriz = false;
        } else if (axisChar == 'x' || axisChar == 'y') {
            const keel::f64 fsPt = fontSizeInPoints(axId, res);
            const keel::f64 rawFsScale = keel::max(0.6, fsPt / 10.0);
            const keel::f64 fsScale = isHoriz ? (1.0 + 0.95 * (rawFsScale - 1.0))
                                              : (1.0 + 0.35 * (rawFsScale - 1.0));
            const keel::String fn = getProperty(axId, "FontName", res).toString();
            const bool isMono = asciiEqualNoCase(fn, "courier") || asciiEqualNoCase(fn, "courier new")
                                || asciiEqualNoCase(fn, "fixedwidth") || asciiEqualNoCase(fn, "monospace");
            axisPt /= (fsScale * (isHoriz && isMono ? 1.18 : 1.0));
        }
        keel::f64 lo = 0.0, hi = 1.0;
        detail::computeNiceLimitRange(dmin, dmax, meth, isLog, axisPt, isHoriz, lo, hi,
                              b.isView3D && (axisChar == 'x' || axisChar == 'y' || axisChar == 'z'));
        Value lv = Value::matrix(1, 2, ValueType::DOUBLE, res);
        lv.dataMut<keel::f64>()[0] = lo;
        lv.dataMut<keel::f64>()[1] = hi;
        const bool routeRight = (axisChar == 'y' && ax->yyRightActive && ax->yAxisRightId != kInvalidNodeId);
        if (!routeRight)
            ax->props.put(keel::String::from(limP, impl_->mr_), lv);
        // Sync to owned ruler WITHOUT flipping LimitsMode to 'manual'.
        const NodeId rid = (axisChar == 'x') ? ax->xAxisId
                         : (axisChar == 'y' ? (routeRight ? ax->yAxisRightId : ax->yAxisId)
                                            : (axisChar == 'z' ? ax->zAxisId : kInvalidNodeId));
        if (GraphicsNode *rn = impl_->findNode(rid))
            rn->props.put(keel::String::from("Limits", impl_->mr_), lv);
        if (axisChar == 'x' || axisChar == 'y' || axisChar == 'z')
            impl_->recomputeAutoTicksForAxis(axId, axisChar, res);
        if (axisChar == 'c' && ax->colorBarId != kInvalidNodeId) {
            if (GraphicsNode *cb = impl_->findNode(ax->colorBarId))
                cb->props.put(keel::String::from("Limits", impl_->mr_), lv);
        }
    };

    const bool imageOnlyTight = (b.hasImage && !b.hasNonImage);
    const bool histOnlyX = (b.hasHistogram && !b.hasNonHistChart);
    const bool quiverOnly = (b.hasQuiver && !b.hasNonQuiverChart);
    const bool contourOnly = (b.hasContour && !b.hasNonContourChart);
    const bool stemOnlyX = (b.hasStem && !b.hasNonStemChart && b.anyX && b.xmax > b.xmin
                            && asciiEqualNoCase(getProperty(axId, "XLimitMethod", res).toString(), "tickaligned"));
    keel::f64 xLoIn = b.xmin, xHiIn = b.xmax;
    if (stemOnlyX) {
        const keel::f64 pad = (b.xmax - b.xmin) * 0.0615385;
        xLoIn = b.xmin - pad;
        xHiIn = b.xmax + pad;
    }
    applyAxis('x', "XLim", "XLimMode", (imageOnlyTight || b.barCatAxisX || histOnlyX || quiverOnly || contourOnly || stemOnlyX) ? nullptr : "XLimitMethod", "XScale", xLoIn, xHiIn, b.anyX);
    applyAxis('y', "YLim", "YLimMode", (imageOnlyTight || b.barCatAxisY || quiverOnly || contourOnly) ? nullptr : "YLimitMethod", "YScale", b.ymin, b.ymax, b.anyY);

    // When DataAspectRatioMode is 'manual' (e.g. axis equal) with auto non-tight limits
    // and PlotBoxAspectRatioMode == 'auto', expand the narrower axis limit to fill the
    // axes Position rectangle at exact data-to-pixel aspect ratio.
    if (!imageOnlyTight && !b.isView3D
        && asciiEqualNoCase(getProperty(axId, "DataAspectRatioMode", res).toString(), "manual")
        && !asciiEqualNoCase(getProperty(axId, "PlotBoxAspectRatioMode", res).toString(), "manual")
        && asciiEqualNoCase(getProperty(axId, "XLimMode", res).toString(), "auto")
        && asciiEqualNoCase(getProperty(axId, "YLimMode", res).toString(), "auto")
        && !asciiEqualNoCase(getProperty(axId, "XLimitMethod", res).toString(), "tight")
        && !asciiEqualNoCase(getProperty(axId, "YLimitMethod", res).toString(), "tight")
        && !asciiEqualNoCase(getProperty(axId, "XScale", res).toString(), "log")
        && !asciiEqualNoCase(getProperty(axId, "YScale", res).toString(), "log")) {
        const Value dar = getProperty(axId, "DataAspectRatio", res);
        const Value curXL = getProperty(axId, "XLim", res);
        const Value curYL = getProperty(axId, "YLim", res);
        const Value axPos = getProperty(axId, "Position", res);
        if (dar.isNumeric() && dar.numel() >= 2 && curXL.isNumeric() && curXL.numel() >= 2
            && curYL.isNumeric() && curYL.numel() >= 2 && axPos.isNumeric() && axPos.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> darv = coerce::viewDouble(dar, scratch);
            const keel::ArrayRef<keel::f64> xlv = coerce::viewDouble(curXL, scratch);
            const keel::ArrayRef<keel::f64> ylv = coerce::viewDouble(curYL, scratch);
            const keel::ArrayRef<keel::f64> apv = coerce::viewDouble(axPos, scratch);
            const keel::f64 darX = darv[0];
            const keel::f64 darY = darv[1];
            keel::f64 figW = 560.0, figH = 420.0;
            NodeId anc = ax->parentId;
            while (anc != kInvalidNodeId) {
                const GraphicsNode *an = impl_->findNode(anc);
                if (!an) break;
                if (an->classId == ClassId::Figure) {
                    const Value fp = getProperty(anc, "Position", res);
                    if (fp.isNumeric() && fp.numel() >= 4) {
                        const keel::ArrayRef<keel::f64> fpv = coerce::viewDouble(fp, scratch);
                        if (fpv[2] > 0.0 && fpv[3] > 0.0) {
                            figW = fpv[2];
                            figH = fpv[3];
                        }
                    }
                    break;
                }
                anc = an->parentId;
            }
            const keel::f64 pxW = figW * apv[2];
            const keel::f64 pxH = figH * apv[3];
            const keel::f64 xlo = xlv[0], xhi = xlv[1];
            const keel::f64 ylo = ylv[0], yhi = ylv[1];
            const keel::f64 dx = xhi - xlo, dy = yhi - ylo;
            if (darX > 0.0 && darY > 0.0 && pxW > 0.0 && pxH > 0.0 && dx > 0.0 && dy > 0.0) {
                const keel::f64 targetDataAspect = (darX / darY) * (pxW / pxH);
                const keel::f64 curDataAspect = dx / dy;
                if (curDataAspect < targetDataAspect * (1.0 - 1e-6)) {
                    const keel::f64 cx = 0.5 * (xlo + xhi);
                    const keel::f64 half = 0.5 * dy * targetDataAspect;
                    Value lv = Value::matrix(1, 2, ValueType::DOUBLE, res);
                    lv.dataMut<keel::f64>()[0] = cx - half;
                    lv.dataMut<keel::f64>()[1] = cx + half;
                    ax->props.put(keel::String::from("XLim", impl_->mr_), lv);
                    if (GraphicsNode *rn = impl_->findNode(ax->xAxisId))
                        rn->props.put(keel::String::from("Limits", impl_->mr_), lv);
                    impl_->recomputeAutoTicksForAxis(axId, 'x', res);
                } else if (curDataAspect > targetDataAspect * (1.0 + 1e-6)) {
                    const keel::f64 cy = 0.5 * (ylo + yhi);
                    const keel::f64 half = 0.5 * dx / targetDataAspect;
                    Value lv = Value::matrix(1, 2, ValueType::DOUBLE, res);
                    lv.dataMut<keel::f64>()[0] = cy - half;
                    lv.dataMut<keel::f64>()[1] = cy + half;
                    ax->props.put(keel::String::from("YLim", impl_->mr_), lv);
                    const NodeId yRid = (ax->yyRightActive && ax->yAxisRightId != kInvalidNodeId)
                                            ? ax->yAxisRightId : ax->yAxisId;
                    if (GraphicsNode *rn = impl_->findNode(yRid))
                        rn->props.put(keel::String::from("Limits", impl_->mr_), lv);
                    impl_->recomputeAutoTicksForAxis(axId, 'y', res);
                }
            }
        }
    }
    if (b.anyZ) {
        applyAxis('z', "ZLim", "ZLimMode", "ZLimitMethod", "ZScale", b.zmin, b.zmax, true);
    } else if ((b.anyX || b.anyY) && asciiEqualNoCase(getProperty(axId, "ZLimMode", res).toString(), "auto")) {
        // 2-D plots default auto ZLim to [-1, 1] (matches reference engine).
        applyAxis('z', "ZLim", "ZLimMode", nullptr, "ZScale", -1.0, 1.0, true);
    }
    applyAxis('c', "CLim", "CLimMode", nullptr, nullptr, b.cmin, b.cmax, b.anyC);
    ax->version = impl_->generation_ + 1;
}

} // namespace numkit::gfx
