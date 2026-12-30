// src/scene/ui_dom_props.cpp
//
// Dynamic property readers and writers for Phase 4 Handle Graphics UI nodes:
// GridLayoutOptions, SelectedTab, SelectedObject/Buttons, ContextMenu,
// DisplayData, and Items/ItemsData/Value/ValueIndex synchronization.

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
#include <numkit/value/string_ops.hpp>

namespace numkit::gfx {

namespace {

Value validateGridSpanProp(const Value &val, keel::StringRef propName,
                           keel::i32 &maxIdxOut, keel::Allocator *mr)
{
    if (!val.isNumeric() || val.isComplex() || (val.numel() != 1 && val.numel() != 2)) {
        auto msg = keel::format("GridLayoutOptions '{}' must be a positive integer or 2-element [start end] vector.", propName);
        throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidGridSpan");
    }
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> dv = coerce::viewDouble(val, scratch);
    for (keel::usize i = 0; i < dv.size(); ++i) {
        if (!keel::is_finite(dv[i]) || dv[i] < 1.0 || keel::floor(dv[i]) != dv[i]) {
            auto msg = keel::format("GridLayoutOptions '{}' values must be positive integers >= 1.", propName);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidGridSpan");
        }
    }
    if (dv.size() == 1) {
        maxIdxOut = keel::as<keel::i32>(dv[0]);
        return Value::scalar(dv[0], mr);
    }
    if (dv[1] < dv[0]) {
        auto msg = keel::format("GridLayoutOptions '{}' [start end] must satisfy start <= end.", propName);
        throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidGridSpan");
    }
    maxIdxOut = keel::as<keel::i32>(dv[1]);
    Value out = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    out.dataMut<keel::f64>()[0] = dv[0];
    out.dataMut<keel::f64>()[1] = dv[1];
    return out;
}

Value normalizeCellStrItems(const Value &v, keel::StringRef propName, keel::Allocator *mr)
{
    if (v.isCell()) {
        const keel::usize n = v.numel();
        Value out = cells::create(1, n, mr);
        for (keel::usize i = 0; i < n; ++i) {
            const Value &el = cells::at(v, i);
            if (!el.isText()) {
                auto msg = keel::format("Property '{}' cell elements must be character vectors or strings.", propName);
                throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidItems");
            }
            cells::atMut(out, i) = Value::fromString(el.toString(), mr);
        }
        return out;
    }
    if (v.isString()) {
        const keel::usize n = v.numel();
        Value out = cells::create(1, n, mr);
        for (keel::usize i = 0; i < n; ++i) {
            const keel::StringRef s = strings::isMissing(v, i) ? keel::StringRef("") : strings::elemRef(v, i);
            cells::atMut(out, i) = Value::fromString(s, mr);
        }
        return out;
    }
    if (v.isChar()) {
        if (v.isEmpty())
            return cells::create(1, 0, mr);
        Value out = cells::create(1, 1, mr);
        cells::atMut(out, 0) = Value::fromString(v.toString(), mr);
        return out;
    }
    auto msg = keel::format("Property '{}' must be a cell array of character vectors or string array.", propName);
    throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidItems");
}

Value itemDataOrTextAt(const Value &itemsCell, const Value &itemsData, keel::usize idx0, keel::Allocator *mr)
{
    if (!itemsData.isEmpty() && idx0 < itemsData.numel()) {
        if (itemsData.isCell())
            return cells::at(itemsData, idx0);
        if (itemsData.isString())
            return Value::fromString(strings::elemRef(itemsData, idx0), mr);
        if (itemsData.isNumeric() && !itemsData.isComplex()) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::f64 d = coerce::viewDouble(itemsData, scratch)[idx0];
            return Value::scalar(d, mr);
        }
    }
    if (itemsCell.isCell() && idx0 < itemsCell.numel())
        return cells::at(itemsCell, idx0);
    return Value::fromString("", mr);
}

bool valuesEqualForItemsMatch(const Value &a, const Value &b)
{
    if (a.isText() && b.isText())
        return a.toString() == b.toString();
    if (a.isNumeric() && !a.isComplex() && b.isNumeric() && !b.isComplex()
        && a.numel() == 1 && b.numel() == 1) {
        return a.toScalar() == b.toScalar();
    }
    if (a.isLogical() && b.isLogical() && a.numel() == 1 && b.numel() == 1)
        return a.logicalSpan().data()[0] == b.logicalSpan().data()[0];
    if (a.isObject() && b.isObject() && objects::count(a) == 1 && objects::count(b) == 1)
        return objects::stateConst(a) == objects::stateConst(b);
    return false;
}

} // namespace

namespace detail {

void extendUiGridTrackCellIfNeeded(GraphicsNode &gridNode, keel::StringRef propName,
                                   keel::usize minCount, keel::Allocator *mr)
{
    keel::Array<UiTrackSpec> specs;
    const Value *cur = gridNode.props.get(propName);
    if (cur)
        parseUiTrackSpecs(*cur, 2u, specs);
    else
        specs.resize(2u, UiTrackSpec{UiTrackKind::Weighted, 1.0});

    if (minCount <= specs.size())
        return;

    Value nextCell = cells::create(1, minCount, mr);
    for (keel::usize i = 0; i < minCount; ++i) {
        if (cur && cur->isCell() && i < cur->numel()) {
            cells::atMut(nextCell, i) = cells::at(*cur, i);
        } else if (i < specs.size()) {
            if (specs[i].kind == UiTrackKind::Fit)
                cells::atMut(nextCell, i) = Value::fromString("fit", mr);
            else if (specs[i].kind == UiTrackKind::FixedPx)
                cells::atMut(nextCell, i) = Value::scalar(specs[i].value, mr);
            else
                cells::atMut(nextCell, i) = Value::fromString(keel::format("{}x", specs[i].value), mr);
        } else {
            cells::atMut(nextCell, i) = Value::fromString("1x", mr);
        }
    }
    gridNode.props.put(keel::String::from(propName, mr), keel::move(nextCell));
}

bool tryGetUiDynamicProperty(const GraphicsScene &scene, const GraphicsNode &n,
                             keel::StringRef prop, Value &out, keel::Allocator *mr)
{
    const auto &imp = UiSceneAccess::impl(scene);
    auto *res = mr ? mr : imp.mr_;

    if (prop == "ContextMenu") {
        if (n.contextMenuId != kInvalidNodeId && imp.findNode(n.contextMenuId) != nullptr)
            out = scene.makeHandleValue(n.contextMenuId, res);
        else
            out = scene.makeEmptyPlaceholder(res);
        return true;
    }

    if (prop == "Layout") {
        const GraphicsNode *par = imp.findNode(n.parentId);
        if (par && par->classId == ClassId::UiGridLayout
            && n.layoutOptsId != kInvalidNodeId && imp.findNode(n.layoutOptsId) != nullptr) {
            out = scene.makeHandleValue(n.layoutOptsId, res);
        } else {
            keel::Array<keel::Arc<ObjectState>> emptyStates(res);
            out = objects::createArray("matlab.ui.layout.GridLayoutOptions",
                                       Dims(keel::usize(0), keel::usize(0)),
                                       keel::move(emptyStates), /*isHandle=*/true, res);
        }
        return true;
    }

    if ((prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition")
        && n.parentId != kInvalidNodeId && scene.classOf(n.parentId) == ClassId::UiGridLayout) {
        out = computeUiNodePositionBottomUp(scene, n.id, res);
        return true;
    }

    if (n.classId == ClassId::UiTabGroup && prop == "SelectedTab") {
        if (const Value *sv = n.props.get("SelectedTab")) {
            const NodeId tid = graphicsHandleIdOf(*sv);
            if (tid > 0 && imp.findNode(tid) != nullptr && scene.parentOf(tid) == n.id) {
                out = scene.makeHandleValue(tid, res);
                return true;
            }
        }
        for (keel::usize i = 0; i < n.children.size(); ++i) {
            if (scene.classOf(n.children[i]) == ClassId::UiTab) {
                out = scene.makeHandleValue(n.children[i], res);
                return true;
            }
        }
        out = scene.makeEmptyPlaceholder(res);
        return true;
    }

    if (n.classId == ClassId::UiButtonGroup) {
        if (prop == "Buttons") {
            keel::Array<NodeId> btns(res);
            for (keel::usize i = n.children.size(); i > 0; --i) {
                const NodeId cid = n.children[i - 1];
                const ClassId ccls = scene.classOf(cid);
                if (ccls == ClassId::UiRadioButton || ccls == ClassId::UiToggleButton || ccls == ClassId::UiStateButton)
                    btns.push_back(cid);
            }
            out = scene.makeHandleColumn(btns.as_ref(), res);
            return true;
        }
        if (prop == "SelectedObject") {
            if (const Value *sv = n.props.get("SelectedObject")) {
                const NodeId bid = graphicsHandleIdOf(*sv);
                if (bid > 0 && imp.findNode(bid) != nullptr && scene.parentOf(bid) == n.id) {
                    out = scene.makeHandleValue(bid, res);
                    return true;
                }
            }
            out = scene.makeEmptyPlaceholder(res);
            return true;
        }
    }

    if (n.classId == ClassId::UiTable && prop == "DisplayData") {
        out = scene.getProperty(n.id, "Data", res);
        return true;
    }

    if ((n.classId == ClassId::UiTree || n.classId == ClassId::UiCheckBoxTree)
        && (prop == "SelectedNodes" || prop == "CheckedNodes")) {
        if (const Value *sv = n.props.get(prop)) {
            out = *sv;
        } else {
            keel::Array<keel::Arc<ObjectState>> emptyStates(res);
            out = objects::createArray("matlab.ui.container.TreeNode",
                                       Dims(keel::usize(0), keel::usize(0)),
                                       keel::move(emptyStates), /*isHandle=*/true, res);
        }
        return true;
    }

    return false;
}

bool trySetUiDynamicProperty(GraphicsScene &scene, GraphicsNode &n,
                             keel::StringRef prop, const Value &val, keel::Allocator *mr)
{
    auto &imp = UiSceneAccess::impl(scene);
    auto *res = mr ? mr : imp.mr_;

    if (prop == "ContextMenu") {
        if (val.isEmpty() || graphicsHandleIdOf(val) == kPlaceholderNodeId) {
            n.contextMenuId = kInvalidNodeId;
        } else {
            const NodeId cmId = graphicsHandleIdOf(val);
            if (cmId <= 0 || scene.classOf(cmId) != ClassId::UiContextMenu) {
                throw Error("ContextMenu must be a matlab.ui.container.ContextMenu object or empty.",
                            0, 0, "set", "", "numkit:graphics:InvalidContextMenu");
            }
            n.contextMenuId = cmId;
        }
        n.version = imp.generation_ + 1;
        imp.emitEvent(SceneEventKind::PropertyChanged, n.id, kInvalidNodeId, "ContextMenu");
        return true;
    }

    if (prop == "Layout") {
        if (val.isObject() && graphicsHandleIdOf(val) == n.layoutOptsId)
            return true;
        throw Error("Property 'Layout' cannot be replaced directly; modify comp.Layout.Row or comp.Layout.Column.",
                    0, 0, "set", "", "numkit:graphics:InvalidLayout");
    }

    if (n.classId == ClassId::UiGridLayoutOptions && (prop == "Row" || prop == "Column")) {
        keel::i32 maxIdx = 1;
        Value norm = validateGridSpanProp(val, prop, maxIdx, imp.mr_);
        n.props.put(keel::String::from(prop, imp.mr_), keel::move(norm));
        n.version = imp.generation_ + 1;
        if (const GraphicsNode *owner = imp.findNode(n.ownerUiNodeId)) {
            if (GraphicsNode *grid = imp.findNode(owner->parentId);
                grid && grid->classId == ClassId::UiGridLayout) {
                extendUiGridTrackCellIfNeeded(*grid, prop == "Row" ? "RowHeight" : "ColumnWidth",
                                              keel::as<keel::usize>(maxIdx), imp.mr_);
                grid->version = imp.generation_ + 1;
                imp.emitEvent(SceneEventKind::PropertyChanged, grid->id, owner->id, prop);
            }
        }
        return true;
    }

    if (n.classId == ClassId::UiGridLayout && (prop == "RowHeight" || prop == "ColumnWidth")) {
        keel::Array<UiTrackSpec> specs;
        parseUiTrackSpecs(val, 0u, specs);
        if (specs.empty()) {
            auto msg = keel::format("Property '{}' must specify at least one valid track ('fit', pixels, or 'Nx').", prop);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidGridTrack");
        }
        Value cellOut = cells::create(1, specs.size(), imp.mr_);
        for (keel::usize i = 0; i < specs.size(); ++i) {
            if (specs[i].kind == UiTrackKind::Fit)
                cells::atMut(cellOut, i) = Value::fromString("fit", imp.mr_);
            else if (specs[i].kind == UiTrackKind::FixedPx)
                cells::atMut(cellOut, i) = Value::scalar(specs[i].value, imp.mr_);
            else
                cells::atMut(cellOut, i) = Value::fromString(keel::format("{}x", specs[i].value), imp.mr_);
        }
        n.props.put(keel::String::from(prop, imp.mr_), keel::move(cellOut));
        n.version = imp.generation_ + 1;
        imp.emitEvent(SceneEventKind::PropertyChanged, n.id, kInvalidNodeId, prop);
        return true;
    }

    if (n.classId == ClassId::UiTabGroup && prop == "SelectedTab") {
        if (val.isEmpty() || graphicsHandleIdOf(val) == kPlaceholderNodeId) {
            n.props.remove("SelectedTab");
        } else {
            const NodeId tid = graphicsHandleIdOf(val);
            if (tid <= 0 || scene.classOf(tid) != ClassId::UiTab || scene.parentOf(tid) != n.id) {
                throw Error("SelectedTab must be a Tab child of this TabGroup.",
                            0, 0, "set", "", "numkit:graphics:InvalidSelectedTab");
            }
            n.props.put(keel::String::from("SelectedTab", imp.mr_), scene.makeHandleValue(tid, imp.mr_));
        }
        n.version = imp.generation_ + 1;
        imp.emitEvent(SceneEventKind::PropertyChanged, n.id, kInvalidNodeId, "SelectedTab");
        return true;
    }

    if (n.classId == ClassId::UiButtonGroup && prop == "SelectedObject") {
        const NodeId bid = graphicsHandleIdOf(val);
        if (bid <= 0 || scene.parentOf(bid) != n.id) {
            throw Error("SelectedObject must be a child button of this ButtonGroup.",
                        0, 0, "set", "", "numkit:graphics:InvalidSelectedObject");
        }
        for (keel::usize i = 0; i < n.children.size(); ++i) {
            const NodeId cid = n.children[i];
            if (GraphicsNode *cn = imp.findNode(cid);
                cn && (cn->classId == ClassId::UiRadioButton || cn->classId == ClassId::UiToggleButton || cn->classId == ClassId::UiStateButton)) {
                cn->props.put(keel::String::from("Value", imp.mr_), Value::logicalScalar(cid == bid, imp.mr_));
                cn->version = imp.generation_ + 1;
            }
        }
        n.props.put(keel::String::from("SelectedObject", imp.mr_), scene.makeHandleValue(bid, imp.mr_));
        n.version = imp.generation_ + 1;
        imp.emitEvent(SceneEventKind::PropertyChanged, n.id, bid, "SelectedObject");
        return true;
    }

    if ((n.classId == ClassId::UiRadioButton || n.classId == ClassId::UiToggleButton || n.classId == ClassId::UiStateButton)
        && prop == "Value" && scene.classOf(n.parentId) == ClassId::UiButtonGroup) {
        const PropertySpec *vSpec = schemaFor(n.classId).findExact("Value");
        const Value bVal = validatePropValue(*vSpec, val, imp.mr_);
        const bool on = bVal.logicalSpan().data()[0] != 0;
        n.props.put(keel::String::from("Value", imp.mr_), bVal);
        n.version = imp.generation_ + 1;
        if (on) {
            if (GraphicsNode *bg = imp.findNode(n.parentId)) {
                for (keel::usize i = 0; i < bg->children.size(); ++i) {
                    const NodeId sib = bg->children[i];
                    if (sib == n.id) continue;
                    if (GraphicsNode *sn = imp.findNode(sib);
                        sn && (sn->classId == ClassId::UiRadioButton || sn->classId == ClassId::UiToggleButton || sn->classId == ClassId::UiStateButton)) {
                        sn->props.put(keel::String::from("Value", imp.mr_), Value::logicalScalar(false, imp.mr_));
                        sn->version = imp.generation_ + 1;
                    }
                }
                bg->props.put(keel::String::from("SelectedObject", imp.mr_), scene.makeHandleValue(n.id, imp.mr_));
                bg->version = imp.generation_ + 1;
            }
        }
        imp.emitEvent(SceneEventKind::PropertyChanged, n.id, kInvalidNodeId, "Value");
        return true;
    }

    const bool isItemsCtrl = (n.classId == ClassId::UiDropDown || n.classId == ClassId::UiListBox
                              || n.classId == ClassId::UiSwitch || n.classId == ClassId::UiToggleSwitch
                              || n.classId == ClassId::UiRockerSwitch);
    if (isItemsCtrl && (prop == "Items" || prop == "ItemsData" || prop == "Value" || prop == "ValueIndex")) {
        const NodeId nid = n.id;
        if (prop == "Items") {
            Value itemsCell = normalizeCellStrItems(val, "Items", imp.mr_);
            if ((n.classId == ClassId::UiSwitch || n.classId == ClassId::UiToggleSwitch
                 || n.classId == ClassId::UiRockerSwitch) && itemsCell.numel() != 2) {
                throw Error("Switch 'Items' must have exactly 2 elements.",
                            0, 0, "set", "", "numkit:graphics:InvalidItems");
            }
            n.props.put(keel::String::from("Items", imp.mr_), itemsCell);
            const Value itemsData = scene.getProperty(nid, "ItemsData", res);
            if (itemsCell.numel() == 0) {
                n.props.put(keel::String::from("Value", imp.mr_), cells::create(1, 0, imp.mr_));
                n.props.put(keel::String::from("ValueIndex", imp.mr_), Value::matrix(0, 0, ValueType::DOUBLE, imp.mr_));
            } else {
                keel::usize curIdx0 = 0;
                const Value curVal = scene.getProperty(nid, "Value", res);
                for (keel::usize k = 0; k < itemsCell.numel(); ++k) {
                    if (valuesEqualForItemsMatch(curVal, itemDataOrTextAt(itemsCell, itemsData, k, res))) {
                        curIdx0 = k;
                        break;
                    }
                }
                n.props.put(keel::String::from("Value", imp.mr_), itemDataOrTextAt(itemsCell, itemsData, curIdx0, imp.mr_));
                if (scene.hasProperty(nid, "ValueIndex"))
                    n.props.put(keel::String::from("ValueIndex", imp.mr_), Value::scalar(keel::as<keel::f64>(curIdx0 + 1), imp.mr_));
            }
        } else if (prop == "ItemsData") {
            n.props.put(keel::String::from("ItemsData", imp.mr_), val);
            const Value itemsCell = scene.getProperty(nid, "Items", res);
            keel::usize idx0 = 0;
            if (scene.hasProperty(nid, "ValueIndex")) {
                const Value vi = scene.getProperty(nid, "ValueIndex", res);
                if (vi.isNumeric() && vi.numel() >= 1) {
                    const keel::i64 k = keel::as<keel::i64>(vi.toScalar());
                    if (k >= 1 && keel::as<keel::usize>(k) <= itemsCell.numel())
                        idx0 = keel::as<keel::usize>(k - 1);
                }
            }
            if (itemsCell.numel() > 0)
                n.props.put(keel::String::from("Value", imp.mr_), itemDataOrTextAt(itemsCell, val, idx0, imp.mr_));
        } else if (prop == "ValueIndex") {
            const Value itemsCell = scene.getProperty(nid, "Items", res);
            const Value itemsData = scene.getProperty(nid, "ItemsData", res);
            if (val.isEmpty() && n.classId == ClassId::UiListBox) {
                n.props.put(keel::String::from("ValueIndex", imp.mr_), Value::matrix(1, 0, ValueType::DOUBLE, imp.mr_));
                n.props.put(keel::String::from("Value", imp.mr_), cells::create(1, 0, imp.mr_));
            } else {
                if (!val.isNumeric() || val.isComplex() || val.numel() < 1) {
                    throw Error("ValueIndex must be a positive integer index into Items.",
                                0, 0, "set", "", "numkit:graphics:InvalidValueIndex");
                }
                const keel::f64 d = val.toScalar();
                const keel::i64 idx1 = keel::as<keel::i64>(d);
                if (!keel::is_finite(d) || keel::floor(d) != d || idx1 < 1
                    || keel::as<keel::usize>(idx1) > itemsCell.numel()) {
                    throw Error("ValueIndex is out of range for Items.",
                                0, 0, "set", "", "numkit:graphics:InvalidValueIndex");
                }
                const keel::usize idx0 = keel::as<keel::usize>(idx1 - 1);
                n.props.put(keel::String::from("ValueIndex", imp.mr_), Value::scalar(keel::as<keel::f64>(idx1), imp.mr_));
                n.props.put(keel::String::from("Value", imp.mr_), itemDataOrTextAt(itemsCell, itemsData, idx0, imp.mr_));
            }
        } else if (prop == "Value") {
            const Value itemsCell = scene.getProperty(nid, "Items", res);
            const Value itemsData = scene.getProperty(nid, "ItemsData", res);
            bool found = false;
            keel::usize hitIdx0 = 0;
            for (keel::usize k = 0; k < itemsCell.numel(); ++k) {
                if (valuesEqualForItemsMatch(val, itemDataOrTextAt(itemsCell, itemsData, k, res))) {
                    found = true;
                    hitIdx0 = k;
                    break;
                }
            }
            if (!found) {
                const bool editableDd = (n.classId == ClassId::UiDropDown
                                         && asciiEqualNoCase(scene.getProperty(nid, "Editable", res).toString(), "on")
                                         && val.isText());
                const bool emptyMultiLb = (n.classId == ClassId::UiListBox && val.isCell() && val.isEmpty());
                if (editableDd) {
                    n.props.put(keel::String::from("Value", imp.mr_), Value::fromString(val.toString(), imp.mr_));
                    n.props.put(keel::String::from("ValueIndex", imp.mr_), Value::matrix(0, 0, ValueType::DOUBLE, imp.mr_));
                } else if (emptyMultiLb) {
                    n.props.put(keel::String::from("Value", imp.mr_), cells::create(1, 0, imp.mr_));
                    n.props.put(keel::String::from("ValueIndex", imp.mr_), Value::matrix(1, 0, ValueType::DOUBLE, imp.mr_));
                } else {
                    throw Error("'Value' must match an element of 'Items' (or 'ItemsData').",
                                0, 0, "set", "", "numkit:graphics:InvalidValue");
                }
            } else {
                n.props.put(keel::String::from("Value", imp.mr_), itemDataOrTextAt(itemsCell, itemsData, hitIdx0, imp.mr_));
                if (scene.hasProperty(nid, "ValueIndex"))
                    n.props.put(keel::String::from("ValueIndex", imp.mr_), Value::scalar(keel::as<keel::f64>(hitIdx0 + 1), imp.mr_));
            }
        }
        n.version = imp.generation_ + 1;
        imp.emitEvent(SceneEventKind::PropertyChanged, n.id, kInvalidNodeId, prop);
        return true;
    }

    return false;
}

} // namespace detail
} // namespace numkit::gfx
