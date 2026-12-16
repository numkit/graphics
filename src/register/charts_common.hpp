// Shared chart argument/LineSpec helpers & sub-registrars.
#pragma once

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/hash_map.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/number.h>
#include <keel/ref.h>
#include <keel/string.h>
#include <keel/vmath.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/value.hpp>
#include <numkit/value/subscripts.hpp>
#include <numkit/value/value_factory.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/string_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>

#include "scene_helpers.hpp"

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
void applyChartNV(GraphicsScene &scene, NodeId id,
                  keel::ArrayRef<Value> args, keel::usize startIdx,
                  keel::Allocator *mr);
void applyChartNVToAll(GraphicsScene &scene, keel::ArrayRef<NodeId> ids,
                       keel::ArrayRef<Value> args, keel::usize startIdx,
                       keel::Allocator *mr);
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
