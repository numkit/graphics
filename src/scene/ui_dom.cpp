// src/scene/ui_dom.cpp
//
// Handle Graphics Phase 4 UI DOM lifecycle, parent validation, GridLayoutOptions
// auto-placement, and top-down / bottom-up Position coordinate projection.

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/graphics/ui_dom.hpp>
#include "scene/scene_internal.hpp"
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/object.hpp>

namespace numkit::gfx {

GraphicsScene::Impl &UiSceneAccess::impl(GraphicsScene &s) noexcept { return *s.impl_; }
const GraphicsScene::Impl &UiSceneAccess::impl(const GraphicsScene &s) noexcept { return *s.impl_; }

namespace {

constexpr keel::f64 kPanelHeaderH = 26.0;
constexpr keel::f64 kTabHeaderH   = 30.0;

bool isGeneralUiParentClass(ClassId pcls) noexcept
{
    return pcls == ClassId::Figure
        || pcls == ClassId::UiGridLayout
        || pcls == ClassId::UiPanel
        || pcls == ClassId::UiTab
        || pcls == ClassId::UiButtonGroup;
}

bool isGridManagedChild(ClassId cls) noexcept
{
    if (cls == ClassId::UiMenu || cls == ClassId::UiContextMenu || cls == ClassId::UiToolbar
        || cls == ClassId::UiPushTool || cls == ClassId::UiToggleTool
        || cls == ClassId::UiTreeNode || cls == ClassId::UiGridLayoutOptions
        || cls == ClassId::UiProgressDialog) {
        return false;
    }
    return cls == ClassId::Axes || cls == ClassId::PolarAxes || cls == ClassId::TiledChartLayout
        || cls == ClassId::HeatmapChart || isUiComponentClass(cls);
}

Value make1xSpanCell(keel::usize count, keel::Allocator *mr)
{
    Value c = cells::create(1, count, mr);
    for (keel::usize i = 0; i < count; ++i)
        cells::atMut(c, i) = Value::fromString("1x", mr);
    return c;
}

void parseSpanValue(const Value &v, keel::i32 &startOut, keel::i32 &endOut) noexcept
{
    startOut = 1;
    endOut = 1;
    if (!v.isNumeric() || v.isComplex() || v.isEmpty())
        return;
    keel::ArenaTemp scratch = keel::get_scratch(keel::default_allocator());
    const keel::ArrayRef<keel::f64> dv = coerce::viewDouble(v, scratch);
    if (dv.size() == 1) {
        const keel::i32 r = keel::max<keel::i32>(1, keel::as<keel::i32>(keel::round(dv[0])));
        startOut = r;
        endOut = r;
    } else if (dv.size() >= 2) {
        const keel::i32 r1 = keel::max<keel::i32>(1, keel::as<keel::i32>(keel::round(dv[0])));
        const keel::i32 r2 = keel::max<keel::i32>(r1, keel::as<keel::i32>(keel::round(dv[1])));
        startOut = r1;
        endOut = r2;
    }
}

void estimateIntrinsicUiSize(const GraphicsScene &scene, NodeId id, keel::f64 &wOut, keel::f64 &hOut)
{
    wOut = 100.0;
    hOut = 26.0;
    const ClassId cls = scene.classOf(id);
    keel::Allocator *mr = scene.allocator();

    if (cls == ClassId::Axes || cls == ClassId::PolarAxes || cls == ClassId::HeatmapChart
        || cls == ClassId::TiledChartLayout) {
        wOut = 300.0; hOut = 185.0; return;
    }
    if (cls == ClassId::UiTable) { wOut = 260.0; hOut = 160.0; return; }
    if (cls == ClassId::UiTree || cls == ClassId::UiCheckBoxTree) { wOut = 180.0; hOut = 140.0; return; }
    if (cls == ClassId::UiImage || cls == ClassId::UiHtml) { wOut = 100.0; hOut = 100.0; return; }
    if (cls == ClassId::UiTextArea) { wOut = 160.0; hOut = 68.0; return; }
    if (cls == ClassId::UiListBox) { wOut = 120.0; hOut = 78.0; return; }
    if (cls == ClassId::UiLamp) { wOut = 22.0; hOut = 22.0; return; }
    if (cls == ClassId::UiSlider || cls == ClassId::UiRangeSlider) {
        const keel::String orient = scene.getProperty(id, "Orientation", mr).toString();
        if (asciiEqualNoCase(orient, "vertical")) { wOut = 36.0; hOut = 140.0; }
        else { wOut = 150.0; hOut = 28.0; }
        return;
    }
    if (cls == ClassId::UiSwitch || cls == ClassId::UiToggleSwitch || cls == ClassId::UiRockerSwitch) {
        wOut = 88.0; hOut = 26.0; return;
    }
    if (cls == ClassId::UiButton || cls == ClassId::UiStateButton || cls == ClassId::UiToggleButton
        || cls == ClassId::UiLabel || cls == ClassId::UiHyperlink
        || cls == ClassId::UiCheckBox || cls == ClassId::UiRadioButton) {
        keel::usize maxChars = 6u;
        keel::usize lines = 1u;
        const Value tv = scene.getProperty(id, "Text", mr);
        if (tv.isCell()) {
            lines = keel::max<keel::usize>(1u, tv.numel());
            for (keel::usize i = 0; i < tv.numel(); ++i) {
                const keel::String s = cells::at(tv, i).toString();
                if (s.size() > maxChars) maxChars = s.size();
            }
        } else if (tv.isText()) {
            maxChars = tv.toString().size();
        }
        const keel::f64 fs = keel::max(9.0, scene.getProperty(id, "FontSize", mr).toScalar());
        const keel::f64 textW = keel::as<keel::f64>(maxChars) * (fs * 0.62);
        const keel::f64 lineH = fs * 1.45;
        if (cls == ClassId::UiLabel || cls == ClassId::UiHyperlink) {
            wOut = keel::max(24.0, textW + 8.0);
            hOut = keel::max(22.0, keel::as<keel::f64>(lines) * lineH + 4.0);
        } else if (cls == ClassId::UiCheckBox || cls == ClassId::UiRadioButton) {
            wOut = keel::max(48.0, textW + 28.0);
            hOut = keel::max(22.0, keel::as<keel::f64>(lines) * lineH + 4.0);
        } else {
            wOut = keel::max(76.0, textW + 28.0);
            hOut = keel::max(28.0, keel::as<keel::f64>(lines) * lineH + 10.0);
        }
        return;
    }
    if (cls == ClassId::UiGridLayout) {
        keel::Array<UiSolvedChildRect> dummy;
        keel::f64 cw = 120.0, ch = 40.0;
        computeUiChildrenRectsTopDown(scene, id, 0.0, 0.0, dummy, &cw, &ch);
        wOut = keel::max(40.0, cw);
        hOut = keel::max(28.0, ch);
        return;
    }
    if (cls == ClassId::UiPanel || cls == ClassId::UiButtonGroup) {
        const keel::String title = scene.getProperty(id, "Title", mr).toString();
        const keel::f64 hdr = title.empty() ? 0.0 : kPanelHeaderH;
        const auto chIds = scene.childIds(id);
        for (keel::usize i = 0; i < chIds.size(); ++i) {
            if (scene.classOf(chIds[i]) == ClassId::UiGridLayout) {
                keel::f64 gw = 0.0, gh = 0.0;
                estimateIntrinsicUiSize(scene, chIds[i], gw, gh);
                wOut = keel::max(80.0, gw + 4.0);
                hOut = keel::max(40.0, gh + hdr + 4.0);
                return;
            }
        }
        wOut = 180.0;
        hOut = 100.0 + hdr;
        return;
    }
    if (cls == ClassId::UiTabGroup) { wOut = 240.0; hOut = 180.0; }
}

void resolveContainerClientMetrics(const GraphicsScene &scene, NodeId containerId,
                                   keel::f64 outerW, keel::f64 outerH,
                                   keel::f64 &clientWOut, keel::f64 &clientHOut)
{
    const ClassId cls = scene.classOf(containerId);
    keel::Allocator *mr = scene.allocator();
    clientWOut = keel::max(1.0, outerW);
    clientHOut = keel::max(1.0, outerH);
    if (cls == ClassId::UiPanel || cls == ClassId::UiButtonGroup) {
        const keel::String title = scene.getProperty(containerId, "Title", mr).toString();
        const keel::String bt = scene.getProperty(containerId, "BorderType", mr).toString();
        const keel::f64 bw = asciiEqualNoCase(bt, "none") ? 0.0 : 2.0;
        const keel::f64 hdr = title.empty() ? 0.0 : kPanelHeaderH;
        clientWOut = keel::max(1.0, outerW - bw);
        clientHOut = keel::max(1.0, outerH - hdr - bw);
    } else if (cls == ClassId::UiTabGroup || cls == ClassId::UiTab) {
        clientWOut = keel::max(1.0, outerW - 2.0);
        clientHOut = keel::max(1.0, outerH - kTabHeaderH);
    }
}

void resolveNodeOuterSize(const GraphicsScene &scene, NodeId id, keel::f64 &wOut, keel::f64 &hOut)
{
    keel::Allocator *mr = scene.allocator();
    const ClassId cls = scene.classOf(id);
    if (cls == ClassId::Figure) {
        const Value fp = scene.getProperty(id, "Position", mr);
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> pv = coerce::viewDouble(fp, scratch);
        wOut = (pv.size() >= 4 && pv[2] > 0.0) ? pv[2] : 560.0;
        hOut = (pv.size() >= 4 && pv[3] > 0.0) ? pv[3] : 420.0;
        return;
    }
    const NodeId pid = scene.parentOf(id);
    if (pid == kInvalidNodeId || pid == kRootNodeId) {
        wOut = 560.0; hOut = 420.0; return;
    }
    if (cls == ClassId::UiTab) {
        keel::f64 pw = 250.0, ph = 210.0;
        resolveNodeOuterSize(scene, pid, pw, ph);
        wOut = keel::max(1.0, pw - 2.0);
        hOut = keel::max(1.0, ph - kTabHeaderH);
        return;
    }
    keel::f64 pw = 560.0, ph = 420.0;
    resolveNodeOuterSize(scene, pid, pw, ph);
    keel::f64 pcw = pw, pch = ph;
    resolveContainerClientMetrics(scene, pid, pw, ph, pcw, pch);
    keel::Array<UiSolvedChildRect> rects;
    computeUiChildrenRectsTopDown(scene, pid, pcw, pch, rects);
    for (keel::usize i = 0; i < rects.size(); ++i) {
        if (rects[i].nodeId == id) {
            wOut = keel::max(1.0, rects[i].rectTopDown.w);
            hOut = keel::max(1.0, rects[i].rectTopDown.h);
            return;
        }
    }
    wOut = pcw; hOut = pch;
}

} // namespace

namespace detail {

keel::StringRef effectiveNodeClassName(const GraphicsNode &n) noexcept
{
    if (n.classId == ClassId::Axes && n.isUiAxes)
        return "matlab.ui.control.UIAxes";
    return schemaFor(n.classId).className;
}

void validateUiParentForClass(const GraphicsScene &scene, ClassId childCls,
                              const GraphicsNode *parentNode, keel::StringRef caller)
{
    keel::unused(scene);
    if (!parentNode)
        throw Error("Invalid or deleted Parent object.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
    const ClassId pcls = parentNode->classId;

    if (childCls == ClassId::UiTab) {
        if (pcls != ClassId::UiTabGroup)
            throw Error("Parent of Tab must be a TabGroup.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
        return;
    }
    if (childCls == ClassId::UiTreeNode) {
        if (pcls != ClassId::UiTree && pcls != ClassId::UiCheckBoxTree && pcls != ClassId::UiTreeNode)
            throw Error("Parent of TreeNode must be a Tree, CheckBoxTree, or TreeNode.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
        return;
    }
    if (childCls == ClassId::UiMenu) {
        if (pcls != ClassId::Figure && pcls != ClassId::UiMenu && pcls != ClassId::UiContextMenu)
            throw Error("Parent of Menu must be a Figure, Menu, or ContextMenu.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
        return;
    }
    if (childCls == ClassId::UiContextMenu || childCls == ClassId::UiToolbar) {
        if (pcls != ClassId::Figure)
            throw Error("Parent of ContextMenu or Toolbar must be a Figure.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
        return;
    }
    if (childCls == ClassId::UiPushTool || childCls == ClassId::UiToggleTool) {
        if (pcls != ClassId::UiToolbar)
            throw Error("Parent of toolbar tool must be a Toolbar.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
        return;
    }
    if (childCls == ClassId::UiRadioButton || childCls == ClassId::UiToggleButton) {
        if (pcls != ClassId::UiButtonGroup)
            throw Error("Parent of RadioButton or ToggleButton must be a ButtonGroup.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
        return;
    }
    if (childCls == ClassId::Axes || childCls == ClassId::PolarAxes || childCls == ClassId::HeatmapChart) {
        if (!isGeneralUiParentClass(pcls) && pcls != ClassId::TiledChartLayout)
            throw Error("Parent of Axes must be a Figure, Panel, Tab, GridLayout, or TiledChartLayout.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
        return;
    }
    if (childCls == ClassId::TiledChartLayout) {
        if (!isGeneralUiParentClass(pcls))
            throw Error("Parent of TiledChartLayout must be a Figure, Panel, Tab, or GridLayout.", 0, 0, caller, "", "numkit:graphics:InvalidParent");
        return;
    }
    if (isUiComponentClass(childCls) && !isGeneralUiParentClass(pcls)) {
        auto msg = keel::format("Invalid Parent of class '{}' for '{}'.", schemaFor(pcls).className, schemaFor(childCls).className);
        throw Error(msg.c_str(), 0, 0, caller, "", "numkit:graphics:InvalidParent");
    }
}

void onUiChildAttached(GraphicsScene &scene, NodeId parentId, NodeId childId, keel::Allocator *mr)
{
    auto &imp = UiSceneAccess::impl(scene);
    auto *res = mr ? mr : imp.mr_;
    GraphicsNode *pn = imp.findNode(parentId);
    GraphicsNode *cn = imp.findNode(childId);
    if (!pn || !cn)
        return;

    if (pn->classId == ClassId::UiGridLayout && isGridManagedChild(cn->classId)) {
        NodeId optsId = cn->layoutOptsId;
        if (optsId == kInvalidNodeId || imp.findNode(optsId) == nullptr) {
            optsId = imp.allocateNode(ClassId::UiGridLayoutOptions, kInvalidNodeId);
            pn = imp.findNode(parentId);
            cn = imp.findNode(childId);
            if (!pn || !cn) return;
            cn->layoutOptsId = optsId;
            if (GraphicsNode *on = imp.findNode(optsId))
                on->ownerUiNodeId = childId;
        }

        keel::Array<UiTrackSpec> colSpecs;
        parseUiTrackSpecs(scene.getProperty(parentId, "ColumnWidth", res), 2u, colSpecs);
        const keel::i32 numCols = keel::max<keel::i32>(1, keel::as<keel::i32>(colSpecs.size()));

        auto cellOccupied = [&](keel::i32 r, keel::i32 c) -> bool {
            for (keel::usize i = 0; i < pn->children.size(); ++i) {
                const NodeId sib = pn->children[i];
                if (sib == childId) continue;
                const GraphicsNode *sn = imp.findNode(sib);
                if (!sn || !isGridManagedChild(sn->classId)) continue;
                keel::i32 r1 = 1, r2 = 1, c1 = 1, c2 = 1;
                getUiGridChildSpan(scene, sib, r1, r2, c1, c2);
                if (r >= r1 && r <= r2 && c >= c1 && c <= c2) return true;
            }
            return false;
        };

        keel::i32 chosenR = 1, chosenC = 1;
        bool placed = false;
        for (keel::i32 r = 1; r <= 512 && !placed; ++r) {
            for (keel::i32 c = 1; c <= numCols; ++c) {
                if (!cellOccupied(r, c)) { chosenR = r; chosenC = c; placed = true; break; }
            }
        }
        if (GraphicsNode *on = imp.findNode(optsId)) {
            on->props.put(keel::String::from("Row", imp.mr_), Value::scalar(keel::as<keel::f64>(chosenR), imp.mr_));
            on->props.put(keel::String::from("Column", imp.mr_), Value::scalar(keel::as<keel::f64>(chosenC), imp.mr_));
        }
        extendUiGridTrackCellIfNeeded(*pn, "RowHeight", keel::as<keel::usize>(chosenR), imp.mr_);
    } else if (pn->classId == ClassId::UiTabGroup && cn->classId == ClassId::UiTab) {
        const Value *sel = pn->props.get("SelectedTab");
        if (!sel || graphicsHandleIdOf(*sel) <= 0 || imp.findNode(graphicsHandleIdOf(*sel)) == nullptr)
            pn->props.put(keel::String::from("SelectedTab", imp.mr_), scene.makeHandleValue(childId, imp.mr_));
    } else if (pn->classId == ClassId::UiButtonGroup
               && (cn->classId == ClassId::UiRadioButton || cn->classId == ClassId::UiToggleButton || cn->classId == ClassId::UiStateButton)) {
        const Value *sel = pn->props.get("SelectedObject");
        const NodeId curSel = sel ? graphicsHandleIdOf(*sel) : kInvalidNodeId;
        if (curSel <= 0 || imp.findNode(curSel) == nullptr) {
            cn->props.put(keel::String::from("Value", imp.mr_), Value::logicalScalar(true, imp.mr_));
            pn->props.put(keel::String::from("SelectedObject", imp.mr_), scene.makeHandleValue(childId, imp.mr_));
        } else {
            cn->props.put(keel::String::from("Value", imp.mr_), Value::logicalScalar(false, imp.mr_));
        }
    }
}

void onUiChildDetached(GraphicsScene &scene, NodeId oldParentId, NodeId childId, keel::Allocator *mr)
{
    auto &imp = UiSceneAccess::impl(scene);
    auto *res = mr ? mr : imp.mr_;
    GraphicsNode *pn = imp.findNode(oldParentId);
    if (!pn) return;

    if (pn->classId == ClassId::UiTabGroup) {
        const Value *sel = pn->props.get("SelectedTab");
        if (sel && graphicsHandleIdOf(*sel) == childId) {
            NodeId nextTab = kInvalidNodeId;
            for (keel::usize i = 0; i < pn->children.size(); ++i) {
                const NodeId cid = pn->children[i];
                if (cid != childId && scene.classOf(cid) == ClassId::UiTab) { nextTab = cid; break; }
            }
            if (nextTab != kInvalidNodeId)
                pn->props.put(keel::String::from("SelectedTab", imp.mr_), scene.makeHandleValue(nextTab, res));
            else
                pn->props.remove("SelectedTab");
        }
    } else if (pn->classId == ClassId::UiButtonGroup) {
        const Value *sel = pn->props.get("SelectedObject");
        if (sel && graphicsHandleIdOf(*sel) == childId) {
            NodeId nextBtn = kInvalidNodeId;
            for (keel::usize i = 0; i < pn->children.size(); ++i) {
                const NodeId cid = pn->children[i];
                const ClassId ccls = scene.classOf(cid);
                if (cid != childId && (ccls == ClassId::UiRadioButton || ccls == ClassId::UiToggleButton || ccls == ClassId::UiStateButton)) { nextBtn = cid; break; }
            }
            if (nextBtn != kInvalidNodeId) {
                if (GraphicsNode *bn = imp.findNode(nextBtn))
                    bn->props.put(keel::String::from("Value", imp.mr_), Value::logicalScalar(true, imp.mr_));
                pn->props.put(keel::String::from("SelectedObject", imp.mr_), scene.makeHandleValue(nextBtn, res));
            } else {
                pn->props.remove("SelectedObject");
            }
        }
    }
}

} // namespace detail

bool isUiFigure(const GraphicsScene &scene, NodeId figId) noexcept
{
    const GraphicsNode *n = UiSceneAccess::impl(scene).findNode(figId);
    return n && n->classId == ClassId::Figure && n->isUiFigure;
}

bool isUiAxes(const GraphicsScene &scene, NodeId axId) noexcept
{
    const GraphicsNode *n = UiSceneAccess::impl(scene).findNode(axId);
    return n && n->classId == ClassId::Axes && n->isUiAxes;
}

NodeId uiLayoutOwnerOf(const GraphicsScene &scene, NodeId layoutOptsId) noexcept
{
    const GraphicsNode *n = UiSceneAccess::impl(scene).findNode(layoutOptsId);
    return (n && n->classId == ClassId::UiGridLayoutOptions) ? n->ownerUiNodeId : kInvalidNodeId;
}

NodeId createUiFigure(GraphicsScene &scene)
{
    auto &imp = UiSceneAccess::impl(scene);
    const NodeId figId = imp.allocateNode(ClassId::Figure, kRootNodeId);
    const NodeId themeId = imp.allocateNode(ClassId::Theme, kInvalidNodeId);
    if (GraphicsNode *fn = imp.findNode(figId)) {
        fn->isUiFigure = true;
        fn->figureNumber = 0;
        fn->themeId = themeId;
        const Value pos = detail::makeVec4Local(100.0, 100.0, 560.0, 420.0, imp.mr_);
        fn->props.put(keel::String::from("Position", imp.mr_), pos);
        fn->props.put(keel::String::from("InnerPosition", imp.mr_), pos);
        fn->props.put(keel::String::from("OuterPosition", imp.mr_), pos);
        fn->props.put(keel::String::from("IntegerHandle", imp.mr_), Value::fromString("off", imp.mr_));
        fn->props.put(keel::String::from("NumberTitle", imp.mr_), Value::fromString("off", imp.mr_));
        fn->props.put(keel::String::from("MenuBar", imp.mr_), Value::fromString("none", imp.mr_));
        fn->props.put(keel::String::from("ToolBar", imp.mr_), Value::fromString("none", imp.mr_));
        fn->props.put(keel::String::from("AutoResizeChildren", imp.mr_), Value::fromString("on", imp.mr_));
        fn->props.put(keel::String::from("HandleVisibility", imp.mr_), Value::fromString("off", imp.mr_));
    }
    scene.setCurrentFigure(figId);
    return figId;
}

NodeId createUiAxes(GraphicsScene &scene, NodeId parentId)
{
    auto &imp = UiSceneAccess::impl(scene);
    NodeId actualParent = parentId;
    if (actualParent == kInvalidNodeId) {
        actualParent = createUiFigure(scene);
        scene.raiseFigure(actualParent);
    }
    const NodeId axId = scene.createAxes(actualParent);
    if (GraphicsNode *ax = imp.findNode(axId)) {
        ax->isUiAxes = true;
        ax->props.put(keel::String::from("Units", imp.mr_), Value::fromString("pixels", imp.mr_));
        ax->props.put(keel::String::from("Box", imp.mr_), Value::fromString("off", imp.mr_));
        const Value pos = detail::makeVec4Local(10.0, 10.0, 300.0, 185.0, imp.mr_);
        ax->props.put(keel::String::from("Position", imp.mr_), pos);
        ax->props.put(keel::String::from("InnerPosition", imp.mr_), pos);
        ax->props.put(keel::String::from("OuterPosition", imp.mr_), pos);
    }
    detail::onUiChildAttached(scene, actualParent, axId, imp.mr_);
    return axId;
}

NodeId createUiNode(GraphicsScene &scene, ClassId cls, NodeId parentId)
{
    auto &imp = UiSceneAccess::impl(scene);
    if (cls == ClassId::Figure) return createUiFigure(scene);
    if (cls == ClassId::Axes)   return createUiAxes(scene, parentId);
    if (cls == ClassId::UiProgressDialog) return imp.allocateNode(ClassId::UiProgressDialog, parentId);

    NodeId actualParent = parentId;
    if (actualParent == kInvalidNodeId) {
        const NodeId fid = createUiFigure(scene);
        scene.raiseFigure(fid);
        if (cls == ClassId::UiTab) actualParent = createUiNode(scene, ClassId::UiTabGroup, fid);
        else if (cls == ClassId::UiTreeNode) actualParent = createUiNode(scene, ClassId::UiTree, fid);
        else if (cls == ClassId::UiRadioButton || cls == ClassId::UiToggleButton) actualParent = createUiNode(scene, ClassId::UiButtonGroup, fid);
        else if (cls == ClassId::UiPushTool || cls == ClassId::UiToggleTool) actualParent = createUiNode(scene, ClassId::UiToolbar, fid);
        else actualParent = fid;
    }

    detail::validateUiParentForClass(scene, cls, imp.findNode(actualParent), schemaFor(cls).typeName);
    const NodeId nid = imp.allocateNode(cls, actualParent);
    detail::onUiChildAttached(scene, actualParent, nid, imp.mr_);
    return nid;
}

void initUiGridDimensions(GraphicsScene &scene, NodeId gridId, keel::i32 rows, keel::i32 cols)
{
    auto &imp = UiSceneAccess::impl(scene);
    GraphicsNode *gn = imp.findNode(gridId);
    if (!gn || gn->classId != ClassId::UiGridLayout) return;
    gn->props.put(keel::String::from("RowHeight", imp.mr_), make1xSpanCell(keel::as<keel::usize>(keel::max<keel::i32>(1, rows)), imp.mr_));
    gn->props.put(keel::String::from("ColumnWidth", imp.mr_), make1xSpanCell(keel::as<keel::usize>(keel::max<keel::i32>(1, cols)), imp.mr_));
    gn->version = imp.generation_ + 1;
}

void getUiGridChildSpan(const GraphicsScene &scene, NodeId childId,
                        keel::i32 &rowStart, keel::i32 &rowEnd,
                        keel::i32 &colStart, keel::i32 &colEnd) noexcept
{
    rowStart = 1; rowEnd = 1; colStart = 1; colEnd = 1;
    const auto &imp = UiSceneAccess::impl(scene);
    const GraphicsNode *cn = imp.findNode(childId);
    if (!cn || cn->layoutOptsId == kInvalidNodeId) return;
    const GraphicsNode *on = imp.findNode(cn->layoutOptsId);
    if (!on) return;
    if (const Value *rv = on->props.get("Row"))    parseSpanValue(*rv, rowStart, rowEnd);
    if (const Value *cv = on->props.get("Column")) parseSpanValue(*cv, colStart, colEnd);
}

void computeUiChildrenRectsTopDown(
    const GraphicsScene &scene, NodeId containerId,
    keel::f64 clientW, keel::f64 clientH,
    keel::Array<UiSolvedChildRect> &outRects,
    keel::f64 *outContentW, keel::f64 *outContentH
)
{
    outRects.clear();
    if (outContentW) *outContentW = clientW;
    if (outContentH) *outContentH = clientH;

    const auto &imp = UiSceneAccess::impl(scene);
    const GraphicsNode *cn = imp.findNode(containerId);
    if (!cn) return;
    keel::Allocator *mr = imp.mr_;

    if (cn->classId == ClassId::UiGridLayout) {
        keel::Array<UiTrackSpec> rowSpecs, colSpecs;
        parseUiTrackSpecs(scene.getProperty(containerId, "RowHeight", mr), 2u, rowSpecs);
        parseUiTrackSpecs(scene.getProperty(containerId, "ColumnWidth", mr), 2u, colSpecs);
        const keel::f64 rowGap = scene.getProperty(containerId, "RowSpacing", mr).toScalar();
        const keel::f64 colGap = scene.getProperty(containerId, "ColumnSpacing", mr).toScalar();
        keel::f64 pad[4] = {10.0, 10.0, 10.0, 10.0};
        const Value padV = scene.getProperty(containerId, "Padding", mr);
        if (padV.isNumeric() && padV.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> pv = coerce::viewDouble(padV, scratch);
            for (keel::usize k = 0; k < 4; ++k) pad[k] = pv[k];
        }

        keel::Array<UiGridItemInput> items;
        items.reserve(cn->children.size());
        for (keel::usize i = 0; i < cn->children.size(); ++i) {
            const NodeId chId = cn->children[i];
            const GraphicsNode *ch = imp.findNode(chId);
            if (!ch || !isGridManagedChild(ch->classId)) continue;
            if (scene.hasProperty(chId, "Visible")
                && asciiEqualNoCase(scene.getProperty(chId, "Visible", mr).toString(), "off")) continue;
            UiGridItemInput inp;
            inp.nodeId = chId;
            getUiGridChildSpan(scene, chId, inp.rowStart, inp.rowEnd, inp.colStart, inp.colEnd);
            estimateIntrinsicUiSize(scene, chId, inp.intrinsicW, inp.intrinsicH);
            items.push_back(inp);
        }

        keel::Array<UiRectPx> solved;
        solveUiGridLayout(clientW, clientH, rowSpecs.as_ref(), colSpecs.as_ref(),
                          rowGap, colGap, pad, items.as_ref(), solved, outContentW, outContentH);
        outRects.reserve(items.size());
        for (keel::usize i = 0; i < items.size(); ++i)
            outRects.push_back(UiSolvedChildRect{items[i].nodeId, solved[i]});
        return;
    }

    keel::f64 maxRight = clientW, maxBottom = clientH;
    for (keel::usize i = 0; i < cn->children.size(); ++i) {
        const NodeId chId = cn->children[i];
        const GraphicsNode *ch = imp.findNode(chId);
        if (!ch || !isGridManagedChild(ch->classId)) continue;
        if (scene.hasProperty(chId, "Visible")
            && asciiEqualNoCase(scene.getProperty(chId, "Visible", mr).toString(), "off")) continue;
        if (ch->classId == ClassId::UiGridLayout) {
            outRects.push_back(UiSolvedChildRect{chId, UiRectPx{0.0, 0.0, clientW, clientH}});
            continue;
        }
        keel::f64 left = 10.0, bottom = 10.0, w = 100.0, h = 24.0;
        const bool isNorm = scene.hasProperty(chId, "Units")
            && asciiEqualNoCase(scene.getProperty(chId, "Units", mr).toString(), "normalized");
        if (scene.hasProperty(chId, "Position")) {
            const Value pv = scene.getProperty(chId, "Position", mr);
            if (pv.isNumeric() && pv.numel() >= 4) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> dv = coerce::viewDouble(pv, scratch);
                if (isNorm) {
                    left = dv[0] * clientW; bottom = dv[1] * clientH; w = dv[2] * clientW; h = dv[3] * clientH;
                } else {
                    left = dv[0] - 1.0; bottom = dv[1] - 1.0; w = dv[2]; h = dv[3];
                }
            }
        }
        if (ch->classId == ClassId::UiSlider || ch->classId == ClassId::UiRangeSlider) {
            const keel::String orient = scene.getProperty(chId, "Orientation", mr).toString();
            if (asciiEqualNoCase(orient, "vertical")) w = keel::max(w, 28.0);
            else h = keel::max(h, 24.0);
        }
        const keel::f64 yTop = clientH - (bottom + h);
        outRects.push_back(UiSolvedChildRect{chId, UiRectPx{left, yTop, keel::max(0.0, w), keel::max(0.0, h)}});
        if (left + w > maxRight) maxRight = left + w;
        if (yTop + h > maxBottom) maxBottom = yTop + h;
    }
    if (outContentW) *outContentW = maxRight;
    if (outContentH) *outContentH = maxBottom;
}

Value computeUiNodePositionBottomUp(const GraphicsScene &scene, NodeId nodeId, keel::Allocator *mr)
{
    auto *res = mr ? mr : scene.allocator();
    const NodeId pid = scene.parentOf(nodeId);
    if (pid == kInvalidNodeId || pid == kRootNodeId)
        return detail::makeVec4Local(1.0, 1.0, 100.0, 22.0, res);

    keel::f64 pw = 560.0, ph = 420.0;
    resolveNodeOuterSize(scene, pid, pw, ph);
    keel::f64 cw = pw, ch = ph;
    resolveContainerClientMetrics(scene, pid, pw, ph, cw, ch);

    keel::Array<UiSolvedChildRect> rects;
    computeUiChildrenRectsTopDown(scene, pid, cw, ch, rects);
    for (keel::usize i = 0; i < rects.size(); ++i) {
        if (rects[i].nodeId == nodeId) {
            const UiRectPx &r = rects[i].rectTopDown;
            return detail::makeVec4Local(r.x + 1.0, (ch - (r.y + r.h)) + 1.0, r.w, r.h, res);
        }
    }
    return detail::makeVec4Local(1.0, 1.0, 100.0, 22.0, res);
}

bool isUiTreeNodeExpanded(const GraphicsScene &scene, NodeId nodeId) noexcept
{
    const GraphicsNode *n = UiSceneAccess::impl(scene).findNode(nodeId);
    return n ? n->treeNodeExpanded : false;
}

void setUiTreeNodeExpanded(GraphicsScene &scene, NodeId nodeId, bool expanded)
{
    auto &imp = UiSceneAccess::impl(scene);
    if (GraphicsNode *n = imp.findNode(nodeId)) {
        if (n->treeNodeExpanded != expanded) {
            n->treeNodeExpanded = expanded;
            n->version = imp.generation_ + 1;
            imp.emitEvent(SceneEventKind::PropertyChanged, nodeId, kInvalidNodeId, "Expanded");
        }
    }
}

} // namespace numkit::gfx
