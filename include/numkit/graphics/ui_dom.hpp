/// @file ui_dom.hpp
/// @ingroup group_graphics
// Pure-Keel 2D GridLayout track solver and Handle Graphics UI DOM operations (zero GuiKit dependency).
#pragma once

#include <keel/array.h>
#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>

#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/graphics/property_schema.hpp>

namespace numkit::gfx {

enum class UiTrackKind : keel::u8 {
    FixedPx = 0,
    Fit,
    Weighted,
};

struct UiTrackSpec {
    UiTrackKind kind = UiTrackKind::Weighted;
    keel::f64 value = 1.0; // pixels for FixedPx; weight (>0) for Weighted
};

struct UiGridItemInput {
    NodeId nodeId = kInvalidNodeId;
    keel::i32 rowStart = 1; // 1-based inclusive
    keel::i32 rowEnd = 1;   // 1-based inclusive
    keel::i32 colStart = 1; // 1-based inclusive
    keel::i32 colEnd = 1;   // 1-based inclusive
    keel::f64 intrinsicW = 80.0;
    keel::f64 intrinsicH = 26.0;
};

struct UiRectPx {
    keel::f64 x = 0.0;
    keel::f64 y = 0.0;
    keel::f64 w = 0.0;
    keel::f64 h = 0.0;
};

struct UiSolvedChildRect {
    NodeId nodeId = kInvalidNodeId;
    UiRectPx rectTopDown{};
};

/// Solves a 2D `uigridlayout` container in top-down pixel coordinates (`(0,0)` = top-left of container).
/// `paddingLBRT` follows `[left, bottom, right, top]` convention.
void solveUiGridLayout(
    keel::f64 containerW,
    keel::f64 containerH,
    keel::ArrayRef<UiTrackSpec> rows,
    keel::ArrayRef<UiTrackSpec> cols,
    keel::f64 rowSpacing,
    keel::f64 colSpacing,
    const keel::f64 paddingLBRT[4],
    keel::ArrayRef<UiGridItemInput> items,
    keel::Array<UiRectPx> &outItemRects,
    keel::f64 *outContentW = nullptr,
    keel::f64 *outContentH = nullptr
);

/// Parses a `RowHeight` / `ColumnWidth` cell/string Value into `UiTrackSpec` entries.
void parseUiTrackSpecs(const Value &trackVal, keel::usize fallbackCount, keel::Array<UiTrackSpec> &outSpecs);

[[nodiscard]] bool isUiFigure(const GraphicsScene &scene, NodeId figId) noexcept;
[[nodiscard]] bool isUiAxes(const GraphicsScene &scene, NodeId axId) noexcept;
[[nodiscard]] NodeId uiLayoutOwnerOf(const GraphicsScene &scene, NodeId layoutOptsId) noexcept;

/// Creates a `uifigure` node (`ClassId::Figure` with `isUiFigure=true` and App Designer defaults).
NodeId createUiFigure(GraphicsScene &scene);

/// Creates a `uiaxes` node (`ClassId::Axes` with `isUiAxes=true`, parentable in `Figure` or UI containers).
NodeId createUiAxes(GraphicsScene &scene, NodeId parentId = kInvalidNodeId);

/// Creates a Phase 4 `matlab.ui.*` node under `parentId` (auto-creating a `uifigure` when `parentId` is invalid).
NodeId createUiNode(GraphicsScene &scene, ClassId cls, NodeId parentId = kInvalidNodeId);

/// Initializes a `uigridlayout` grid size `[rows, cols]` (`1x` tracks).
void initUiGridDimensions(GraphicsScene &scene, NodeId gridId, keel::i32 rows, keel::i32 cols);

/// Reads or assigns 1-based `[start, end]` row/column span of a child inside `uigridlayout`.
void getUiGridChildSpan(const GraphicsScene &scene, NodeId childId,
                        keel::i32 &rowStart, keel::i32 &rowEnd,
                        keel::i32 &colStart, keel::i32 &colEnd) noexcept;

/// Computes top-down pixel rectangles of visible layout children inside `containerId` (`Figure`, `UiGridLayout`, `UiPanel`, `UiTab`, `UiButtonGroup`).
void computeUiChildrenRectsTopDown(
    const GraphicsScene &scene,
    NodeId containerId,
    keel::f64 clientW,
    keel::f64 clientH,
    keel::Array<UiSolvedChildRect> &outRects,
    keel::f64 *outContentW = nullptr,
    keel::f64 *outContentH = nullptr
);

/// Computes the 1-based `[left, bottom, width, height]` pixel `Position` of `nodeId` inside its parent.
[[nodiscard]] Value computeUiNodePositionBottomUp(const GraphicsScene &scene, NodeId nodeId, keel::Allocator *mr = nullptr);

/// Tree node expansion state (`expand(tree)` / `collapse(tree)`).
[[nodiscard]] bool isUiTreeNodeExpanded(const GraphicsScene &scene, NodeId nodeId) noexcept;
void setUiTreeNodeExpanded(GraphicsScene &scene, NodeId nodeId, bool expanded);

} // namespace numkit::gfx
