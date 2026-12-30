// Internal helpers shared by scene_render_bridge.cpp and scene_render_datasets.cpp.
#pragma once

#include <keel/array.h>
#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/figure_render_state.hpp>
#include <numkit/graphics/graphics_scene.hpp>

namespace numkit::gfx::detail {

bool extractRgb(const Value &v, RenderRgb &out) noexcept;
keel::Array<keel::f64> extractVec1D(const Value &v);
void extractMat2DRowMajor(const Value &m, keel::Array<keel::f64> &out,
                          keel::usize &rowsOut, keel::usize &colsOut);
RenderLineStyle parseLineStyleStr(keel::StringRef ls) noexcept;
keel::Array<keel::String> extractStringList(const Value &v);
keel::String extractMultilineText(const Value &v);
void extractLimitPair(const GraphicsScene &scene, NodeId id, keel::StringRef prop,
                      keel::Allocator *mr, bool &hasOut, keel::f64 &loOut, keel::f64 &hiOut);
keel::f64 bridgeFontSizeInPoints(const GraphicsScene &scene, NodeId id,
                                 keel::f64 containerHeightPt, keel::Allocator *mr);
void projectFontStyle(const GraphicsScene &scene, NodeId id,
                      keel::f64 containerHeightPt, RenderFontStyle &dst,
                      keel::Allocator *mr);
void projectDatasetStyle(const GraphicsScene &scene, NodeId cid,
                         RenderDataset &ds, keel::Allocator *mr);
bool tryProject3dOrGroupChild(const GraphicsScene &scene, NodeId cid,
                              keel::f64 axHeightPt, RenderAxes &dst,
                              keel::Allocator *mr);
void projectDatasetList(const GraphicsScene &scene, NodeId axId,
                        keel::f64 axHeightPt, RenderAxes &dst,
                        keel::Allocator *mr);

} // namespace numkit::gfx::detail
