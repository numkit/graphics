/// @file scene_state.hpp
/// Internal scene graph node storage and Pimpl state shared by
/// graphics_scene*.cpp implementation translation units.
#pragma once

#include <keel/array.h>
#include <keel/core.h>
#include <keel/hash_map.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/value/value.hpp>

namespace numkit::gfx {

namespace detail {
struct ScannedAxesBounds;
} // namespace detail

struct GraphicsNode {
    NodeId id = kInvalidNodeId;
    ClassId classId = ClassId::Placeholder;
    NodeId parentId = kInvalidNodeId;
    keel::Array<NodeId> children; // creation order (oldest-first); visibleChildren/allChildren return newest-first
    keel::i32 figureNumber = 0;   // >0 when Figure has IntegerHandle == 'on'
    NodeId themeId = kInvalidNodeId;
    NodeId currentAxesId = kInvalidNodeId;
    NodeId currentObjectId = kInvalidNodeId;

    // Owned sub-objects for Axes / PolarAxes / TiledChartLayout / NumericRuler:
    NodeId ownerAxesId = kInvalidNodeId;
    char rulerAxis = '\0';                 // 'x', 'y', 'Y' (yyaxis right), 'z'
    NodeId xAxisId = kInvalidNodeId;
    NodeId yAxisId = kInvalidNodeId;
    NodeId yAxisRightId = kInvalidNodeId;
    NodeId zAxisId = kInvalidNodeId;
    bool yyRightActive = false;
    NodeId titleId = kInvalidNodeId;
    NodeId subtitleId = kInvalidNodeId;
    NodeId xLabelId = kInvalidNodeId;
    NodeId yLabelId = kInvalidNodeId;
    NodeId yLabelRightId = kInvalidNodeId;
    NodeId zLabelId = kInvalidNodeId;
    NodeId legendId = kInvalidNodeId;
    NodeId colorBarId = kInvalidNodeId;

    // Subplot / TiledChartLayout placement metadata:
    keel::i32 subplotRows = 0;
    keel::i32 subplotCols = 0;
    keel::i32 subplotIdx = 0;
    keel::i32 nextTileIdx = 1;
    keel::i32 tileRow = 0;
    keel::i32 tileCol = 0;
    keel::i32 tileRowSpan = 1;
    keel::i32 tileColSpan = 1;

    // Unshrunk normalized Axes Position before ColorBar / outside Legend adjustments:
    bool hasBasePos = false;
    bool autoFittedPos = false;
    keel::f64 basePos[4] = {0.13, 0.11, 0.775, 0.815};
    bool legendAutoString = true;
    bool fontSizeManual = false;
    bool fontWeightManual = false;
    bool fontNameManual = false;
    bool fontAngleManual = false;
    bool sgShrunk = false;

    // AnimatedLine point buffers:
    keel::Array<keel::f64> animX;
    keel::Array<keel::f64> animY;
    keel::Array<keel::f64> animZ;
    bool animHasZ = false;

    bool deleted = false;
    bool beingDeleted = false;
    bool isUiFigure = false;
    bool isUiAxes = false;
    bool treeNodeExpanded = true;
    NodeId layoutOptsId = kInvalidNodeId;
    NodeId ownerUiNodeId = kInvalidNodeId;
    NodeId contextMenuId = kInvalidNodeId;
    keel::u64 version = 0;

    // Incremental auto-limits cache for Cartesian Axes:
    bool boundsValid = false;
    bool boundsCValid = false;
    keel::usize boundsScannedCount = 0;
    bool boundsAnyX = false;
    bool boundsAnyY = false;
    bool boundsAnyZ = false;
    bool boundsAnyC = false;
    bool boundsHasBaseZero = false;
    bool boundsHasImage = false;
    bool boundsHasNonImage = false;
    keel::f64 boundsXMin = 0.0;
    keel::f64 boundsXMax = 0.0;
    keel::f64 boundsYMin = 0.0;
    keel::f64 boundsYMax = 0.0;
    keel::f64 boundsZMin = 0.0;
    keel::f64 boundsZMax = 0.0;
    keel::f64 boundsCMin = 0.0;
    keel::f64 boundsCMax = 0.0;
    keel::f64 boundsBaseVal = 0.0;

    // Explicitly set property values & inheritable defaults:
    keel::HashMap<keel::String, Value> props;
    keel::HashMap<keel::String, Value> defaults;
};

struct AxisLinkGroup {
    keel::Array<NodeId> axes;
    bool linkX = false;
    bool linkY = false;
};

struct GraphicsScene::SceneCheckpoint::State {
    keel::Array<GraphicsNode> nodes;
    NodeId nextId = 2;
    NodeId currentFigureId = kInvalidNodeId;
    keel::u64 figureRaiseSerial = 0;
    NodeId lastRaisedFigureId = kInvalidNodeId;
    bool lastRaiseForcedShow = false;
    keel::Array<AxisLinkGroup> linkGroups;
};

struct GraphicsScene::Impl {
    GraphicsScene &owner;
    keel::Allocator *mr_ = nullptr;
    keel::HashMap<NodeId, GraphicsNode> nodes_;
    NodeId nextId_ = 2;
    NodeId currentFigureId_ = kInvalidNodeId;
    keel::u64 figureRaiseSerial_ = 0;
    NodeId lastRaisedFigureId_ = kInvalidNodeId;
    bool lastRaiseForcedShow_ = false;
    keel::u64 generation_ = 0;
    bool changeLogEnabled_ = true;
    bool inSyncGuard_ = false;
    bool inTiledRelayout_ = false;
    keel::Array<SceneEvent> events_;
    keel::Array<AxisLinkGroup> linkGroups_;
    NodeDeleteHookFn deleteHook_;
    static constexpr keel::usize kMaxBufferedEvents = 4096;

    Impl(GraphicsScene &o, keel::Allocator *mr)
        : owner(o)
        , mr_(mr ? mr : keel::default_allocator())
        , nodes_(mr_)
        , events_(mr_)
        , linkGroups_(mr_)
    {}

    GraphicsNode *findNode(NodeId id) noexcept;
    const GraphicsNode *findNode(NodeId id) const noexcept;
    NodeId enclosingAxesOf(NodeId id) const noexcept;

    NodeId allocateNode(ClassId cls, NodeId parentId);
    keel::i32 allocateLowestFigureNumber() const noexcept;
    void attachChildFront(NodeId parentId, NodeId childId);
    void detachChild(NodeId parentId, NodeId childId);
    void promoteChildToFront(NodeId parentId, NodeId childId);
    void updateCurrentFigureAfterRemoval();

    bool parseDefaultKey(keel::StringRef raw,
                         bool &isFactoryOut,
                         ClassId &targetClassOut,
                         const PropertySpec *&specOut,
                         keel::String &canonKeyOut) const noexcept;
    [[nodiscard]] Value resolveDefault(NodeId startNode, ClassId targetClass,
                                       const PropertySpec &spec, keel::Allocator *mr = nullptr) const;

    void emitEvent(SceneEventKind kind, NodeId nodeId, NodeId auxId = kInvalidNodeId,
                   keel::StringRef propName = {});
    void syncAxesToRuler(NodeId axId, char axisChar, keel::StringRef axProp, const Value &val,
                         keel::Allocator *mr = nullptr);
    void syncRulerToAxes(NodeId rulerId, keel::StringRef rulerProp, const Value &val,
                         keel::Allocator *mr = nullptr);
    void computeAxesPlotBoxPt(NodeId axId, keel::f64 &plotWOut, keel::f64 &plotHOut,
                              keel::Allocator *mr = nullptr) const;
    [[nodiscard]] Value computeAxesTightInsetNormalized(NodeId axId, keel::Allocator *mr = nullptr) const;
    void recomputeAutoTicksForAxis(NodeId axId, char axisChar, keel::Allocator *mr = nullptr);
    void adjustAxesPositionForDecorations(NodeId axId, keel::Allocator *mr = nullptr);
    void refreshAutoLegendString(NodeId axId, keel::Allocator *mr = nullptr);
    void relayoutTiledLayout(NodeId tlId, keel::Allocator *mr = nullptr);
    void propagateLinkedLimits(NodeId srcAxId, bool isX, const Value &limVal,
                               keel::Allocator *mr = nullptr);
    void updateCurrentAxesAfterRemoval(NodeId figId);

    bool scanAxesDataBounds(NodeId axId, GraphicsNode &ax,
                            detail::ScannedAxesBounds &out, keel::Allocator *res);
    void accumulateBarSeriesBounds(keel::ArrayRef<NodeId> barNodes, bool hasNonBarChart,
                                   detail::ScannedAxesBounds &out, keel::Allocator *res);
    void accumulateAreaSeriesBounds(keel::ArrayRef<NodeId> areaNodes,
                                    detail::ScannedAxesBounds &out, keel::Allocator *res);
};

} // namespace numkit::gfx
