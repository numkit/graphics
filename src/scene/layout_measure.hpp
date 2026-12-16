// Internal layout measurement & tiled-grid solver helpers.
#pragma once

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/graphics_scene.hpp>
#include "common/layout_metrics.hpp"

namespace numkit::gfx::detail {

struct TiledGridGeometry {
    keel::f64 left = 0.0;
    keel::f64 bottom = 0.0;
    keel::f64 top = 1.0;
    keel::f64 totalW = 1.0;
    keel::f64 totalH = 1.0;
    keel::f64 tileW = 1.0;
    keel::f64 tileH = 1.0;
    keel::f64 gapX = 0.0;
    keel::f64 gapY = 0.0;
};

struct OutsideColorBarMeasurement {
    bool active = false;
    keel::String loc;
    keel::f64 eastGapPx = layout::kColorBarGapPx;
    keel::f64 bodyWidthPx = 0.0;
    keel::f64 outerHeightPx = 0.0;
};

struct OutsideLegendMeasurement {
    bool active = false;
    keel::String loc;
    keel::f64 widthPx = 0.0;
    keel::f64 heightPx = 0.0;
};

struct NodeFontInfo {
    keel::f64 pt = 10.0;
    keel::f64 px = 10.0 * layout::kPtToPx;
    bool bold = false;
    bool italic = false;
    keel::String family;
};

bool hasNonEmptyTextNode(const GraphicsScene &scene, NodeId textId, keel::Allocator *res);
NodeFontInfo readNodeFontInfo(const GraphicsScene &scene, NodeId id, keel::Allocator *res);
keel::f64 measureRightXTickOverhangPx(const GraphicsScene &scene, NodeId axId,
                                      keel::f64 estTileW, const NodeFontInfo &fi,
                                      keel::Allocator *res);
OutsideColorBarMeasurement measureOutsideColorBar(const GraphicsScene &scene, NodeId axId,
                                                  keel::f64 estW, keel::f64 estH,
                                                  keel::f64 rightXOverhangPx,
                                                  keel::Allocator *res);
OutsideLegendMeasurement measureOutsideLegend(const GraphicsScene &scene, NodeId axId,
                                              keel::Allocator *res);

layout::AxesDecorationMetrics measureAxesDecorations(const GraphicsScene &scene,
                                                     NodeId axId,
                                                     keel::f64 estW,
                                                     keel::f64 estH,
                                                     keel::Allocator *res);

void syncColorBarPosition(GraphicsScene &scene,
                          NodeId axId,
                          keel::f64 x, keel::f64 y, keel::f64 w, keel::f64 h,
                          keel::f64 eastCbGapPx,
                          keel::f64 figW, keel::f64 figH,
                          keel::Allocator *res, keel::Allocator *mr);

TiledGridGeometry solveTiledGridGeometry(keel::f64 figW, keel::f64 figH,
                                         keel::i32 rows, keel::i32 cols,
                                         keel::StringRef padStr, keel::StringRef spcStr,
                                         const layout::InsetsPx &outer,
                                         keel::f64 maxColGapInset,
                                         keel::f64 maxRowGapInset) noexcept;

} // namespace numkit::gfx::detail
