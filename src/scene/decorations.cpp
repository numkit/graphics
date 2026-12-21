// src/graphics/scene_decorations.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_internal.hpp"
#include "scene/layout_measure.hpp"
#include <numkit/value/error.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>
#include "common/layout_metrics.hpp"

namespace numkit::gfx {

NodeId GraphicsScene::createText(NodeId parentId, keel::f64 x, keel::f64 y, keel::f64 z, keel::StringRef str)
{
    const NodeId pid = (parentId != kInvalidNodeId) ? parentId : ensureCurrentAxes();
    const NodeId tid = impl_->allocateNode(ClassId::Text, pid);
    if (GraphicsNode *tn = impl_->findNode(tid)) {
        tn->props.put(keel::String::from("Position", impl_->mr_), detail::makeVec3Local(x, y, z, impl_->mr_));
        tn->props.put(keel::String::from("String", impl_->mr_), Value::fromString(str, impl_->mr_));
    }
    return tid;
}

NodeId GraphicsScene::setLabelText(NodeId ownerId, keel::StringRef slot, keel::StringRef str)
{
    const GraphicsNode *ow = impl_->findNode(ownerId);
    if (!ow)
        return kInvalidNodeId;
    NodeId targetId = kInvalidNodeId;
    if (ow->classId == ClassId::HeatmapChart) {
        if (asciiEqualNoCase(slot, "title"))       setProperty(ownerId, "Title", Value::fromString(str, impl_->mr_), impl_->mr_);
        else if (asciiEqualNoCase(slot, "xlabel")) setProperty(ownerId, "XLabel", Value::fromString(str, impl_->mr_), impl_->mr_);
        else if (asciiEqualNoCase(slot, "ylabel")) setProperty(ownerId, "YLabel", Value::fromString(str, impl_->mr_), impl_->mr_);
        return ownerId;
    }
    if (ow->classId == ClassId::ColorBar) {
        if (asciiEqualNoCase(slot, "ylabel") || asciiEqualNoCase(slot, "xlabel")
            || asciiEqualNoCase(slot, "title")) {
            targetId = ow->xLabelId;
        }
    } else if (asciiEqualNoCase(slot, "title"))    targetId = ow->titleId;
    else if (asciiEqualNoCase(slot, "subtitle")) targetId = ow->subtitleId;
    else if (asciiEqualNoCase(slot, "xlabel"))   targetId = ow->xLabelId;
    else if (asciiEqualNoCase(slot, "ylabel"))   targetId = (ow->yyRightActive && ow->yLabelRightId != kInvalidNodeId) ? ow->yLabelRightId : ow->yLabelId;
    else if (asciiEqualNoCase(slot, "zlabel"))   targetId = ow->zLabelId;
    if (targetId == kInvalidNodeId)
        return kInvalidNodeId;
    setProperty(targetId, "String", Value::fromString(str, impl_->mr_), impl_->mr_);
    if (ow->classId == ClassId::TiledChartLayout && asciiEqualNoCase(slot, "title"))
        impl_->relayoutTiledLayout(ownerId, impl_->mr_);
    if ((ow->classId == ClassId::Axes || ow->classId == ClassId::PolarAxes)
        && (asciiEqualNoCase(slot, "title") || asciiEqualNoCase(slot, "subtitle"))) {
        const NodeId figId = containingFigure(ownerId);
        if (const GraphicsNode *fn = impl_->findNode(figId); fn && fn->titleId != kInvalidNodeId)
            adjustSubplotsForSuperTitle(figId, impl_->mr_);
    }
    return targetId;
}


void GraphicsScene::Impl::refreshAutoLegendString(NodeId axId, keel::Allocator *mr)
{
    auto *res = mr ? mr : mr_;
    const GraphicsNode *ax = findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
        return;
    GraphicsNode *lg = findNode(ax->legendId);
    if (!lg || !lg->legendAutoString)
        return;

    keel::Array<keel::String> names(res);
    keel::usize autoIdx = 1;
    for (keel::usize ci = 0; ci < ax->children.size(); ++ci) {
        const NodeId cid = ax->children[ci];
        const GraphicsNode *ch = findNode(cid);
        if (!ch || !isChartClass(ch->classId)
            || ch->classId == ClassId::Text
            || ch->classId == ClassId::Image
            || ch->classId == ClassId::ConstantLine)
            continue;
        if (asciiEqualNoCase(owner.getProperty(cid, "Visible", res).toString(), "off"))
            continue;
        if (asciiEqualNoCase(owner.getProperty(cid, "HandleVisibility", res).toString(), "off"))
            continue;
        keel::String dn = owner.hasProperty(cid, "DisplayName")
                              ? owner.getProperty(cid, "DisplayName", res).toString()
                              : keel::String(res);
        if (dn.empty())
            dn = keel::format("data{}", autoIdx);
        ++autoIdx;
        names.push_back(keel::move(dn));
    }
    Value c = cells::create(1, names.size(), mr_);
    for (keel::usize i = 0; i < names.size(); ++i)
        cells::atMut(c, i) = Value::fromString(names[i], mr_);
    lg->props.put(keel::String::from("String", mr_), keel::move(c));
}

bool GraphicsScene::tryGetBasePosition(NodeId axId, keel::f64 outBasePos[4]) const noexcept
{
    const GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || !ax->hasBasePos || outBasePos == nullptr)
        return false;
    outBasePos[0] = ax->basePos[0];
    outBasePos[1] = ax->basePos[1];
    outBasePos[2] = ax->basePos[2];
    outBasePos[3] = ax->basePos[3];
    return true;
}

void GraphicsScene::Impl::adjustAxesPositionForDecorations(NodeId axId, keel::Allocator *mr)
{
    auto *res = mr ? mr : mr_;
    GraphicsNode *ax = findNode(axId);
    if (!ax || ax->classId != ClassId::Axes)
        return;

    // Tiles inside a TiledChartLayout have their decorations accounted for
    // jointly across columns/rows by relayoutTiledLayout (no double-shrink).
    if (ax->parentId != kInvalidNodeId) {
        if (const GraphicsNode *pn = findNode(ax->parentId);
            pn && pn->classId == ClassId::TiledChartLayout) {
            if (!inTiledRelayout_)
                relayoutTiledLayout(ax->parentId, res);
            return;
        }
    }

    keel::f64 figW = 560.0, figH = 420.0;
    detail::figureSizePx(owner, axId, figW, figH, res);

    const Value curPos = owner.getProperty(axId, "Position", res);
    keel::f64 baseL = 0.13, baseB = 0.11, baseW = 0.775, baseH = 0.815;
    if (ax->hasBasePos) {
        baseL = ax->basePos[0]; baseB = ax->basePos[1];
        baseW = ax->basePos[2]; baseH = ax->basePos[3];
    } else if (curPos.isNumeric() && curPos.numel() >= 4) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> cv = coerce::viewDouble(curPos, scratch);
        baseL = cv[0]; baseB = cv[1];
        baseW = cv[2]; baseH = cv[3];
    }

    const detail::NodeFontInfo axFi = detail::readNodeFontInfo(owner, axId, res);
    const keel::f64 rightXOverhangPx = detail::measureRightXTickOverhangPx(owner, axId, baseW * figW, axFi, res);
    const detail::OutsideColorBarMeasurement cb = detail::measureOutsideColorBar(
        owner, axId, baseW * figW, baseH * figH, rightXOverhangPx, res);
    const detail::OutsideLegendMeasurement lg = detail::measureOutsideLegend(owner, axId, res);

    if (!cb.active && !lg.active) {
        if (!ax->hasBasePos)
            return;
        const Value restored = detail::makeVec4Local(ax->basePos[0], ax->basePos[1], ax->basePos[2], ax->basePos[3], mr_);
        ax->props.put(keel::String::from("Position", mr_), restored);
        ax->props.put(keel::String::from("InnerPosition", mr_), restored);
        ax->hasBasePos = false;
        recomputeAutoTicksForAxis(axId, 'x', res);
        recomputeAutoTicksForAxis(axId, 'y', res);
        return;
    }

    if (!ax->hasBasePos) {
        if (!curPos.isNumeric() || curPos.numel() < 4)
            return;
        ax->basePos[0] = baseL; ax->basePos[1] = baseB;
        ax->basePos[2] = baseW; ax->basePos[3] = baseH;
        ax->hasBasePos = true;
    }

    keel::f64 l = ax->basePos[0];
    keel::f64 b = ax->basePos[1];
    keel::f64 w = ax->basePos[2];
    keel::f64 h = ax->basePos[3];
    const bool isStandaloneAxes = (ax->subplotRows <= 1 && ax->subplotCols <= 1);
    const bool isDefaultFullWidth = isStandaloneAxes &&
                                    (keel::abs(l - 0.13) < 0.015 && keel::abs(w - 0.775) < 0.015);

    bool hasRightSibling = false;
    if (ax->parentId != kInvalidNodeId) {
        if (const GraphicsNode *par = findNode(ax->parentId); par && par->classId == ClassId::Figure) {
            for (NodeId sibId : par->children) {
                if (sibId == axId)
                    continue;
                const GraphicsNode *sib = findNode(sibId);
                if (!sib || (sib->classId != ClassId::Axes && sib->classId != ClassId::PolarAxes))
                    continue;
                keel::f64 sl = 0.0, sb = 0.0, sw = 0.0, sh = 0.0;
                if (sib->hasBasePos) {
                    sl = sib->basePos[0]; sb = sib->basePos[1];
                    sw = sib->basePos[2]; sh = sib->basePos[3];
                } else {
                    const Value sp = owner.getProperty(sibId, "Position", res);
                    if (!sp.isNumeric() || sp.numel() < 4)
                        continue;
                    keel::ArenaTemp scratch = keel::get_scratch(res);
                    const keel::ArrayRef<keel::f64> sv = coerce::viewDouble(sp, scratch);
                    sl = sv[0]; sb = sv[1]; sw = sv[2]; sh = sv[3];
                }
                const bool overlapY = (sb < b + h) && (sb + sh > b);
                const bool toRight = (sl + sw * 0.5) > (l + w * 0.5);
                if (overlapY && toRight) {
                    hasRightSibling = true;
                    break;
                }
            }
        }
    }

    if (cb.active) {
        const keel::f64 cbResX = ((cb.loc == "eastoutside" ? cb.eastGapPx : layout::kColorBarGapPx)
                                  + cb.bodyWidthPx) / figW;
        const keel::f64 cbResY = cb.outerHeightPx / figH;
        if (cb.loc == "eastoutside") {
            keel::f64 effEastResX = cbResX;
            if (!hasRightSibling) {
                const keel::f64 rightMarginAvailPx = keel::max(0.0, (1.0 - (ax->basePos[0] + ax->basePos[2])) * figW - 4.0);
                const keel::f64 barCorePx = cb.eastGapPx + layout::kColorBarThickPx;
                const keel::f64 textOverPx = keel::max(0.0, (cb.bodyWidthPx - layout::kColorBarThickPx) - rightMarginAvailPx);
                effEastResX = (barCorePx + textOverPx) / figW;
            }
            if (isDefaultFullWidth) {
                l -= 0.010;
                w -= keel::max(0.02, effEastResX - 0.010);
            } else {
                w -= effEastResX;
            }
        } else if (cb.loc == "westoutside") {
            l += cbResX;
            w -= cbResX;
        } else if (cb.loc == "southoutside") {
            b += cbResY;
            h -= cbResY;
        } else if (cb.loc == "northoutside") {
            h -= cbResY;
        }
    }

    if (lg.active) {
        const bool hasTitle = detail::hasNonEmptyTextNode(owner, ax->titleId, res);
        if (lg.loc == "northoutside") {
            h -= (lg.heightPx + (hasTitle ? 12.0 : 4.0)) / figH;
        } else if (lg.loc == "southoutside") {
            const keel::f64 resY = (lg.heightPx + 24.0) / figH;
            b += resY;
            h -= resY;
        } else if (lg.loc.find("west") != keel::kInvalidIndex) {
            const keel::f64 resX = (lg.widthPx + 6.0) / figW;
            l += resX;
            w -= resX;
        } else {
            const keel::f64 resX = lg.widthPx / figW;
            if (isDefaultFullWidth && !cb.active) {
                l -= 0.016;
                w -= keel::max(0.02, resX - 0.016);
            } else {
                w -= resX;
            }
        }
    }

    w = keel::max(0.05, w);
    h = keel::max(0.05, h);
    const Value adj = detail::makeVec4Local(l, b, w, h, mr_);
    ax->props.put(keel::String::from("Position", mr_), adj);
    ax->props.put(keel::String::from("InnerPosition", mr_), adj);
    if (cb.active)
        detail::syncColorBarPosition(owner, axId, l, b, w, h, cb.eastGapPx, figW, figH, res, mr_);
    recomputeAutoTicksForAxis(axId, 'x', res);
    recomputeAutoTicksForAxis(axId, 'y', res);
}

NodeId GraphicsScene::createOrUpdateLegend(NodeId axId, keel::ArrayRef<keel::String> labels)
{
    GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
        throw Error("legend: requires a valid Axes or PolarAxes.", 0, 0, "legend", "", "numkit:graphics:InvalidAxesHandle");

    const NodeId figId = containingFigure(axId);
    NodeId lgId = ax->legendId;
    if (impl_->findNode(lgId) == nullptr) {
        const keel::f64 axFsPt = fontSizeInPoints(axId, impl_->mr_);
        const Value axFn = getProperty(axId, "FontName", impl_->mr_);
        const Value axFw = getProperty(axId, "FontWeight", impl_->mr_);
        const Value axFa = getProperty(axId, "FontAngle", impl_->mr_);
        auto hasExplicitAncestorDefault = [&](keel::StringRef propKey) -> bool {
            NodeId cur = figId;
            while (cur != kInvalidNodeId) {
                const GraphicsNode *cn = impl_->findNode(cur);
                if (!cn) break;
                if (cn->defaults.get(propKey) != nullptr) return true;
                cur = cn->parentId;
            }
            return false;
        };
        lgId = impl_->allocateNode(ClassId::Legend, figId);
        const NodeId tId = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
        if (GraphicsNode *tn = impl_->findNode(tId)) {
            tn->ownerAxesId = lgId;
            tn->parentId = lgId;
        }
        if (GraphicsNode *ln = impl_->findNode(lgId)) {
            ln->ownerAxesId = axId;
            ln->titleId = tId;
            ln->legendAutoString = true;
            ln->fontSizeManual = false;
            ln->fontWeightManual = false;
            if (!hasExplicitAncestorDefault("LegendFontSize"))
                ln->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(0.9 * axFsPt, impl_->mr_));
            if (!hasExplicitAncestorDefault("LegendFontName"))
                ln->props.put(keel::String::from("FontName", impl_->mr_), axFn);
            if (!hasExplicitAncestorDefault("LegendFontWeight"))
                ln->props.put(keel::String::from("FontWeight", impl_->mr_), axFw);
            if (!hasExplicitAncestorDefault("LegendFontAngle"))
                ln->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
        }
        if (GraphicsNode *ax2 = impl_->findNode(axId))
            ax2->legendId = lgId;
    }
    if (!labels.empty()) {
        if (GraphicsNode *ln = impl_->findNode(lgId))
            ln->legendAutoString = false;
        Value c = cells::create(1, labels.size(), impl_->mr_);
        for (keel::usize i = 0; i < labels.size(); ++i)
            cells::atMut(c, i) = Value::fromString(labels[i], impl_->mr_);
        setProperty(lgId, "String", keel::move(c), impl_->mr_);
        // Mirror legend labels onto the axes's chart children's DisplayName in creation order.
        if (const GraphicsNode *axCur = impl_->findNode(axId)) {
            keel::usize li = 0;
            for (keel::usize ci = 0; ci < axCur->children.size() && li < labels.size(); ++ci) {
                const NodeId cid = axCur->children[ci];
                const GraphicsNode *ch = impl_->findNode(cid);
                if (!ch || ch->classId == ClassId::Text || ch->classId == ClassId::Image)
                    continue;
                if (hasProperty(cid, "DisplayName")) {
                    setProperty(cid, "DisplayName", Value::fromString(labels[li], impl_->mr_), impl_->mr_);
                    ++li;
                }
            }
        }
    } else {
        if (GraphicsNode *ln = impl_->findNode(lgId))
            ln->legendAutoString = true;
        impl_->refreshAutoLegendString(axId, impl_->mr_);
    }
    impl_->adjustAxesPositionForDecorations(axId, impl_->mr_);
    return lgId;
}

NodeId GraphicsScene::createOrUpdateColorBar(NodeId axId)
{
    GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
        throw Error("colorbar: requires a valid Axes or PolarAxes.", 0, 0, "colorbar", "", "numkit:graphics:InvalidAxesHandle");

    const NodeId figId = containingFigure(axId);
    NodeId cbId = ax->colorBarId;
    if (impl_->findNode(cbId) == nullptr) {
        const keel::f64 axFsPt = fontSizeInPoints(axId, impl_->mr_);
        const Value axFn = getProperty(axId, "FontName", impl_->mr_);
        const Value axFw = getProperty(axId, "FontWeight", impl_->mr_);
        const Value axFa = getProperty(axId, "FontAngle", impl_->mr_);
        auto hasExplicitAncestorDefault = [&](keel::StringRef propKey) -> bool {
            NodeId cur = figId;
            while (cur != kInvalidNodeId) {
                const GraphicsNode *cn = impl_->findNode(cur);
                if (!cn) break;
                if (cn->defaults.get(propKey) != nullptr) return true;
                cur = cn->parentId;
            }
            return false;
        };
        cbId = impl_->allocateNode(ClassId::ColorBar, figId);
        const NodeId lblId = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
        if (GraphicsNode *ln = impl_->findNode(lblId)) {
            ln->ownerAxesId = cbId;
            ln->parentId = cbId;
            ln->fontSizeManual = false;
            ln->fontWeightManual = false;
            ln->props.put(keel::String::from("Rotation", impl_->mr_), Value::scalar(90.0, impl_->mr_));
            if (!hasExplicitAncestorDefault("ColorBarFontSize"))
                ln->props.put(keel::String::from("FontSize", impl_->mr_),
                              Value::scalar(layout::kColorBarFontScale * axFsPt, impl_->mr_));
            if (!hasExplicitAncestorDefault("ColorBarFontName"))
                ln->props.put(keel::String::from("FontName", impl_->mr_), axFn);
            if (!hasExplicitAncestorDefault("ColorBarFontWeight"))
                ln->props.put(keel::String::from("FontWeight", impl_->mr_), axFw);
            if (!hasExplicitAncestorDefault("ColorBarFontAngle"))
                ln->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
        }
        if (GraphicsNode *cb = impl_->findNode(cbId)) {
            cb->ownerAxesId = axId;
            cb->xLabelId = lblId;
            cb->fontSizeManual = false;
            cb->fontWeightManual = false;
            if (!hasExplicitAncestorDefault("ColorBarFontSize"))
                cb->props.put(keel::String::from("FontSize", impl_->mr_),
                              Value::scalar(layout::kColorBarFontScale * axFsPt, impl_->mr_));
            if (!hasExplicitAncestorDefault("ColorBarFontName"))
                cb->props.put(keel::String::from("FontName", impl_->mr_), axFn);
            if (!hasExplicitAncestorDefault("ColorBarFontWeight"))
                cb->props.put(keel::String::from("FontWeight", impl_->mr_), axFw);
            if (!hasExplicitAncestorDefault("ColorBarFontAngle"))
                cb->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
        }
        if (GraphicsNode *ax2 = impl_->findNode(axId))
            ax2->colorBarId = cbId;
    }
    const Value clim = getProperty(axId, "CLim", impl_->mr_);
    if (clim.numel() == 2) {
        if (GraphicsNode *cb = impl_->findNode(cbId))
            cb->props.put(keel::String::from("Limits", impl_->mr_), clim);
    }
    impl_->adjustAxesPositionForDecorations(axId, impl_->mr_);
    return cbId;
}

NodeId GraphicsScene::createConstantLine(NodeId axId, char axisChar, keel::f64 value, keel::StringRef label)
{
    const NodeId targetAx = (axId != kInvalidNodeId) ? axId : ensureCurrentAxes();
    const NodeId clId = impl_->allocateNode(ClassId::ConstantLine, targetAx);
    if (GraphicsNode *cl = impl_->findNode(clId)) {
        const char axStr[2] = {(axisChar == 'y' || axisChar == 'Y') ? 'y' : 'x', '\0'};
        cl->props.put(keel::String::from("InterceptAxis", impl_->mr_), Value::fromString(axStr, impl_->mr_));
        cl->props.put(keel::String::from("Value", impl_->mr_), Value::scalar(value, impl_->mr_));
        if (!label.empty())
            cl->props.put(keel::String::from("Label", impl_->mr_), Value::fromString(label, impl_->mr_));
    }
    return clId;
}


void GraphicsScene::Impl::computeAxesPlotBoxPt(NodeId axId, keel::f64 &plotWOut, keel::f64 &plotHOut,
                                         keel::Allocator *mr) const
{
    auto *res = mr ? mr : mr_;
    keel::f64 figW = 560.0, figH = 420.0;
    detail::figureSizePx(owner, axId, figW, figH, res);
    keel::f64 posW = 0.775, posH = 0.815;
    const Value axPos = owner.getProperty(axId, "Position", res);
    if (axPos.isNumeric() && axPos.numel() >= 4) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> apv = coerce::viewDouble(axPos, scratch);
        if (apv[2] > 0.0 && apv[3] > 0.0) {
            posW = apv[2];
            posH = apv[3];
        }
    }
    keel::f64 w = figW * posW;
    keel::f64 h = figH * posH;

    auto shrinkToAspect = [&](keel::f64 targetAspect) {
        if (!(targetAspect > 0.0) || !(w > 0.0) || !(h > 0.0))
            return;
        if (w / h > targetAspect)
            w = h * targetAspect;
        else
            h = w / targetAspect;
    };

    const GraphicsNode *ax = findNode(axId);
    if (ax && ax->classId == ClassId::Axes) {
        if (asciiEqualNoCase(owner.getProperty(axId, "PlotBoxAspectRatioMode", res).toString(), "manual")) {
            const Value pbar = owner.getProperty(axId, "PlotBoxAspectRatio", res);
            if (pbar.isNumeric() && pbar.numel() >= 2) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> pbv = coerce::viewDouble(pbar, scratch);
                if (pbv[0] > 0.0 && pbv[1] > 0.0)
                    shrinkToAspect(pbv[0] / pbv[1]);
            }
        } else if (asciiEqualNoCase(owner.getProperty(axId, "DataAspectRatioMode", res).toString(), "manual")) {
            const bool limAuto = asciiEqualNoCase(owner.getProperty(axId, "XLimMode", res).toString(), "auto")
                && asciiEqualNoCase(owner.getProperty(axId, "YLimMode", res).toString(), "auto")
                && !asciiEqualNoCase(owner.getProperty(axId, "XLimitMethod", res).toString(), "tight")
                && !asciiEqualNoCase(owner.getProperty(axId, "YLimitMethod", res).toString(), "tight");
            const bool imageOnly = ax->boundsHasImage && !ax->boundsHasNonImage;
            const bool expandLimits = limAuto && !imageOnly;
            if (!expandLimits) {
                const Value dar = owner.getProperty(axId, "DataAspectRatio", res);
                const Value xl = owner.getProperty(axId, "XLim", res);
                const Value yl = owner.getProperty(axId, "YLim", res);
                if (dar.isNumeric() && dar.numel() >= 2 && xl.isNumeric() && xl.numel() >= 2
                    && yl.isNumeric() && yl.numel() >= 2) {
                    keel::ArenaTemp scratch = keel::get_scratch(res);
                    const keel::ArrayRef<keel::f64> darv = coerce::viewDouble(dar, scratch);
                    const keel::ArrayRef<keel::f64> xlv = coerce::viewDouble(xl, scratch);
                    const keel::ArrayRef<keel::f64> ylv = coerce::viewDouble(yl, scratch);
                    const keel::f64 darRatio = darv[0] / keel::max(darv[1], 1e-12);
                    const keel::f64 dx = xlv[1] - xlv[0];
                    const keel::f64 dy = ylv[1] - ylv[0];
                    if (darRatio > 0.0 && dx > 0.0 && dy > 0.0)
                        shrinkToAspect((dx / dy) / darRatio);
                }
            }
        }
    }
    plotWOut = w;
    plotHOut = h;
}

Value GraphicsScene::Impl::computeAxesTightInsetNormalized(NodeId axId, keel::Allocator *mr) const
{
    auto *res = mr ? mr : mr_;
    keel::f64 figW = 560.0, figH = 420.0;
    detail::figureSizePx(owner, axId, figW, figH, res);
    keel::f64 plotW = 434.0, plotH = 342.0;
    computeAxesPlotBoxPt(axId, plotW, plotH, res);
    const layout::AxesDecorationMetrics m = detail::measureAxesDecorations(owner, axId, plotW, plotH, res);
    return detail::makeVec4Local(m.tightInsetPx.left / figW,
                         m.tightInsetPx.bottom / figH,
                         m.tightInsetPx.right / figW,
                         m.tightInsetPx.top / figH, res);
}

void GraphicsScene::Impl::recomputeAutoTicksForAxis(NodeId axId, char axisChar, keel::Allocator *mr)
{
    auto *res = mr ? mr : mr_;
    GraphicsNode *ax = findNode(axId);
    if (!ax || ax->classId != ClassId::Axes)
        return;

    const keel::StringRef limProp = (axisChar == 'x') ? "XLim" : (axisChar == 'y' ? "YLim" : "ZLim");
    const keel::StringRef sclProp = (axisChar == 'x') ? "XScale" : (axisChar == 'y' ? "YScale" : "ZScale");
    const keel::StringRef tkProp  = (axisChar == 'x') ? "XTick" : (axisChar == 'y' ? "YTick" : "ZTick");
    const keel::StringRef tkmProp = (axisChar == 'x') ? "XTickMode" : (axisChar == 'y' ? "YTickMode" : "ZTickMode");
    const keel::StringRef tlProp  = (axisChar == 'x') ? "XTickLabel" : (axisChar == 'y' ? "YTickLabel" : "ZTickLabel");
    const keel::StringRef tlmProp = (axisChar == 'x') ? "XTickLabelMode" : (axisChar == 'y' ? "YTickLabelMode" : "ZTickLabelMode");

    const Value tkm = owner.getProperty(axId, tkmProp, res);
    if (!asciiEqualNoCase(tkm.toString(), "auto"))
        return;

    const Value lim = owner.getProperty(axId, limProp, res);
    if (lim.numel() < 2)
        return;
    const Value scl = owner.getProperty(axId, sclProp, res);
    const bool isLog = asciiEqualNoCase(scl.toString(), "log");

    keel::f64 plotW = 434.0, plotH = 342.0;
    computeAxesPlotBoxPt(axId, plotW, plotH, res);
    const Value viewV = owner.getProperty(axId, "View", res);
    keel::f64 viewAz = 0.0, viewEl = 90.0;
    bool isView3D = false;
    if (viewV.isNumeric() && viewV.numel() >= 2) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> vv = coerce::viewDouble(viewV, scratch);
        viewAz = vv[0];
        viewEl = vv[1];
        isView3D = keel::abs(viewEl - 90.0) > 1e-6;
    }
    bool isHoriz = (axisChar == 'x');
    keel::f64 axisPt = isHoriz ? plotW : plotH;
    if (isView3D) {
        axisPt = numkit::figrender::projected3dAxisPt(
            plotW, plotH, viewAz, viewEl, axisChar);
        isHoriz = false;
    } else {
        const keel::f64 fsPt = owner.fontSizeInPoints(axId, res);
        const keel::f64 rawFsScale = keel::max(0.6, fsPt / 10.0);
        const keel::f64 fsScale = isHoriz ? (1.0 + 0.95 * (rawFsScale - 1.0))
                                          : (1.0 + 0.35 * (rawFsScale - 1.0));
        const keel::String fn = owner.getProperty(axId, "FontName", res).toString();
        const bool isMono = asciiEqualNoCase(fn, "courier") || asciiEqualNoCase(fn, "courier new")
                            || asciiEqualNoCase(fn, "fixedwidth") || asciiEqualNoCase(fn, "monospace");
        axisPt /= (fsScale * (isHoriz && isMono ? 1.18 : 1.0));
    }

    Value ticks, labels;
    {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> limv = coerce::viewDouble(lim, scratch);
        detail::buildNiceTicks(limv[0], limv[1], isLog, axisPt, isHoriz, ticks, labels, res);
    }

    const bool routeRight = (axisChar == 'y' && ax->yyRightActive && ax->yAxisRightId != kInvalidNodeId);
    const Value tlm = owner.getProperty(axId, tlmProp, res);
    const bool labelsAuto = asciiEqualNoCase(tlm.toString(), "auto");
    if (!routeRight) {
        ax->props.put(keel::String::from(tkProp, mr_), ticks);
        if (labelsAuto)
            ax->props.put(keel::String::from(tlProp, mr_), labels);
    }

    // Sync ticks to owned ruler
    const NodeId rid = (axisChar == 'x') ? ax->xAxisId
                     : (axisChar == 'y' ? (routeRight ? ax->yAxisRightId : ax->yAxisId)
                                        : ax->zAxisId);
    if (GraphicsNode *rn = findNode(rid)) {
        rn->props.put(keel::String::from("TickValues", mr_), ticks);
        if (labelsAuto)
            rn->props.put(keel::String::from("TickLabels", mr_), labels);
    }
}


} // namespace numkit::gfx
