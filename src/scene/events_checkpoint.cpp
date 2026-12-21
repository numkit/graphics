// src/graphics/scene_events_checkpoint.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_internal.hpp"
#include <numkit/value/error.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx {

GraphicsScene::SceneCheckpoint::SceneCheckpoint() = default;
GraphicsScene::SceneCheckpoint::~SceneCheckpoint() = default;
GraphicsScene::SceneCheckpoint::SceneCheckpoint(SceneCheckpoint &&) noexcept = default;
GraphicsScene::SceneCheckpoint &GraphicsScene::SceneCheckpoint::operator=(SceneCheckpoint &&) noexcept = default;


keel::u64 GraphicsScene::generation() const noexcept
{
    return impl_->generation_;
}

void GraphicsScene::setChangeLogEnabled(bool enabled) noexcept
{
    impl_->changeLogEnabled_ = enabled;
}

bool GraphicsScene::changeLogEnabled() const noexcept
{
    return impl_->changeLogEnabled_;
}


void GraphicsScene::Impl::emitEvent(SceneEventKind kind, NodeId nodeId, NodeId auxId,
                              keel::StringRef propName)
{
    ++generation_;
    if (!changeLogEnabled_)
        return;
    if (events_.size() >= kMaxBufferedEvents) {
        // Keep the newest half to bound memory when no GUI polls events.
        const keel::usize drop = kMaxBufferedEvents / 2;
        keel::Array<SceneEvent> trimmed(mr_);
        trimmed.reserve(events_.size() - drop + 1);
        for (keel::usize i = drop; i < events_.size(); ++i)
            trimmed.push_back(keel::move(events_[i]));
        events_ = keel::move(trimmed);
    }
    SceneEvent ev;
    ev.kind = kind;
    ev.nodeId = nodeId;
    ev.auxId = auxId;
    ev.generation = generation_;
    if (!propName.empty())
        ev.propName = keel::String::from(propName, mr_);
    events_.push_back(keel::move(ev));
}


keel::Array<SceneEvent> GraphicsScene::pollEvents(keel::u64 sinceGeneration,
                                                  keel::Allocator *alloc) const
{
    auto *a = alloc ? alloc : impl_->mr_;
    keel::Array<SceneEvent> out(a);
    for (const auto &ev : impl_->events_) {
        if (ev.generation > sinceGeneration)
            out.push_back(ev.clone(a));
    }
    return out;
}

void GraphicsScene::clearEvents()
{
    impl_->events_.clear();
}

GraphicsScene::SceneCheckpoint GraphicsScene::checkpoint(keel::Allocator *alloc) const
{
    auto *a = alloc ? alloc : impl_->mr_;
    SceneCheckpoint cp;
    cp.state_ = keel::make_unique<SceneCheckpoint::State>();
    auto &st = *cp.state_;
    st.nextId = impl_->nextId_;
    st.currentFigureId = impl_->currentFigureId_;
    st.figureRaiseSerial = impl_->figureRaiseSerial_;
    st.lastRaisedFigureId = impl_->lastRaisedFigureId_;
    st.lastRaiseForcedShow = impl_->lastRaiseForcedShow_;
    st.nodes = keel::Array<GraphicsNode>(a);
    st.nodes.reserve(impl_->nodes_.size());
    for (const auto &kv : impl_->nodes_) {
        const GraphicsNode &src = kv.value;
        GraphicsNode dst;
        dst.id = src.id;
        dst.classId = src.classId;
        dst.parentId = src.parentId;
        dst.children = src.children.clone(a);
        dst.figureNumber = src.figureNumber;
        dst.themeId = src.themeId;
        dst.currentAxesId = src.currentAxesId;
        dst.currentObjectId = src.currentObjectId;
        dst.ownerAxesId = src.ownerAxesId;
        dst.rulerAxis = src.rulerAxis;
        dst.xAxisId = src.xAxisId;
        dst.yAxisId = src.yAxisId;
        dst.yAxisRightId = src.yAxisRightId;
        dst.zAxisId = src.zAxisId;
        dst.yyRightActive = src.yyRightActive;
        dst.titleId = src.titleId;
        dst.subtitleId = src.subtitleId;
        dst.xLabelId = src.xLabelId;
        dst.yLabelId = src.yLabelId;
        dst.yLabelRightId = src.yLabelRightId;
        dst.zLabelId = src.zLabelId;
        dst.legendId = src.legendId;
        dst.colorBarId = src.colorBarId;
        dst.subplotRows = src.subplotRows;
        dst.subplotCols = src.subplotCols;
        dst.subplotIdx = src.subplotIdx;
        dst.nextTileIdx = src.nextTileIdx;
        dst.tileRow = src.tileRow;
        dst.tileCol = src.tileCol;
        dst.tileRowSpan = src.tileRowSpan;
        dst.tileColSpan = src.tileColSpan;
        dst.hasBasePos = src.hasBasePos;
        dst.autoFittedPos = src.autoFittedPos;
        for (keel::usize bi = 0; bi < 4; ++bi)
            dst.basePos[bi] = src.basePos[bi];
        dst.legendAutoString = src.legendAutoString;
        dst.fontSizeManual = src.fontSizeManual;
        dst.fontWeightManual = src.fontWeightManual;
        dst.fontNameManual = src.fontNameManual;
        dst.fontAngleManual = src.fontAngleManual;
        dst.sgShrunk = src.sgShrunk;
        dst.animX = src.animX.clone(a);
        dst.animY = src.animY.clone(a);
        dst.animZ = src.animZ.clone(a);
        dst.animHasZ = src.animHasZ;
        dst.deleted = src.deleted;
        dst.beingDeleted = src.beingDeleted;
        dst.version = src.version;
        for (const auto &pkv : src.props)
            dst.props.put(pkv.key.clone(a), pkv.value);
        for (const auto &dkv : src.defaults)
            dst.defaults.put(dkv.key.clone(a), dkv.value);
        st.nodes.push_back(keel::move(dst));
    }
    st.linkGroups = keel::Array<AxisLinkGroup>(a);
    st.linkGroups.reserve(impl_->linkGroups_.size());
    for (const auto &g : impl_->linkGroups_) {
        AxisLinkGroup cg;
        cg.axes = g.axes.clone(a);
        cg.linkX = g.linkX;
        cg.linkY = g.linkY;
        st.linkGroups.push_back(keel::move(cg));
    }
    return cp;
}

void GraphicsScene::restore(const SceneCheckpoint &cp)
{
    if (!cp.state_)
        return;
    const auto &st = *cp.state_;
    impl_->nodes_.clear();
    for (const auto &src : st.nodes) {
        GraphicsNode dst;
        dst.id = src.id;
        dst.classId = src.classId;
        dst.parentId = src.parentId;
        dst.children = src.children.clone(impl_->mr_);
        dst.figureNumber = src.figureNumber;
        dst.themeId = src.themeId;
        dst.currentAxesId = src.currentAxesId;
        dst.currentObjectId = src.currentObjectId;
        dst.ownerAxesId = src.ownerAxesId;
        dst.rulerAxis = src.rulerAxis;
        dst.xAxisId = src.xAxisId;
        dst.yAxisId = src.yAxisId;
        dst.yAxisRightId = src.yAxisRightId;
        dst.zAxisId = src.zAxisId;
        dst.yyRightActive = src.yyRightActive;
        dst.titleId = src.titleId;
        dst.subtitleId = src.subtitleId;
        dst.xLabelId = src.xLabelId;
        dst.yLabelId = src.yLabelId;
        dst.yLabelRightId = src.yLabelRightId;
        dst.zLabelId = src.zLabelId;
        dst.legendId = src.legendId;
        dst.colorBarId = src.colorBarId;
        dst.subplotRows = src.subplotRows;
        dst.subplotCols = src.subplotCols;
        dst.subplotIdx = src.subplotIdx;
        dst.nextTileIdx = src.nextTileIdx;
        dst.tileRow = src.tileRow;
        dst.tileCol = src.tileCol;
        dst.tileRowSpan = src.tileRowSpan;
        dst.tileColSpan = src.tileColSpan;
        dst.hasBasePos = src.hasBasePos;
        dst.autoFittedPos = src.autoFittedPos;
        for (keel::usize bi = 0; bi < 4; ++bi)
            dst.basePos[bi] = src.basePos[bi];
        dst.legendAutoString = src.legendAutoString;
        dst.fontSizeManual = src.fontSizeManual;
        dst.fontWeightManual = src.fontWeightManual;
        dst.fontNameManual = src.fontNameManual;
        dst.fontAngleManual = src.fontAngleManual;
        dst.sgShrunk = src.sgShrunk;
        dst.animX = src.animX.clone(impl_->mr_);
        dst.animY = src.animY.clone(impl_->mr_);
        dst.animZ = src.animZ.clone(impl_->mr_);
        dst.animHasZ = src.animHasZ;
        dst.deleted = src.deleted;
        dst.beingDeleted = src.beingDeleted;
        dst.version = src.version;
        for (const auto &pkv : src.props)
            dst.props.put(pkv.key.clone(impl_->mr_), pkv.value);
        for (const auto &dkv : src.defaults)
            dst.defaults.put(dkv.key.clone(impl_->mr_), dkv.value);
        impl_->nodes_.put(dst.id, keel::move(dst));
    }
    impl_->nextId_ = st.nextId;
    impl_->currentFigureId_ = st.currentFigureId;
    impl_->figureRaiseSerial_ = st.figureRaiseSerial;
    impl_->lastRaisedFigureId_ = st.lastRaisedFigureId;
    impl_->lastRaiseForcedShow_ = st.lastRaiseForcedShow;
    impl_->linkGroups_.clear();
    impl_->linkGroups_.reserve(st.linkGroups.size());
    for (const auto &g : st.linkGroups) {
        AxisLinkGroup cg;
        cg.axes = g.axes.clone(impl_->mr_);
        cg.linkX = g.linkX;
        cg.linkY = g.linkY;
        impl_->linkGroups_.push_back(keel::move(cg));
    }
    impl_->emitEvent(SceneEventKind::CurrentChanged, kRootNodeId, impl_->currentFigureId_, "*");
}

} // namespace numkit::gfx
