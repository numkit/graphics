/// @file graphics_scene.hpp
/// @ingroup group_graphics
// Model-first Handle Graphics scene graph (DOM) with native Value property
// storage, cascading defaults, paired Mode properties, tree lifecycle, and
// incremental change events. Pimpl-sealed implementation.
#pragma once

#include <keel/array.h>
#include <keel/core.h>
#include <keel/function.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/smart_ptr.h>
#include <keel/string.h>

#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/value.hpp>

namespace numkit { class Engine; }

namespace numkit::gfx {

enum class SceneEventKind : keel::u8 {
    NodeCreated = 0,
    NodeDeleted,
    PropertyChanged,
    Reparented,
    CurrentChanged,
};

struct SceneEvent {
    SceneEventKind kind = SceneEventKind::PropertyChanged;
    NodeId nodeId = kInvalidNodeId;
    NodeId auxId = kInvalidNodeId;
    keel::u64 generation = 0;
    keel::String propName;

    SceneEvent clone(keel::Allocator *alloc = nullptr) const
    {
        return SceneEvent{kind, nodeId, auxId, generation, propName.clone(alloc)};
    }
};

enum class DecorationSlot : keel::u8 {
    Title = 0,
    Subtitle,
    XLabel,
    YLabel,
    YLabelRight,
    ZLabel,
    Legend,
    ColorBar,
};

struct SubplotSlot {
    keel::i32 rows = 0;
    keel::i32 cols = 0;
    keel::i32 index = 0;
};

struct AnimatedLineView {
    keel::ArrayRef<keel::f64> x;
    keel::ArrayRef<keel::f64> y;
    keel::ArrayRef<keel::f64> z;
    bool hasZ = false;
};

struct AxesBoundsFlags {
    bool hasImage = false;
    bool hasNonImage = false;
    bool anyX = false;
    bool anyY = false;
    bool anyZ = false;
    bool anyC = false;
    keel::f64 xMin = 0.0;
    keel::f64 xMax = 0.0;
    keel::f64 yMin = 0.0;
    keel::f64 yMax = 0.0;
    keel::f64 zMin = 0.0;
    keel::f64 zMax = 0.0;
};

class GraphicsScene {
public:
    class SceneCheckpoint {
    public:
        SceneCheckpoint();
        ~SceneCheckpoint();
        SceneCheckpoint(SceneCheckpoint &&) noexcept;
        SceneCheckpoint &operator=(SceneCheckpoint &&) noexcept;
        SceneCheckpoint(const SceneCheckpoint &) = delete;
        SceneCheckpoint &operator=(const SceneCheckpoint &) = delete;

    private:
        friend class GraphicsScene;
        struct State;
        keel::UniquePtr<State> state_;
    };

    explicit GraphicsScene(keel::Allocator *mr = nullptr);
    ~GraphicsScene();

    GraphicsScene(const GraphicsScene &) = delete;
    GraphicsScene &operator=(const GraphicsScene &) = delete;

    keel::Allocator *allocator() const noexcept;

    // ── Node lookup, structural queries & validity ──────────────────────
    NodeId rootId() const noexcept { return kRootNodeId; }
    bool hasNode(NodeId id) const noexcept;
    bool isValidNode(NodeId id) const noexcept;
    ClassId classOf(NodeId id) const noexcept;
    NodeId parentOf(NodeId id) const noexcept;
    keel::ArrayRef<NodeId> childIds(NodeId id) const noexcept;
    keel::i32 figureNumber(NodeId figId) const noexcept;
    keel::u64 nodeVersion(NodeId id) const noexcept;
    NodeId decorationId(NodeId ownerId, DecorationSlot slot) const noexcept;
    NodeId setSuperTitle(NodeId ownerId, keel::StringRef text, keel::Allocator *mr = nullptr);
    NodeId rulerId(NodeId axId, char axisChar) const noexcept;
    char rulerAxisOf(NodeId id) const noexcept;
    NodeId ownerAxesOf(NodeId id) const noexcept;
    SubplotSlot subplotSlotOf(NodeId id) const noexcept;
    void setSubplotSlot(NodeId id, SubplotSlot slot) noexcept;
    bool isFontSizeManual(NodeId id) const noexcept;
    void setFontSizeManual(NodeId id, bool manual) noexcept;
    AxesBoundsFlags axesBoundsFlags(NodeId axId) const noexcept;
    AnimatedLineView animatedLinePointsView(NodeId alId) const noexcept;

    // ── Figure lifecycle ────────────────────────────────────────────────
    NodeId createOrActivateFigure(keel::i32 requestedNumber = 0, bool *createdOut = nullptr);
    NodeId createFigure();
    NodeId findFigureByNumber(keel::i32 number) const noexcept;
    NodeId currentFigureId() const noexcept;
    NodeId ensureCurrentFigure();
    void setCurrentFigure(NodeId figId);
    /// Requests raising `figId` to the foreground when visible, incrementing `figureRaiseSerial()` and `generation()`.
    /// @param figId Target Figure node identifier.
    /// @param forceShowWindow True when invoked via `shg` to surface even if auto-open is disabled.
    void raiseFigure(NodeId figId, bool forceShowWindow = false);
    /// Monotonic counter incremented when a visible figure is created or explicitly raised via `figure(...)` / `shg`.
    /// @return Current figure-raise serial number.
    keel::u64 figureRaiseSerial() const noexcept;
    /// Node ID of the most recently raised visible figure (`kInvalidNodeId` if none or closed).
    /// @return Most recently raised Figure node ID, or `kInvalidNodeId`.
    NodeId lastRaisedFigureId() const noexcept;
    /// Whether the most recent visible figure raise originated from `shg` and should force-show a closed viewer.
    /// @return True if the last raise requested forcing the viewer window open.
    bool lastRaisedForceShow() const noexcept;
    void clearFigure(NodeId figId, bool resetProps = false);
    void closeFigure(NodeId figId, bool force = false);
    void closeAllFigures(bool includeHidden = false, bool force = false);

    // ── Axes, PolarAxes, TiledChartLayout, Decorations ──────────────────
    NodeId createAxes(NodeId parentId = kInvalidNodeId);
    NodeId createPolarAxes(NodeId parentId = kInvalidNodeId);
    NodeId ensureCurrentAxes(NodeId figId = kInvalidNodeId);
    NodeId currentAxesId(NodeId figId = kInvalidNodeId) const noexcept;
    void setCurrentAxes(NodeId axId);
    void clearAxes(NodeId axId, bool resetProps = false);
    void setHoldMode(NodeId axId, keel::StringRef mode);
    bool isHoldOn(NodeId axId) const noexcept;
    void setYYAxisSide(NodeId axId, bool rightSide);

    NodeId createTiledLayout(NodeId figId, keel::i32 rows, keel::i32 cols);
    NodeId nextTile(NodeId tlId, keel::i32 tileNum = 0, keel::i32 rowSpan = 1, keel::i32 colSpan = 1);
    NodeId createOrActivateSubplot(NodeId figId, keel::i32 m, keel::i32 n, keel::i32 p);
    NodeId createOrActivateSubplot(NodeId figId, keel::i32 m, keel::i32 n, keel::ArrayRef<keel::i32> pList);

    NodeId createText(NodeId parentId, keel::f64 x, keel::f64 y, keel::f64 z, keel::StringRef str);
    NodeId setLabelText(NodeId ownerId, keel::StringRef slot, keel::StringRef str);
    NodeId createOrUpdateLegend(NodeId axId, keel::ArrayRef<keel::String> labels);
    NodeId createOrUpdateColorBar(NodeId axId);
    NodeId createConstantLine(NodeId axId, char axisChar, keel::f64 value, keel::StringRef label = {});
    void adjustSubplotsForSuperTitle(NodeId figId, keel::Allocator *mr = nullptr);
    /// Queries the pre-decoration outer slot `[left, bottom, width, height]` when `axId`'s `Position`
    /// was auto-adjusted for outside decorations (`colorbar` / `*outside` `legend`).
    /// @param axId Axes node identifier.
    /// @param outBasePos Receives `[left, bottom, width, height]` in normalized figure units when returning `true`.
    /// @return True if `axId` currently holds an auto-managed pre-decoration base slot; false otherwise.
    bool tryGetBasePosition(NodeId axId, keel::f64 outBasePos[4]) const noexcept;
    void linkAxes(keel::ArrayRef<NodeId> axIds, keel::StringRef mode);
    /// Queries the active `linkaxes` group membership of `axId`, if any.
    /// @param axId Axes node identifier.
    /// @param outGroupId Receives a non-negative 0-based link group index when returning `true` (`-1` otherwise).
    /// @param outLinkX Receives `true` when the group synchronizes X limits.
    /// @param outLinkY Receives `true` when the group synchronizes Y limits.
    /// @return True if `axId` belongs to an active multi-axes link group; false otherwise.
    bool tryGetAxisLinkInfo(NodeId axId, keel::i32 &outGroupId, bool &outLinkX, bool &outLinkY) const noexcept;
    NodeId containingFigure(NodeId id) const noexcept;

    // ── Chart Primitives, Annotations & Live Auto-Limits ────────────────
    static bool isChartClass(ClassId cls) noexcept;
    NodeId prepareAxesForPlot(NodeId axId = kInvalidNodeId, bool resetIfReplace = true, bool is3D = false);
    [[nodiscard]] Value nextSeriesColor(NodeId axId, keel::i32 &seriesIdxOut, keel::Allocator *mr = nullptr);
    NodeId createChartNode(ClassId cls, NodeId parentId = kInvalidNodeId, bool consumeSeriesColor = true);
    void recomputeAxesAutoLimits(NodeId axId, keel::Allocator *mr = nullptr);
    void recomputeBarEndPoints(NodeId axId, keel::Allocator *mr = nullptr);
    void recomputeHistogramBins(NodeId histId, keel::Allocator *mr = nullptr);
    void syncPatchVerticesAndData(NodeId patchId, keel::StringRef changedProp, keel::Allocator *mr = nullptr);
    void animatedLineAddPoints(NodeId alId, const Value &x, const Value &y, const Value *z = nullptr, keel::Allocator *mr = nullptr);
    void animatedLineClearPoints(NodeId alId);
    void animatedLineGetPoints(NodeId alId, Value &xOut, Value &yOut, Value &zOut, bool wantZ, keel::Allocator *mr = nullptr) const;

    // ── Generic tree operations & hierarchy queries ─────────────────────
    using NodeDeleteHookFn = keel::Function<void(NodeId id, const Value &deleteFcn)>;
    void setNodeDeleteHook(NodeDeleteHookFn hook);
    void deleteNode(NodeId id, bool force = false);
    void resetNode(NodeId id);
    void reparentNode(NodeId id, NodeId newParentId);
    NodeId copyNode(NodeId id, NodeId newParentId);
    bool isHandleVisible(NodeId id) const noexcept;
    bool showHiddenHandles() const noexcept;
    keel::Array<NodeId> visibleChildren(NodeId id, keel::Allocator *alloc = nullptr) const;
    keel::Array<NodeId> allChildren(NodeId id, keel::Allocator *alloc = nullptr) const;
    NodeId ancestor(NodeId id, keel::ArrayRef<keel::String> types, bool toplevel) const;

    // ── Property get / set / defaults / struct ──────────────────────────
    [[nodiscard]] Value getProperty(NodeId id, keel::StringRef rawProp, keel::Allocator *mr = nullptr) const;
    void setProperty(NodeId id, keel::StringRef rawProp, const Value &val, keel::Allocator *mr = nullptr);
    void seedProperty(NodeId id, keel::StringRef canonicalProp, Value val, keel::Allocator *mr = nullptr);
    [[nodiscard]] const Value *peekExplicitProperty(NodeId id, keel::StringRef canonicalProp) const noexcept;
    /// Returns a pointer to an explicitly set `default<Class><Prop>` value on node `id`, or `nullptr` if absent.
    /// @param id Node identifier to inspect.
    /// @param rawProp Default property key (e.g. `"DefaultAxesColorOrder"`).
    /// @return Pointer to the stored default value, or `nullptr` if not set on `id` or if `rawProp` is a factory key.
    [[nodiscard]] const Value *peekDefaultProperty(NodeId id, keel::StringRef rawProp) const noexcept;
    [[nodiscard]] Value getAllPropertiesStruct(NodeId id, keel::Allocator *mr = nullptr) const;
    [[nodiscard]] Value getSettableSpec(NodeId id, keel::StringRef rawProp, bool hasProp, keel::Allocator *mr = nullptr) const;
    bool hasProperty(NodeId id, keel::StringRef rawProp) const noexcept;
    keel::f64 fontContainerHeightPt(NodeId id, keel::Allocator *mr = nullptr) const;
    keel::f64 fontSizeInPoints(NodeId id, keel::Allocator *mr = nullptr) const;
    static keel::f64 convertFontSizeUnits(keel::f64 val, keel::StringRef fromUnits, keel::StringRef toUnits, keel::f64 containerHeightPt) noexcept;

    [[nodiscard]] Value makeHandleValue(NodeId id, keel::Allocator *mr = nullptr) const;
    [[nodiscard]] Value makeHandleColumn(keel::ArrayRef<NodeId> ids, keel::Allocator *mr = nullptr) const;
    [[nodiscard]] Value makeEmptyPlaceholder(keel::Allocator *mr = nullptr) const;

    // ── Change log / GUI observer API & snapshot ────────────────────────
    keel::u64 generation() const noexcept;
    keel::Array<SceneEvent> pollEvents(keel::u64 sinceGeneration, keel::Allocator *alloc = nullptr) const;
    void clearEvents();
    void setChangeLogEnabled(bool enabled) noexcept;
    bool changeLogEnabled() const noexcept;

    SceneCheckpoint checkpoint(keel::Allocator *alloc = nullptr) const;
    void restore(const SceneCheckpoint &cp);

private:
    friend struct UiSceneAccess; struct Impl;
    keel::UniquePtr<Impl> impl_;
};

/// Returns (lazily attaching if needed) the GraphicsScene attached to `engine`.
GraphicsScene &scene(Engine &engine);
const GraphicsScene &scene(const Engine &engine);

} // namespace numkit::gfx
