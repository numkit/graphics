// src/graphics/scene_axes_lifecycle.cpp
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

NodeId GraphicsScene::containingFigure(NodeId id) const noexcept
{
    NodeId cur = id;
    while (cur != kInvalidNodeId) {
        const GraphicsNode *n = impl_->findNode(cur);
        if (!n)
            return kInvalidNodeId;
        if (n->classId == ClassId::Figure)
            return cur;
        if (n->ownerAxesId != kInvalidNodeId)
            cur = n->ownerAxesId;
        else
            cur = n->parentId;
    }
    return kInvalidNodeId;
}

NodeId GraphicsScene::createAxes(NodeId parentId)
{
    NodeId actualParent = parentId;
    if (actualParent == kInvalidNodeId)
        actualParent = ensureCurrentFigure();
    const GraphicsNode *pn = impl_->findNode(actualParent);
    if (!pn || (pn->classId != ClassId::Figure && pn->classId != ClassId::TiledChartLayout)) {
        throw Error("axes: Parent must be a Figure or TiledChartLayout.",
                    0, 0, "axes", "", "numkit:graphics:InvalidParent");
    }

    const NodeId axId = impl_->allocateNode(ClassId::Axes, actualParent);
    // Owned sub-objects (not in ax.Children — matching reference engine).
    const NodeId xRuler = impl_->allocateNode(ClassId::NumericRuler, kInvalidNodeId);
    const NodeId yRuler = impl_->allocateNode(ClassId::NumericRuler, kInvalidNodeId);
    const NodeId zRuler = impl_->allocateNode(ClassId::NumericRuler, kInvalidNodeId);
    const NodeId titleId = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
    const NodeId subId   = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
    const NodeId xlId    = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
    const NodeId ylId    = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
    const NodeId zlId    = impl_->allocateNode(ClassId::Text, kInvalidNodeId);

    const keel::f64 axFsPt = fontSizeInPoints(axId, impl_->mr_);
    const Value axFn = getProperty(axId, "FontName", impl_->mr_);
    const Value axFw = getProperty(axId, "FontWeight", impl_->mr_);
    const Value axFa = getProperty(axId, "FontAngle", impl_->mr_);
    const keel::f64 tMult = getProperty(axId, "TitleFontSizeMultiplier", impl_->mr_).toScalar();
    const keel::f64 lMult = getProperty(axId, "LabelFontSizeMultiplier", impl_->mr_).toScalar();
    const Value tFw = getProperty(axId, "TitleFontWeight", impl_->mr_);
    const Value sFw = getProperty(axId, "SubtitleFontWeight", impl_->mr_);

    auto initRuler = [&](NodeId rid, char ch, NodeId lblId) {
        if (GraphicsNode *rn = impl_->findNode(rid)) {
            rn->ownerAxesId = axId;
            rn->rulerAxis = ch;
            rn->xLabelId = lblId; // store ruler's Label Text id here
            rn->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(axFsPt, impl_->mr_));
            rn->props.put(keel::String::from("FontName", impl_->mr_), axFn);
            rn->props.put(keel::String::from("FontWeight", impl_->mr_), axFw);
            rn->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
        }
    };
    initRuler(xRuler, 'x', xlId);
    initRuler(yRuler, 'y', ylId);
    initRuler(zRuler, 'z', zlId);

    auto initLabel = [&](NodeId tid, keel::f64 mult, const Value &fwVal) {
        if (GraphicsNode *tn = impl_->findNode(tid)) {
            tn->ownerAxesId = axId;
            tn->parentId = axId;
            tn->fontSizeManual = false;
            tn->fontWeightManual = false;
            tn->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(axFsPt * mult, impl_->mr_));
            tn->props.put(keel::String::from("FontName", impl_->mr_), axFn);
            tn->props.put(keel::String::from("FontWeight", impl_->mr_), fwVal);
            tn->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
        }
    };
    initLabel(titleId, tMult > 0.0 ? tMult : 1.1, tFw);
    initLabel(subId,   tMult > 0.0 ? tMult : 1.1, sFw);
    initLabel(xlId,    lMult > 0.0 ? lMult : 1.1, axFw);
    initLabel(ylId,    lMult > 0.0 ? lMult : 1.1, axFw);
    initLabel(zlId,    lMult > 0.0 ? lMult : 1.1, axFw);

    if (GraphicsNode *ax = impl_->findNode(axId)) {
        ax->xAxisId = xRuler;
        ax->yAxisId = yRuler;
        ax->zAxisId = zRuler;
        ax->titleId = titleId;
        ax->subtitleId = subId;
        ax->xLabelId = xlId;
        ax->yLabelId = ylId;
        ax->zLabelId = zlId;
    }

    setCurrentAxes(axId);
    return axId;
}

NodeId GraphicsScene::createPolarAxes(NodeId parentId)
{
    NodeId actualParent = parentId;
    if (actualParent == kInvalidNodeId)
        actualParent = ensureCurrentFigure();
    const GraphicsNode *pn = impl_->findNode(actualParent);
    if (!pn || (pn->classId != ClassId::Figure && pn->classId != ClassId::TiledChartLayout)) {
        throw Error("polaraxes: Parent must be a Figure or TiledChartLayout.",
                    0, 0, "polaraxes", "", "numkit:graphics:InvalidParent");
    }

    const NodeId paxId   = impl_->allocateNode(ClassId::PolarAxes, actualParent);
    const NodeId tRuler  = impl_->allocateNode(ClassId::NumericRuler, kInvalidNodeId);
    const NodeId rRuler  = impl_->allocateNode(ClassId::NumericRuler, kInvalidNodeId);
    const NodeId titleId = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
    const NodeId subId   = impl_->allocateNode(ClassId::Text, kInvalidNodeId);

    const keel::f64 paxFsPt = fontSizeInPoints(paxId, impl_->mr_);
    const Value paxFn = getProperty(paxId, "FontName", impl_->mr_);
    const Value paxFw = getProperty(paxId, "FontWeight", impl_->mr_);
    const Value paxFa = getProperty(paxId, "FontAngle", impl_->mr_);
    const keel::f64 tMult = getProperty(paxId, "TitleFontSizeMultiplier", impl_->mr_).toScalar();
    const Value tFw = getProperty(paxId, "TitleFontWeight", impl_->mr_);
    const Value sFw = getProperty(paxId, "SubtitleFontWeight", impl_->mr_);

    auto initPolarRuler = [&](NodeId rid, char ch) {
        if (GraphicsNode *rn = impl_->findNode(rid)) {
            rn->ownerAxesId = paxId;
            rn->rulerAxis = ch;
            rn->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(paxFsPt, impl_->mr_));
            rn->props.put(keel::String::from("FontName", impl_->mr_), paxFn);
            rn->props.put(keel::String::from("FontWeight", impl_->mr_), paxFw);
            rn->props.put(keel::String::from("FontAngle", impl_->mr_), paxFa);
        }
    };
    initPolarRuler(tRuler, 't');
    initPolarRuler(rRuler, 'r');

    if (GraphicsNode *tn = impl_->findNode(titleId)) {
        tn->ownerAxesId = paxId;
        tn->parentId = paxId;
        tn->fontSizeManual = false;
        tn->fontWeightManual = false;
        tn->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(paxFsPt * (tMult > 0.0 ? tMult : 1.1), impl_->mr_));
        tn->props.put(keel::String::from("FontName", impl_->mr_), paxFn);
        tn->props.put(keel::String::from("FontWeight", impl_->mr_), tFw);
        tn->props.put(keel::String::from("FontAngle", impl_->mr_), paxFa);
    }
    if (GraphicsNode *sn = impl_->findNode(subId)) {
        sn->ownerAxesId = paxId;
        sn->parentId = paxId;
        sn->fontSizeManual = false;
        sn->fontWeightManual = false;
        sn->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(paxFsPt * (tMult > 0.0 ? tMult : 1.1), impl_->mr_));
        sn->props.put(keel::String::from("FontName", impl_->mr_), paxFn);
        sn->props.put(keel::String::from("FontWeight", impl_->mr_), sFw);
        sn->props.put(keel::String::from("FontAngle", impl_->mr_), paxFa);
    }
    if (GraphicsNode *pax = impl_->findNode(paxId)) {
        pax->xAxisId = tRuler; // ThetaAxis
        pax->yAxisId = rRuler; // RAxis
        pax->titleId = titleId;
        pax->subtitleId = subId;
    }
    setCurrentAxes(paxId);
    return paxId;
}

NodeId GraphicsScene::currentAxesId(NodeId figId) const noexcept
{
    const NodeId fid = (figId != kInvalidNodeId) ? figId : impl_->currentFigureId_;
    const GraphicsNode *fn = impl_->findNode(fid);
    if (!fn || fn->classId != ClassId::Figure)
        return kInvalidNodeId;
    if (impl_->findNode(fn->currentAxesId) != nullptr)
        return fn->currentAxesId;
    return kInvalidNodeId;
}

NodeId GraphicsScene::ensureCurrentAxes(NodeId figId)
{
    const NodeId fid = (figId != kInvalidNodeId) ? figId : ensureCurrentFigure();
    const NodeId existing = currentAxesId(fid);
    if (existing != kInvalidNodeId)
        return existing;
    return createAxes(fid);
}

void GraphicsScene::setCurrentAxes(NodeId axId)
{
    const GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes)) {
        throw Error("CurrentAxes must be a valid Axes or PolarAxes handle.",
                    0, 0, "set", "", "numkit:graphics:InvalidAxesHandle");
    }
    const NodeId figId = containingFigure(axId);
    if (GraphicsNode *fn = impl_->findNode(figId)) {
        if (fn->currentAxesId != axId) {
            fn->currentAxesId = axId;
            fn->version = impl_->generation_ + 1;
            impl_->emitEvent(SceneEventKind::CurrentChanged, figId, axId, "CurrentAxes");
        }
        setCurrentFigure(figId);
    }
}

void GraphicsScene::Impl::updateCurrentAxesAfterRemoval(NodeId figId)
{
    GraphicsNode *fn = findNode(figId);
    if (!fn || fn->classId != ClassId::Figure)
        return;
    if (findNode(fn->currentAxesId) != nullptr)
        return;
    NodeId nextAx = kInvalidNodeId;
    for (keel::usize i = fn->children.size(); i > 0; --i) {
        const NodeId cid = fn->children[i - 1];
        const GraphicsNode *c = findNode(cid);
        if (!c) continue;
        if (c->classId == ClassId::Axes || c->classId == ClassId::PolarAxes) {
            nextAx = cid;
            break;
        }
        if (c->classId == ClassId::TiledChartLayout) {
            for (keel::usize j = c->children.size(); j > 0; --j) {
                const NodeId tcid = c->children[j - 1];
                const GraphicsNode *tc = findNode(tcid);
                if (tc && (tc->classId == ClassId::Axes || tc->classId == ClassId::PolarAxes)) {
                    nextAx = tcid;
                    break;
                }
            }
            if (nextAx != kInvalidNodeId) break;
        }
    }
    fn->currentAxesId = nextAx;
    emitEvent(SceneEventKind::CurrentChanged, figId, nextAx, "CurrentAxes");
}

void GraphicsScene::clearAxes(NodeId axId, bool resetProps)
{
    GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
        return;
    keel::Array<NodeId> childCopy = ax->children.clone(impl_->mr_);
    for (NodeId cid : childCopy)
        deleteNode(cid, /*force=*/true);
    if (GraphicsNode *a2 = impl_->findNode(axId)) {
        a2->boundsValid = false;
        a2->boundsCValid = false;
        a2->boundsScannedCount = 0;
        a2->props.put(keel::String::from("ColorOrderIndex", impl_->mr_), Value::scalar(1.0, impl_->mr_));
        a2->props.put(keel::String::from("LineStyleOrderIndex", impl_->mr_), Value::scalar(1.0, impl_->mr_));
        a2->props.put(keel::String::from("NextSeriesIndex", impl_->mr_), Value::scalar(1.0, impl_->mr_));
        a2->version = impl_->generation_ + 1;
    }
    if (resetProps) {
        NodeId oldLegend = kInvalidNodeId;
        NodeId oldColorBar = kInvalidNodeId;
        NodeId oldRightRuler = kInvalidNodeId;
        NodeId oldRightLabel = kInvalidNodeId;
        bool hadAutoFittedPos = false;
        if (GraphicsNode *aCur = impl_->findNode(axId)) {
            oldLegend = aCur->legendId;
            oldColorBar = aCur->colorBarId;
            oldRightRuler = aCur->yAxisRightId;
            oldRightLabel = aCur->yLabelRightId;
            hadAutoFittedPos = aCur->autoFittedPos;
            aCur->yAxisRightId = kInvalidNodeId;
            aCur->yLabelRightId = kInvalidNodeId;
            aCur->yyRightActive = false;
            aCur->autoFittedPos = false;
        }
        if (oldLegend != kInvalidNodeId && impl_->findNode(oldLegend) != nullptr)
            deleteNode(oldLegend, /*force=*/true);
        if (oldColorBar != kInvalidNodeId && impl_->findNode(oldColorBar) != nullptr)
            deleteNode(oldColorBar, /*force=*/true);
        if (oldRightRuler != kInvalidNodeId && impl_->findNode(oldRightRuler) != nullptr)
            deleteNode(oldRightRuler, /*force=*/true);
        if (oldRightLabel != kInvalidNodeId && impl_->findNode(oldRightLabel) != nullptr)
            deleteNode(oldRightLabel, /*force=*/true);

        resetNode(axId);
        GraphicsNode *a3 = impl_->findNode(axId);
        if (!a3)
            return;
        if (hadAutoFittedPos) {
            a3->props.remove("Position");
            a3->props.remove("InnerPosition");
            a3->props.remove("OuterPosition");
            a3->hasBasePos = false;
        }
        a3->fontSizeManual = false;
        a3->fontWeightManual = false;
        a3->fontNameManual = false;

        const bool isCartAxes = (a3->classId == ClassId::Axes);
        const NodeId tId = a3->titleId, sId = a3->subtitleId;
        const NodeId xlId = a3->xLabelId, ylId = a3->yLabelId, yrlId = a3->yLabelRightId, zlId = a3->zLabelId;
        const NodeId xrId = a3->xAxisId, yrId = a3->yAxisId, zrId = a3->zAxisId;

        const keel::f64 axFsPt = fontSizeInPoints(axId, impl_->mr_);
        const Value axFn = getProperty(axId, "FontName", impl_->mr_);
        const Value axFw = getProperty(axId, "FontWeight", impl_->mr_);
        const Value axFa = getProperty(axId, "FontAngle", impl_->mr_);
        const keel::f64 tMult = getProperty(axId, "TitleFontSizeMultiplier", impl_->mr_).toScalar();
        const Value tFw = getProperty(axId, "TitleFontWeight", impl_->mr_);
        const Value sFw = getProperty(axId, "SubtitleFontWeight", impl_->mr_);
        const keel::f64 lMult = isCartAxes ? getProperty(axId, "LabelFontSizeMultiplier", impl_->mr_).toScalar() : 1.1;

        auto resetDecorText = [&](NodeId tid, keel::f64 mult, const Value &fwVal) {
            if (tid == kInvalidNodeId || impl_->findNode(tid) == nullptr)
                return;
            resetNode(tid);
            if (GraphicsNode *tn = impl_->findNode(tid)) {
                tn->ownerAxesId = axId;
                tn->parentId = axId;
                tn->fontSizeManual = false;
                tn->fontWeightManual = false;
                tn->fontNameManual = false;
                tn->props.put(keel::String::from("FontSize", impl_->mr_),
                              Value::scalar(axFsPt * (mult > 0.0 ? mult : 1.1), impl_->mr_));
                tn->props.put(keel::String::from("FontName", impl_->mr_), axFn);
                tn->props.put(keel::String::from("FontWeight", impl_->mr_), fwVal);
                tn->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
            }
        };
        auto resetDecorRuler = [&](NodeId rid) {
            GraphicsNode *rn0 = (rid != kInvalidNodeId) ? impl_->findNode(rid) : nullptr;
            if (!rn0)
                return;
            const char axisCh = rn0->rulerAxis;
            const NodeId lblId = rn0->xLabelId;
            resetNode(rid);
            if (GraphicsNode *rn = impl_->findNode(rid)) {
                rn->ownerAxesId = axId;
                rn->rulerAxis = axisCh;
                rn->xLabelId = lblId;
                rn->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(axFsPt, impl_->mr_));
                rn->props.put(keel::String::from("FontName", impl_->mr_), axFn);
                rn->props.put(keel::String::from("FontWeight", impl_->mr_), axFw);
                rn->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
            }
        };

        resetDecorText(tId, tMult, tFw);
        resetDecorText(sId, tMult, sFw);
        resetDecorText(xlId, lMult, axFw);
        resetDecorText(ylId, lMult, axFw);
        resetDecorText(yrlId, lMult, axFw);
        resetDecorText(zlId, lMult, axFw);
        resetDecorRuler(xrId);
        resetDecorRuler(yrId);
        resetDecorRuler(zrId);
    }
}

void GraphicsScene::setHoldMode(NodeId axId, keel::StringRef mode)
{
    const GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
        return;
    const bool currentlyOn = isHoldOn(axId);
    keel::String nextPlot;
    if (asciiEqualNoCase(mode, "on") || asciiEqualNoCase(mode, "all")) {
        nextPlot = keel::String::from("add", impl_->mr_);
    } else if (asciiEqualNoCase(mode, "off")) {
        nextPlot = keel::String::from("replace", impl_->mr_);
    } else {
        // toggle
        nextPlot = keel::String::from(currentlyOn ? "replace" : "add", impl_->mr_);
    }
    setProperty(axId, "NextPlot", Value::fromString(nextPlot, impl_->mr_), impl_->mr_);
}

bool GraphicsScene::isHoldOn(NodeId axId) const noexcept
{
    const GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
        return false;
    const Value np = getProperty(axId, "NextPlot", impl_->mr_);
    const keel::String s = np.toString();
    return asciiEqualNoCase(s, "add");
}

void GraphicsScene::setYYAxisSide(NodeId axId, bool rightSide)
{
    GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || ax->classId != ClassId::Axes)
        return;
    if (ax->yAxisRightId == kInvalidNodeId) {
        const NodeId rRuler = impl_->allocateNode(ClassId::NumericRuler, kInvalidNodeId);
        const NodeId rLbl   = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
        const Value leftCol  = detail::makeVec3Local(0.0, 0.447, 0.741, impl_->mr_);
        const Value rightCol = detail::makeVec3Local(0.85, 0.325, 0.098, impl_->mr_);
        const keel::f64 axFsPt = fontSizeInPoints(axId, impl_->mr_);
        const keel::f64 lMult = getProperty(axId, "LabelFontSizeMultiplier", impl_->mr_).toScalar();
        const Value axFn = getProperty(axId, "FontName", impl_->mr_);
        const Value axFw = getProperty(axId, "FontWeight", impl_->mr_);
        const Value axFa = getProperty(axId, "FontAngle", impl_->mr_);
        if (GraphicsNode *rn = impl_->findNode(rRuler)) {
            rn->ownerAxesId = axId;
            rn->rulerAxis = 'Y';
            rn->xLabelId = rLbl;
            rn->props.put(keel::String::from("Color", impl_->mr_), rightCol);
            rn->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(axFsPt, impl_->mr_));
            rn->props.put(keel::String::from("FontName", impl_->mr_), axFn);
            rn->props.put(keel::String::from("FontWeight", impl_->mr_), axFw);
            rn->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
        }
        if (GraphicsNode *ln = impl_->findNode(rLbl)) {
            ln->ownerAxesId = axId;
            ln->parentId = axId;
            ln->fontSizeManual = false;
            ln->fontWeightManual = false;
            ln->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(axFsPt * (lMult > 0.0 ? lMult : 1.1), impl_->mr_));
            ln->props.put(keel::String::from("FontName", impl_->mr_), axFn);
            ln->props.put(keel::String::from("FontWeight", impl_->mr_), axFw);
            ln->props.put(keel::String::from("FontAngle", impl_->mr_), axFa);
            ln->props.put(keel::String::from("Color", impl_->mr_), rightCol);
        }
        if (GraphicsNode *ax2 = impl_->findNode(axId)) {
            ax2->yAxisRightId = rRuler;
            ax2->yLabelRightId = rLbl;
            ax2->props.put(keel::String::from("Box", impl_->mr_), Value::fromString("on", impl_->mr_));
            ax2->props.put(keel::String::from("YColor", impl_->mr_), leftCol);
            if (GraphicsNode *lr = impl_->findNode(ax2->yAxisId))
                lr->props.put(keel::String::from("Color", impl_->mr_), leftCol);
            if (GraphicsNode *ll = impl_->findNode(ax2->yLabelId))
                ll->props.put(keel::String::from("Color", impl_->mr_), leftCol);
        }
    }
    if (GraphicsNode *ax3 = impl_->findNode(axId)) {
        ax3->yyRightActive = rightSide;
        ax3->version = impl_->generation_ + 1;
        impl_->emitEvent(SceneEventKind::PropertyChanged, axId, kInvalidNodeId, "YAxis");
    }
}


void GraphicsScene::linkAxes(keel::ArrayRef<NodeId> axIds, keel::StringRef mode)
{
    const bool lx = asciiEqualNoCase(mode, "x") || asciiEqualNoCase(mode, "xy");
    const bool ly = asciiEqualNoCase(mode, "y") || asciiEqualNoCase(mode, "xy");
    const bool isOff = asciiEqualNoCase(mode, "off");
    if (!lx && !ly && !isOff) {
        throw Error("linkaxes: option must be 'x', 'y', 'xy', or 'off'.",
                    0, 0, "linkaxes", "", "numkit:graphics:InvalidOption");
    }

    // Remove these axes from any existing link groups.
    for (auto &grp : impl_->linkGroups_) {
        for (keel::usize i = grp.axes.size(); i > 0; --i) {
            const NodeId id = grp.axes[i - 1];
            bool match = false;
            for (NodeId q : axIds) {
                if (q == id) { match = true; break; }
            }
            if (match)
                grp.axes.erase(i - 1);
        }
    }

    if (isOff || axIds.size() < 2)
        return;

    AxisLinkGroup grp;
    for (NodeId id : axIds) {
        if (const GraphicsNode *n = impl_->findNode(id); n && n->classId == ClassId::Axes)
            grp.axes.push_back(id);
    }
    if (grp.axes.size() < 2)
        return;
    grp.linkX = lx;
    grp.linkY = ly;

    // Synchronize initial limits to the union across linked axes (reference linkaxes behavior).
    auto syncUnion = [&](bool isX) {
        keel::f64 lo = keel::Limits<keel::f64>::infinity();
        keel::f64 hi = -keel::Limits<keel::f64>::infinity();
        const keel::StringRef prop = isX ? "XLim" : "YLim";
        for (NodeId id : grp.axes) {
            const Value lv = getProperty(id, prop, impl_->mr_);
            if (lv.numel() >= 2) {
                keel::ArenaTemp scratch = keel::get_scratch(impl_->mr_);
                const keel::ArrayRef<keel::f64> lvv = coerce::viewDouble(lv, scratch);
                lo = keel::min(lo, lvv[0]);
                hi = keel::max(hi, lvv[1]);
            }
        }
        if (keel::is_finite(lo) && keel::is_finite(hi) && hi > lo) {
            Value lim = Value::matrix(1, 2, ValueType::DOUBLE, impl_->mr_);
            lim.dataMut<keel::f64>()[0] = lo;
            lim.dataMut<keel::f64>()[1] = hi;
            impl_->inSyncGuard_ = true;
            for (NodeId id : grp.axes)
                setProperty(id, prop, lim, impl_->mr_);
            impl_->inSyncGuard_ = false;
        }
    };
    if (lx) syncUnion(true);
    if (ly) syncUnion(false);

    impl_->linkGroups_.push_back(keel::move(grp));
}

bool GraphicsScene::tryGetAxisLinkInfo(NodeId axId, keel::i32 &outGroupId, bool &outLinkX, bool &outLinkY) const noexcept
{
    outGroupId = -1;
    outLinkX = false;
    outLinkY = false;
    for (keel::usize g = 0u; g < impl_->linkGroups_.size(); ++g) {
        const AxisLinkGroup &grp = impl_->linkGroups_[g];
        if (grp.axes.size() < 2u || (!grp.linkX && !grp.linkY)) {
            continue;
        }
        for (keel::usize i = 0u; i < grp.axes.size(); ++i) {
            if (grp.axes[i] == axId) {
                outGroupId = keel::as<keel::i32>(g);
                outLinkX = grp.linkX;
                outLinkY = grp.linkY;
                return true;
            }
        }
    }
    return false;
}


void GraphicsScene::Impl::syncAxesToRuler(NodeId axId, char axisChar, keel::StringRef axProp,
                                    const Value &val, keel::Allocator *mr)
{
    if (inSyncGuard_) return;
    const GraphicsNode *ax = findNode(axId);
    if (!ax || ax->classId != ClassId::Axes)
        return;
    const NodeId rid = (axisChar == 'x') ? ax->xAxisId
                     : (axisChar == 'y' ? (ax->yyRightActive && ax->yAxisRightId != kInvalidNodeId ? ax->yAxisRightId : ax->yAxisId)
                                        : ax->zAxisId);
    GraphicsNode *rn = findNode(rid);
    if (!rn)
        return;

    keel::StringRef rProp;
    keel::StringRef rMode;
    if (axProp == "XLim" || axProp == "YLim" || axProp == "ZLim") { rProp = "Limits"; rMode = "LimitsMode"; }
    else if (axProp == "XLimMode" || axProp == "YLimMode" || axProp == "ZLimMode") { rProp = "LimitsMode"; }
    else if (axProp == "XScale" || axProp == "YScale" || axProp == "ZScale") { rProp = "Scale"; }
    else if (axProp == "XDir" || axProp == "YDir" || axProp == "ZDir") { rProp = "Direction"; }
    else if (axProp == "XColor" || axProp == "YColor" || axProp == "ZColor") { rProp = "Color"; rMode = "ColorMode"; }
    else if (axProp == "XTick" || axProp == "YTick" || axProp == "ZTick") { rProp = "TickValues"; rMode = "TickValuesMode"; }
    else if (axProp == "XTickMode" || axProp == "YTickMode" || axProp == "ZTickMode") { rProp = "TickValuesMode"; }
    else if (axProp == "XTickLabel" || axProp == "YTickLabel" || axProp == "ZTickLabel") { rProp = "TickLabels"; rMode = "TickLabelsMode"; }
    else if (axProp == "XTickLabelMode" || axProp == "YTickLabelMode" || axProp == "ZTickLabelMode") { rProp = "TickLabelsMode"; }
    else if (axProp == "XTickLabelRotation" || axProp == "YTickLabelRotation" || axProp == "ZTickLabelRotation") { rProp = "TickLabelRotation"; rMode = "TickLabelRotationMode"; }
    else if (axProp == "XMinorTick" || axProp == "YMinorTick" || axProp == "ZMinorTick") { rProp = "MinorTick"; }

    if (!rProp.empty()) {
        rn->props.put(keel::String::from(rProp, mr_), val);
        if (!rMode.empty())
            rn->props.put(keel::String::from(rMode, mr_), Value::fromString("manual", mr ? mr : mr_));
        rn->version = generation_ + 1;
    }
}

void GraphicsScene::Impl::syncRulerToAxes(NodeId rulerId, keel::StringRef rulerProp,
                                    const Value &val, keel::Allocator *mr)
{
    if (inSyncGuard_) return;
    const GraphicsNode *rn = findNode(rulerId);
    if (!rn || rn->classId != ClassId::NumericRuler || rn->ownerAxesId == kInvalidNodeId)
        return;
    const NodeId axId = rn->ownerAxesId;
    GraphicsNode *ax = findNode(axId);
    if (!ax || ax->classId != ClassId::Axes)
        return;
    // Only push back to Axes scalar properties if this ruler is the active side.
    if (rn->rulerAxis == 'y' && ax->yyRightActive) return;
    if (rn->rulerAxis == 'Y' && !ax->yyRightActive) return;

    const char pfx = (rn->rulerAxis == 'x') ? 'X' : ((rn->rulerAxis == 'z') ? 'Z' : 'Y');
    keel::String axProp;
    keel::String axMode;
    if (rulerProp == "Limits")               { axProp.push_back(pfx); axProp.append("Lim"); axMode.push_back(pfx); axMode.append("LimMode"); }
    else if (rulerProp == "LimitsMode")      { axProp.push_back(pfx); axProp.append("LimMode"); }
    else if (rulerProp == "Scale")           { axProp.push_back(pfx); axProp.append("Scale"); }
    else if (rulerProp == "Direction")       { axProp.push_back(pfx); axProp.append("Dir"); }
    else if (rulerProp == "Color")           { axProp.push_back(pfx); axProp.append("Color"); axMode.push_back(pfx); axMode.append("ColorMode"); }
    else if (rulerProp == "TickValues")      { axProp.push_back(pfx); axProp.append("Tick"); axMode.push_back(pfx); axMode.append("TickMode"); }
    else if (rulerProp == "TickValuesMode")  { axProp.push_back(pfx); axProp.append("TickMode"); }
    else if (rulerProp == "TickLabels")      { axProp.push_back(pfx); axProp.append("TickLabel"); axMode.push_back(pfx); axMode.append("TickLabelMode"); }
    else if (rulerProp == "TickLabelsMode")  { axProp.push_back(pfx); axProp.append("TickLabelMode"); }
    else if (rulerProp == "TickLabelRotation") { axProp.push_back(pfx); axProp.append("TickLabelRotation"); axMode.push_back(pfx); axMode.append("TickLabelRotationMode"); }
    else if (rulerProp == "MinorTick")       { axProp.push_back(pfx); axProp.append("MinorTick"); }
    else return;

    ax->props.put(keel::String::from(axProp, mr_), val);
    if (!axMode.empty())
        ax->props.put(keel::String::from(axMode, mr_), Value::fromString("manual", mr ? mr : mr_));
    ax->version = generation_ + 1;

    if (rulerProp == "Limits" || rulerProp == "Scale")
        recomputeAutoTicksForAxis(axId, (pfx == 'X') ? 'x' : (pfx == 'Z' ? 'z' : 'y'), mr);
    if (rulerProp == "Limits" && (pfx == 'X' || pfx == 'Y'))
        propagateLinkedLimits(axId, pfx == 'X', val, mr);
}

void GraphicsScene::Impl::propagateLinkedLimits(NodeId srcAxId, bool isX, const Value &limVal, keel::Allocator *mr)
{
    if (inSyncGuard_) return;
    const keel::StringRef prop = isX ? "XLim" : "YLim";
    inSyncGuard_ = true;
    for (const auto &grp : linkGroups_) {
        if ((isX && !grp.linkX) || (!isX && !grp.linkY))
            continue;
        bool inGroup = false;
        for (NodeId id : grp.axes) {
            if (id == srcAxId) { inGroup = true; break; }
        }
        if (!inGroup) continue;
        for (NodeId id : grp.axes) {
            if (id == srcAxId || findNode(id) == nullptr) continue;
            if (GraphicsNode *peer = findNode(id)) {
                peer->props.put(keel::String::from(prop, mr_), limVal);
                peer->props.put(keel::String::from(isX ? "XLimMode" : "YLimMode", mr_),
                                Value::fromString("manual", mr ? mr : mr_));
                peer->version = generation_ + 1;
                recomputeAutoTicksForAxis(id, isX ? 'x' : 'y', mr);
                emitEvent(SceneEventKind::PropertyChanged, id, kInvalidNodeId, prop);
            }
        }
    }
    inSyncGuard_ = false;
}

} // namespace numkit::gfx
