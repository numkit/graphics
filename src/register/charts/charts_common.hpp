// Shared chart argument/LineSpec helpers & sub-registrars.
#pragma once

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/value.hpp>

#include "register/scene_helpers.hpp"

namespace numkit::gfx::detail {

struct ParsedLineSpec {
    bool valid = false;
    bool hasColor = false;
    bool hasLineStyle = false;
    bool hasMarker = false;
    keel::String color;
    keel::String lineStyle;
    keel::String marker;
};

inline bool isPlottableCoord(const Value &v) noexcept
{
    if (v.isNumeric() || v.isLogical())
        return true;
    if (!v.isObject() || isSceneGraphicsHandle(v))
        return false;
    const keel::StringRef cn = numkit::objects::classNameRef(v);
    return cn == "datetime" || cn == "duration";
}

bool isColorCharOrName(keel::StringRef s) noexcept;
ParsedLineSpec parseLineSpec(keel::StringRef s, keel::Allocator *mr);
void applyLineSpecToNode(GraphicsScene &scene, NodeId id, const ParsedLineSpec &ls, keel::Allocator *mr);
Value makeRange1N(keel::usize n, keel::Allocator *mr);
Value extractRowAsRowVec(const Value &m, keel::usize row, keel::Allocator *mr);
Value extractColAsRowVec(const Value &m, keel::usize col, keel::Allocator *mr);
Value flattenToRowVec(const Value &v, keel::Allocator *mr);
Value ensure2DDouble(const Value &v, keel::Allocator *mr);

void registerChartsLineScatterBar(Engine &engine);
void registerChartsSurfacePatchQuiver(Engine &engine);
void registerChartsContourStemHist(Engine &engine);
void registerChartsImagePolarFplot(Engine &engine);
void registerChartsPieSliceLight(Engine &engine);
void registerChartsBoxHeatmapImshow(Engine &engine);
void registerCharts3dStatsGeom(Engine &engine);

} // namespace numkit::gfx::detail
