// src/graphics/schema_decorations.cpp
//
// Text, Legend, ColorBar, and ConstantLine schemas and Phase-2 factory default dispatch.

#include "schema/schema_internal.hpp"
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>

namespace numkit::gfx {

namespace {

inline constexpr PropertySpec kTiledChartLayoutProps[] = {
    {"GridSize", PropKind::DoubleVec, PropFlag::None, nullptr, nullptr, 0, 2},
    {"TileIndexing", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_28, detail::schemaArrayLen(detail::kP2Enum_28), 0},
    {"TileArrangement", PropKind::String, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"TileSpacing", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_29, detail::schemaArrayLen(detail::kP2Enum_29), 0},
    {"Title", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Subtitle", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"XLabel", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"YLabel", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"GridSizeChangedFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Padding", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_30, detail::schemaArrayLen(detail::kP2Enum_30), 0},
    {"Toolbar", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"PositionConstraint", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_17, detail::schemaArrayLen(detail::kP2Enum_17), 0},
    {"OuterPosition", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Position", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units", PropKind::Enum, PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"BeingDeleted", PropKind::OnOff, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Interruptible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CreateFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DeleteFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Type", PropKind::String, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Tag", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"UserData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Layout", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kTiledChartLayoutSchema{
    ClassId::TiledChartLayout, "matlab.graphics.layout.TiledChartLayout", "tiledlayout", "TiledChartLayout",
    kTiledChartLayoutProps, sizeof(kTiledChartLayoutProps) / sizeof(kTiledChartLayoutProps[0])
};

inline constexpr PropertySpec kTextProps[] = {
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, "ColorMode", nullptr, 0, 0},
    {"ColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"Position", PropKind::DoubleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"String", PropKind::StringOrCellStr, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Interpreter", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_4, detail::schemaArrayLen(detail::kP2Enum_4), 0},
    {"Extent", PropKind::DoubleArray, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Rotation", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontUnits", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_19, detail::schemaArrayLen(detail::kP2Enum_19), 0},
    {"FontSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontAngle", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0},
    {"FontWeight", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0},
    {"HorizontalAlignment", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_14, detail::schemaArrayLen(detail::kP2Enum_14), 0},
    {"VerticalAlignment", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_31, detail::schemaArrayLen(detail::kP2Enum_31), 0},
    {"EdgeColor", PropKind::ColorOrNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_8, detail::schemaArrayLen(detail::kP2Enum_8), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BackgroundColor", PropKind::ColorOrNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Margin", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Editing", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontSmoothing", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Interactions", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Units", PropKind::Enum, PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_32, detail::schemaArrayLen(detail::kP2Enum_32), 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"BeingDeleted", PropKind::OnOff, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Interruptible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CreateFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DeleteFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Type", PropKind::String, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Tag", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"UserData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Selected", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SelectionHighlight", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HitTest", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_24, detail::schemaArrayLen(detail::kP2Enum_24), 0},
    {"AffectAutoLimits", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_33, detail::schemaArrayLen(detail::kP2Enum_33), 0},
};
inline constexpr ClassSchema kTextSchema{
    ClassId::Text, "matlab.graphics.primitive.Text", "text", "Text",
    kTextProps, sizeof(kTextProps) / sizeof(kTextProps[0])
};

inline constexpr PropertySpec kLegendProps[] = {
    {"Title", PropKind::Handle, PropFlag::ReadOnly | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"AutoUpdate", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Box", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BackgroundAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeColor", PropKind::ColorOrNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontAngle", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0},
    {"FontWeight", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0},
    {"Interpreter", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_4, detail::schemaArrayLen(detail::kP2Enum_4), 0},
    {"ItemHitFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Location", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_34, detail::schemaArrayLen(detail::kP2Enum_34), 0},
    {"NumColumns", PropKind::DoubleScalar, PropFlag::None, "NumColumnsMode", nullptr, 0, 0},
    {"NumColumnsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"Orientation", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_35, detail::schemaArrayLen(detail::kP2Enum_35), 0},
    {"IconColumnWidth", PropKind::DoubleScalar, PropFlag::None, "IconColumnWidthMode", nullptr, 0, 0},
    {"IconColumnWidthMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"Direction", PropKind::Enum, PropFlag::None, "DirectionMode", detail::kP2Enum_6, detail::schemaArrayLen(detail::kP2Enum_6), 0},
    {"DirectionMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"Position", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"String", PropKind::StringOrCellStr, PropFlag::None, nullptr, nullptr, 0, 0},
    {"TextColor", PropKind::ColorOrNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Units", PropKind::Enum, PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"BeingDeleted", PropKind::OnOff, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Interruptible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CreateFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DeleteFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Type", PropKind::String, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Tag", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"UserData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Selected", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SelectionHighlight", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HitTest", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_24, detail::schemaArrayLen(detail::kP2Enum_24), 0},
    {"Layout", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kLegendSchema{
    ClassId::Legend, "matlab.graphics.illustration.Legend", "legend", "Legend",
    kLegendProps, sizeof(kLegendProps) / sizeof(kLegendProps[0])
};

inline constexpr PropertySpec kColorBarProps[] = {
    {"Label", PropKind::Handle, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Box", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Direction", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_6, detail::schemaArrayLen(detail::kP2Enum_6), 0},
    {"FontAngle", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0},
    {"FontName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontWeight", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0},
    {"Limits", PropKind::DoubleVec, PropFlag::AffectsLimits, "LimitsMode", nullptr, 0, 2},
    {"LimitsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Location", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_36, detail::schemaArrayLen(detail::kP2Enum_36), 0},
    {"Position", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"AxisLocation", PropKind::Enum, PropFlag::None, "AxisLocationMode", detail::kP2Enum_37, detail::schemaArrayLen(detail::kP2Enum_37), 0},
    {"AxisLocationMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"TickDirection", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_15, detail::schemaArrayLen(detail::kP2Enum_15), 0},
    {"TickLabelInterpreter", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_4, detail::schemaArrayLen(detail::kP2Enum_4), 0},
    {"TickLabels", PropKind::StringOrCellStr, PropFlag::None, "TickLabelsMode", nullptr, 0, 0},
    {"TickLabelsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"TickLength", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Ticks", PropKind::DoubleArray, PropFlag::None, "TicksMode", nullptr, 0, 0},
    {"TicksMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"Units", PropKind::Enum, PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"BeingDeleted", PropKind::OnOff, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Interruptible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CreateFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DeleteFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Type", PropKind::String, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Tag", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"UserData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Selected", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SelectionHighlight", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HitTest", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_24, detail::schemaArrayLen(detail::kP2Enum_24), 0},
    {"Layout", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kColorBarSchema{
    ClassId::ColorBar, "matlab.graphics.illustration.ColorBar", "colorbar", "ColorBar",
    kColorBarProps, sizeof(kColorBarProps) / sizeof(kColorBarProps[0])
};

inline constexpr PropertySpec kConstantLineProps[] = {
    {"Value", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"InterceptAxis", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_38, detail::schemaArrayLen(detail::kP2Enum_38), 0},
    {"Label", PropKind::StringOrCellStr, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontAngle", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0},
    {"FontSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontWeight", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0},
    {"Interpreter", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_4, detail::schemaArrayLen(detail::kP2Enum_4), 0},
    {"LabelOrientation", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_39, detail::schemaArrayLen(detail::kP2Enum_39), 0},
    {"LabelHorizontalAlignment", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_14, detail::schemaArrayLen(detail::kP2Enum_14), 0},
    {"LabelVerticalAlignment", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_40, detail::schemaArrayLen(detail::kP2Enum_40), 0},
    {"Alpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, "ColorMode", nullptr, 0, 0},
    {"LabelColor", PropKind::ColorSpec, PropFlag::None, "LabelColorMode", nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, "LineStyleMode", detail::kP2Enum_8, detail::schemaArrayLen(detail::kP2Enum_8), 0},
    {"Layer", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_7, detail::schemaArrayLen(detail::kP2Enum_7), 0},
    {"ColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"LabelColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"LineStyleMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"BeingDeleted", PropKind::OnOff, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Interruptible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CreateFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DeleteFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Type", PropKind::String, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Tag", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"UserData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Selected", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SelectionHighlight", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HitTest", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_24, detail::schemaArrayLen(detail::kP2Enum_24), 0},
    {"SeriesIndex", PropKind::Enum, PropFlag::None, nullptr, detail::kP2Enum_33, detail::schemaArrayLen(detail::kP2Enum_33), 0},
};
inline constexpr ClassSchema kConstantLineSchema{
    ClassId::ConstantLine, "matlab.graphics.chart.decoration.ConstantLine", "constantline", "ConstantLine",
    kConstantLineProps, sizeof(kConstantLineProps) / sizeof(kConstantLineProps[0])
};


} // anonymous namespace

const ClassSchema &tiledChartLayoutSchema() noexcept { return kTiledChartLayoutSchema; }
const ClassSchema &textSchema() noexcept { return kTextSchema; }
const ClassSchema &legendSchema() noexcept { return kLegendSchema; }
const ClassSchema &colorBarSchema() noexcept { return kColorBarSchema; }
const ClassSchema &constantLineSchema() noexcept { return kConstantLineSchema; }

Value makeDefaultLayoutStruct(keel::Allocator *mr)
{
    Value lo = structs::create(mr);
    structs::setField(lo, 0, "Tile", Value::scalar(1.0, mr));
    Value sp = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    sp.dataMut<keel::f64>()[0] = 1.0;
    sp.dataMut<keel::f64>()[1] = 1.0;
    structs::setField(lo, 0, "TileSpan", keel::move(sp));
    return lo;
}

Value factoryDefaultDecorations(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    switch (cls) {
    case ClassId::TiledChartLayout:
        if (prop == "GridSize") return ([&](){ static constexpr keel::f64 kV[2] = {1.0, 1.0}; return detail::makeSchemaVec(kV, 2, mr); })();
        if (prop == "TileIndexing") return Value::fromString("rowmajor", mr);
        if (prop == "TileArrangement") return Value::fromString("fixed", mr);
        if (prop == "TileSpacing") return Value::fromString("loose", mr);
        if (prop == "GridSizeChangedFcn") return Value::fromString("", mr);
        if (prop == "Padding") return Value::fromString("loose", mr);
        if (prop == "PositionConstraint") return Value::fromString("outerposition", mr);
        if (prop == "OuterPosition") return ([&](){ static constexpr keel::f64 kV[4] = {0.0, 0.0, 1.0, 1.0}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "InnerPosition") return ([&](){ static constexpr keel::f64 kV[4] = {0.13, 0.11, 0.775, 0.815}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "Position") return ([&](){ static constexpr keel::f64 kV[4] = {0.13, 0.11, 0.775, 0.815}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "Units") return Value::fromString("normalized", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("tiledlayout", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "UserData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Text:
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "ColorMode") return Value::fromString("auto", mr);
        if (prop == "Position") return ([&](){ static constexpr keel::f64 kV[3] = {0.0, 0.0, 0.0}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "String") return Value::fromString("", mr);
        if (prop == "Interpreter") return Value::fromString("tex", mr);
        if (prop == "Extent") return ([&](){ static constexpr keel::f64 kV[4] = {0.0, 0.0, 0.0, 0.0}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "Rotation") return Value::scalar(0.0, mr);
        if (prop == "FontName") return Value::fromString("Helvetica", mr);
        if (prop == "FontUnits") return Value::fromString("points", mr);
        if (prop == "FontSize") return Value::scalar(10.0, mr);
        if (prop == "FontAngle") return Value::fromString("normal", mr);
        if (prop == "FontWeight") return Value::fromString("normal", mr);
        if (prop == "HorizontalAlignment") return Value::fromString("left", mr);
        if (prop == "VerticalAlignment") return Value::fromString("middle", mr);
        if (prop == "EdgeColor") return Value::fromString("none", mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "BackgroundColor") return Value::fromString("none", mr);
        if (prop == "Margin") return Value::scalar(3.0, mr);
        if (prop == "Editing") return Value::fromString("off", mr);
        if (prop == "Clipping") return Value::fromString("off", mr);
        if (prop == "FontSmoothing") return Value::fromString("on", mr);
        if (prop == "Interactions") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Units") return Value::fromString("data", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("text", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "UserData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "AffectAutoLimits") return Value::fromString("off", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Legend:
        if (prop == "AutoUpdate") return Value::fromString("on", mr);
        if (prop == "Box") return Value::fromString("on", mr);
        if (prop == "BackgroundAlpha") return Value::scalar(1.0, mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {1.0, 1.0, 1.0}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "EdgeColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "FontName") return Value::fromString("Helvetica", mr);
        if (prop == "FontSize") return Value::scalar(9.0, mr);
        if (prop == "FontAngle") return Value::fromString("normal", mr);
        if (prop == "FontWeight") return Value::fromString("normal", mr);
        if (prop == "Interpreter") return Value::fromString("tex", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "Location") return Value::fromString("northeast", mr);
        if (prop == "NumColumns") return Value::scalar(1.0, mr);
        if (prop == "NumColumnsMode") return Value::fromString("auto", mr);
        if (prop == "Orientation") return Value::fromString("vertical", mr);
        if (prop == "IconColumnWidth") return Value::scalar(30.0, mr);
        if (prop == "IconColumnWidthMode") return Value::fromString("auto", mr);
        if (prop == "Direction") return Value::fromString("normal", mr);
        if (prop == "DirectionMode") return Value::fromString("auto", mr);
        if (prop == "Position") return ([&](){ static constexpr keel::f64 kV[4] = {0.75, 0.82, 0.15, 0.1}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "String") return cells::create(0, 0, mr);
        if (prop == "TextColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "Units") return Value::fromString("normalized", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("off", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("legend", mr);
        if (prop == "Tag") return Value::fromString("legend", mr);
        if (prop == "UserData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::ColorBar:
        if (prop == "Box") return Value::fromString("on", mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "Direction") return Value::fromString("normal", mr);
        if (prop == "FontAngle") return Value::fromString("normal", mr);
        if (prop == "FontName") return Value::fromString("Helvetica", mr);
        if (prop == "FontSize") return Value::scalar(9.0, mr);
        if (prop == "FontWeight") return Value::fromString("normal", mr);
        if (prop == "Limits") return ([&](){ static constexpr keel::f64 kV[2] = {0.0, 1.0}; return detail::makeSchemaVec(kV, 2, mr); })();
        if (prop == "LimitsMode") return Value::fromString("auto", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "Location") return Value::fromString("eastoutside", mr);
        if (prop == "Position") return ([&](){ static constexpr keel::f64 kV[4] = {0.92, 0.11, 0.03, 0.815}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "AxisLocation") return Value::fromString("out", mr);
        if (prop == "AxisLocationMode") return Value::fromString("auto", mr);
        if (prop == "TickDirection") return Value::fromString("in", mr);
        if (prop == "TickLabelInterpreter") return Value::fromString("tex", mr);
        if (prop == "TickLabels") return detail::makeP2TickLbl6(mr);
        if (prop == "TickLabelsMode") return Value::fromString("auto", mr);
        if (prop == "TickLength") return Value::scalar(0.01, mr);
        if (prop == "Ticks") return detail::makeP2Ticks6(mr);
        if (prop == "TicksMode") return Value::fromString("auto", mr);
        if (prop == "Units") return Value::fromString("normalized", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("off", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("colorbar", mr);
        if (prop == "Tag") return Value::fromString("Colorbar", mr);
        if (prop == "UserData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::ConstantLine:
        if (prop == "Value") return Value::scalar(0.0, mr);
        if (prop == "InterceptAxis") return Value::fromString("x", mr);
        if (prop == "Label") return Value::fromString("", mr);
        if (prop == "FontAngle") return Value::fromString("normal", mr);
        if (prop == "FontSize") return Value::scalar(10.0, mr);
        if (prop == "FontName") return Value::fromString("Helvetica", mr);
        if (prop == "FontWeight") return Value::fromString("normal", mr);
        if (prop == "Interpreter") return Value::fromString("tex", mr);
        if (prop == "LabelOrientation") return Value::fromString("aligned", mr);
        if (prop == "LabelHorizontalAlignment") return Value::fromString("right", mr);
        if (prop == "LabelVerticalAlignment") return Value::fromString("top", mr);
        if (prop == "Alpha") return Value::scalar(0.7, mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "LabelColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "Layer") return Value::fromString("top", mr);
        if (prop == "ColorMode") return Value::fromString("auto", mr);
        if (prop == "LabelColorMode") return Value::fromString("auto", mr);
        if (prop == "LineStyleMode") return Value::fromString("auto", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("constantline", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "UserData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    default:
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    }
}

Value factoryDefaultPhase2(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    if (prop == "Layout")
        return makeDefaultLayoutStruct(mr);
    if (cls == ClassId::Axes || cls == ClassId::NumericRuler || cls == ClassId::PolarAxes)
        return factoryDefaultAxes(cls, prop, mr);
    return factoryDefaultDecorations(cls, prop, mr);
}

} // namespace numkit::gfx
