// Internal enum tables and helpers shared across property schema modules.
#pragma once

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>
#include <numkit/graphics/property_schema.hpp>

namespace numkit::gfx::detail {

Value makeP2Ticks6(keel::Allocator *mr);
Value makeP2TickLbl6(keel::Allocator *mr);

template <keel::usize N>
inline constexpr keel::usize schemaArrayLen(const char *const (&)[N]) noexcept { return N; }

inline Value makeSchemaVec(const keel::f64 *vals, keel::usize n, keel::Allocator *mr)
{
    Value out = Value::matrix(1, n, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < n; ++i)
        out.dataMut<keel::f64>()[i] = vals[i];
    return out;
}

inline constexpr const char *const kP2Enum_0[] = {"auto", "manual"};
inline constexpr const char *const kP2Enum_1[] = {"orthographic", "perspective"};
inline constexpr const char *const kP2Enum_2[] = {"normal", "italic"};
inline constexpr const char *const kP2Enum_3[] = {"normal", "bold"};
inline constexpr const char *const kP2Enum_4[] = {"none", "tex", "latex"};
inline constexpr const char *const kP2Enum_5[] = {"tickaligned", "tight", "padded"};
inline constexpr const char *const kP2Enum_6[] = {"normal", "reverse"};
inline constexpr const char *const kP2Enum_7[] = {"bottom", "top"};
inline constexpr const char *const kP2Enum_8[] = {"-", "--", ":", "-.", "none"};
inline constexpr const char *const kP2Enum_9[] = {"bottom", "top", "origin"};
inline constexpr const char *const kP2Enum_10[] = {"linear", "log"};
inline constexpr const char *const kP2Enum_11[] = {"left", "right", "origin"};
inline constexpr const char *const kP2Enum_12[] = {"full", "back"};
inline constexpr const char *const kP2Enum_13[] = {"rectangle", "3dbox"};
inline constexpr const char *const kP2Enum_14[] = {"left", "center", "right"};
inline constexpr const char *const kP2Enum_15[] = {"in", "out", "both", "none"};
inline constexpr const char *const kP2Enum_16[] = {"inches", "centimeters", "characters", "normalized", "points", "pixels"};
inline constexpr const char *const kP2Enum_17[] = {"innerposition", "outerposition"};
inline constexpr const char *const kP2Enum_18[] = {"aftercolor", "beforecolor", "withcolor"};
inline constexpr const char *const kP2Enum_19[] = {"inches", "centimeters", "normalized", "points", "pixels"};
inline constexpr const char *const kP2Enum_20[] = {"depth", "childorder"};
inline constexpr const char *const kP2Enum_21[] = {"add", "replace", "replacechildren", "replaceall"};
inline constexpr const char *const kP2Enum_22[] = {"on", "callback", "off"};
inline constexpr const char *const kP2Enum_23[] = {"queue", "cancel"};
inline constexpr const char *const kP2Enum_24[] = {"visible", "none", "all"};
inline constexpr const char *const kP2Enum_25[] = {"counterclockwise", "clockwise"};
inline constexpr const char *const kP2Enum_26[] = {"degrees", "radians"};
inline constexpr const char *const kP2Enum_27[] = {"right", "top", "left", "bottom"};
inline constexpr const char *const kP2Enum_28[] = {"rowmajor", "columnmajor"};
inline constexpr const char *const kP2Enum_29[] = {"loose", "compact", "tight", "none"};
inline constexpr const char *const kP2Enum_30[] = {"loose", "compact", "tight", "none"};
inline constexpr const char *const kP2Enum_31[] = {"baseline", "top", "cap", "middle", "bottom"};
inline constexpr const char *const kP2Enum_32[] = {"inches", "centimeters", "characters", "normalized", "points", "pixels", "data"};
inline constexpr const char *const kP2Enum_33[] = {"none"};
inline constexpr const char *const kP2Enum_34[] = {"north", "south", "east", "west", "northeast", "northwest", "southeast", "southwest", "northoutside", "southoutside", "eastoutside", "westoutside", "northeastoutside", "northwestoutside", "southeastoutside", "southwestoutside", "best", "bestoutside", "none", "layout"};
inline constexpr const char *const kP2Enum_35[] = {"horizontal", "vertical"};
inline constexpr const char *const kP2Enum_36[] = {"north", "south", "east", "west", "northoutside", "southoutside", "eastoutside", "westoutside", "manual", "layout"};
inline constexpr const char *const kP2Enum_37[] = {"in", "out"};
inline constexpr const char *const kP2Enum_38[] = {"x", "y"};
inline constexpr const char *const kP2Enum_39[] = {"aligned", "horizontal"};
inline constexpr const char *const kP2Enum_40[] = {"top", "middle", "bottom"};

inline constexpr const char *const kP3Enum_0[] = {"auto", "manual"};
inline constexpr const char *const kP3Enum_1[] = {"-", "--", ":", "-.", "none"};
inline constexpr const char *const kP3Enum_2[] = {"+", "o", "*", ".", "x", "square", "diamond", "v", "^", ">", "<", "pentagram", "hexagram", "|", "_", "none"};
inline constexpr const char *const kP3Enum_3[] = {"auto", "none"};
inline constexpr const char *const kP3Enum_4[] = {"chamfer", "miter", "round"};
inline constexpr const char *const kP3Enum_5[] = {"on", "callback", "off"};
inline constexpr const char *const kP3Enum_6[] = {"queue", "cancel"};
inline constexpr const char *const kP3Enum_7[] = {"visible", "none", "all"};
inline constexpr const char *const kP3Enum_8[] = {"none"};
inline constexpr const char *const kP3Enum_9[] = {"none", "flat", "auto"};
inline constexpr const char *const kP3Enum_10[] = {"flat"};
inline constexpr const char *const kP3Enum_11[] = {"none", "scaled", "direct"};
inline constexpr const char *const kP3Enum_12[] = {"flat", "none"};
inline constexpr const char *const kP3Enum_13[] = {"none", "rand", "randn", "density"};
inline constexpr const char *const kP3Enum_14[] = {"both", "positive", "negative"};
inline constexpr const char *const kP3Enum_15[] = {"stacked", "grouped"};
inline constexpr const char *const kP3Enum_16[] = {"end-outside", "end-inside"};
inline constexpr const char *const kP3Enum_17[] = {"normal", "bold"};
inline constexpr const char *const kP3Enum_18[] = {"normal", "italic"};
inline constexpr const char *const kP3Enum_19[] = {"none", "tex", "latex"};
inline constexpr const char *const kP3Enum_20[] = {"none", "flat", "interp", "texturemap"};
inline constexpr const char *const kP3Enum_21[] = {"flat", "interp", "texturemap"};
inline constexpr const char *const kP3Enum_22[] = {"scaled", "direct"};
inline constexpr const char *const kP3Enum_23[] = {"both", "row", "column"};
inline constexpr const char *const kP3Enum_24[] = {"none", "flat", "gouraud", "phong"};
inline constexpr const char *const kP3Enum_25[] = {"reverselit", "unlit", "lit"};
inline constexpr const char *const kP3Enum_26[] = {"none", "flat", "interp"};
inline constexpr const char *const kP3Enum_27[] = {"tail", "center", "head"};
inline constexpr const char *const kP3Enum_28[] = {"zmin", "zmax"};
inline constexpr const char *const kP3Enum_29[] = {"auto", "scott", "fd", "integers", "sturges", "sqrt"};
inline constexpr const char *const kP3Enum_30[] = {"count", "countdensity", "cumcount", "probability", "percentage", "pdf", "cdf"};
inline constexpr const char *const kP3Enum_31[] = {"vertical", "horizontal"};
inline constexpr const char *const kP3Enum_32[] = {"bar", "stairs"};
inline constexpr const char *const kP3Enum_33[] = {"nearest", "bilinear"};
inline constexpr const char *const kP3Enum_34[] = {"none", "1"};
inline constexpr const char *const kP3Enum_35[] = {"inches", "centimeters", "normalized", "points", "pixels"};
inline constexpr const char *const kP3Enum_36[] = {"left", "center", "right"};
inline constexpr const char *const kP3Enum_37[] = {"baseline", "top", "cap", "middle", "bottom"};
inline constexpr const char *const kP3Enum_38[] = {"inches", "centimeters", "characters", "normalized", "points", "pixels"};

} // namespace numkit::gfx::detail

namespace numkit::gfx {

Value makeDefaultLayoutStruct(keel::Allocator *mr);
Value factoryDefaultAxes(ClassId cls, keel::StringRef prop, keel::Allocator *mr);
Value factoryDefaultDecorations(ClassId cls, keel::StringRef prop, keel::Allocator *mr);
Value factoryDefaultCharts2d(ClassId cls, keel::StringRef prop, keel::Allocator *mr);
Value factoryDefaultCharts3d(ClassId cls, keel::StringRef prop, keel::Allocator *mr);
Value factoryDefaultChartsStats(ClassId cls, keel::StringRef prop, keel::Allocator *mr);

} // namespace numkit::gfx
