// src/graphics/schema_charts_2d.cpp
//
// Line, Scatter, Bar, Stem, ErrorBar, Area, and FunctionLine property schemas.

#include "schema/schema_internal.hpp"

namespace numkit::gfx {

namespace {

inline constexpr PropertySpec kLineProps[] = {
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, "YDataMode", nullptr, 0, 0},
    {"YDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"YVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZData", PropKind::DoubleArray, PropFlag::AffectsLimits, "ZDataMode", nullptr, 0, 0},
    {"ZDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"ZVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, "ColorMode", nullptr, 0, 0},
    {"ColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, "LineStyleMode", detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineStyleMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Marker", PropKind::Enum, PropFlag::None, "MarkerMode", detail::kP3Enum_2, detail::schemaArrayLen(detail::kP3Enum_2), 0},
    {"MarkerMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"MarkerSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MarkerEdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"MarkerFaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MarkerIndices", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlignVertexCenters", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineJoin", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_4, detail::schemaArrayLen(detail::kP3Enum_4), 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_6, detail::schemaArrayLen(detail::kP3Enum_6), 0},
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
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_7, detail::schemaArrayLen(detail::kP3Enum_7), 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_8, detail::schemaArrayLen(detail::kP3Enum_8), 0},
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"SourceTable", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AffectAutoLimits", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kLineSchema{
    ClassId::Line, "matlab.graphics.chart.primitive.Line", "line", "Line",
    kLineProps, sizeof(kLineProps) / sizeof(kLineProps[0])
};

inline constexpr PropertySpec kScatterProps[] = {
    {"Marker", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_2, detail::schemaArrayLen(detail::kP3Enum_2), 0},
    {"MarkerFaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_9, detail::schemaArrayLen(detail::kP3Enum_9), 0},
    {"MarkerFaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_10, detail::schemaArrayLen(detail::kP3Enum_10), 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, "YDataMode", nullptr, 0, 0},
    {"YDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"YVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZData", PropKind::DoubleArray, PropFlag::AffectsLimits, "ZDataMode", nullptr, 0, 0},
    {"ZDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"ZVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SizeData", PropKind::DoubleArray, PropFlag::None, "SizeDataMode", nullptr, 0, 0},
    {"SizeDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"SizeVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SizeDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CData", PropKind::DoubleArray, PropFlag::AffectsLimits, "CDataMode", nullptr, 0, 0},
    {"CDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"ColorVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlphaData", PropKind::DoubleArray, PropFlag::None, "AlphaDataMode", nullptr, 0, 0},
    {"AlphaDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"AlphaVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlphaDataMapping", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_11, detail::schemaArrayLen(detail::kP3Enum_11), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MarkerEdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_12, detail::schemaArrayLen(detail::kP3Enum_12), 0},
    {"MarkerEdgeAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_10, detail::schemaArrayLen(detail::kP3Enum_10), 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XJitter", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_13, detail::schemaArrayLen(detail::kP3Enum_13), 0},
    {"YJitter", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_13, detail::schemaArrayLen(detail::kP3Enum_13), 0},
    {"ZJitter", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_13, detail::schemaArrayLen(detail::kP3Enum_13), 0},
    {"XJitterWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YJitterWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZJitterWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XJitterDirection", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_14, detail::schemaArrayLen(detail::kP3Enum_14), 0},
    {"YJitterDirection", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_14, detail::schemaArrayLen(detail::kP3Enum_14), 0},
    {"ZJitterDirection", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_14, detail::schemaArrayLen(detail::kP3Enum_14), 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"SourceTable", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_6, detail::schemaArrayLen(detail::kP3Enum_6), 0},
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
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_7, detail::schemaArrayLen(detail::kP3Enum_7), 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_8, detail::schemaArrayLen(detail::kP3Enum_8), 0},
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kScatterSchema{
    ClassId::Scatter, "matlab.graphics.chart.primitive.Scatter", "scatter", "Scatter",
    kScatterProps, sizeof(kScatterProps) / sizeof(kScatterProps[0])
};

inline constexpr PropertySpec kBarProps[] = {
    {"BarLayout", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_15, detail::schemaArrayLen(detail::kP3Enum_15), 0},
    {"BarWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"GroupWidth", PropKind::DoubleScalar, PropFlag::None, "GroupWidthMode", nullptr, 0, 0},
    {"GroupWidthMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"BaseLine", PropKind::Handle, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_12, detail::schemaArrayLen(detail::kP3Enum_12), 0},
    {"EdgeAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FaceColor", PropKind::ColorOrAutoNone, PropFlag::None, "FaceColorMode", detail::kP3Enum_12, detail::schemaArrayLen(detail::kP3Enum_12), 0},
    {"FaceColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"CData", PropKind::DoubleArray, PropFlag::AffectsLimits, "CDataMode", nullptr, 0, 0},
    {"CDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"FaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Horizontal", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XEndPoints", PropKind::DoubleArray, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"YEndPoints", PropKind::DoubleArray, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Labels", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LabelLocation", PropKind::Enum, PropFlag::None, "LabelLocationMode", detail::kP3Enum_16, detail::schemaArrayLen(detail::kP3Enum_16), 0},
    {"LabelLocationMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LabelColor", PropKind::DoubleVec, PropFlag::None, "LabelColorMode", nullptr, 0, 3},
    {"LabelColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"FontName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontWeight", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_17, detail::schemaArrayLen(detail::kP3Enum_17), 0},
    {"FontAngle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_18, detail::schemaArrayLen(detail::kP3Enum_18), 0},
    {"Interpreter", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_19, detail::schemaArrayLen(detail::kP3Enum_19), 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_6, detail::schemaArrayLen(detail::kP3Enum_6), 0},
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
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_7, detail::schemaArrayLen(detail::kP3Enum_7), 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_8, detail::schemaArrayLen(detail::kP3Enum_8), 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"BaseValue", PropKind::DoubleScalar, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"ShowBaseLine", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kBarSchema{
    ClassId::Bar, "matlab.graphics.chart.primitive.Bar", "bar", "Bar",
    kBarProps, sizeof(kBarProps) / sizeof(kBarProps[0])
};

inline constexpr PropertySpec kStemProps[] = {
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, "YDataMode", nullptr, 0, 0},
    {"YDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"YVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZData", PropKind::DoubleArray, PropFlag::AffectsLimits, "ZDataMode", nullptr, 0, 0},
    {"ZDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"ZVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BaseLine", PropKind::Handle, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, "ColorMode", nullptr, 0, 0},
    {"ColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, "LineStyleMode", detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineStyleMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Marker", PropKind::Enum, PropFlag::None, "MarkerMode", detail::kP3Enum_2, detail::schemaArrayLen(detail::kP3Enum_2), 0},
    {"MarkerMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"MarkerSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MarkerEdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"MarkerFaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"SourceTable", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_6, detail::schemaArrayLen(detail::kP3Enum_6), 0},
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
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_7, detail::schemaArrayLen(detail::kP3Enum_7), 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_8, detail::schemaArrayLen(detail::kP3Enum_8), 0},
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"BaseValue", PropKind::DoubleScalar, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"ShowBaseLine", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kStemSchema{
    ClassId::Stem, "matlab.graphics.chart.primitive.Stem", "stem", "Stem",
    kStemProps, sizeof(kStemProps) / sizeof(kStemProps[0])
};

inline constexpr PropertySpec kErrorBarProps[] = {
    {"AlignVertexCenters", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CapSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, "ColorMode", nullptr, 0, 0},
    {"ColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, "LineStyleMode", detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineStyleMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"Marker", PropKind::Enum, PropFlag::None, "MarkerMode", detail::kP3Enum_2, detail::schemaArrayLen(detail::kP3Enum_2), 0},
    {"MarkerMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"MarkerEdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"MarkerFaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"MarkerSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XNegativeDelta", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"XNegativeDeltaSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XPositiveDelta", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"XPositiveDeltaSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YNegativeDelta", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"YNegativeDeltaSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YPositiveDelta", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"YPositiveDeltaSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_6, detail::schemaArrayLen(detail::kP3Enum_6), 0},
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
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_7, detail::schemaArrayLen(detail::kP3Enum_7), 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_8, detail::schemaArrayLen(detail::kP3Enum_8), 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kErrorBarSchema{
    ClassId::ErrorBar, "matlab.graphics.chart.primitive.ErrorBar", "errorbar", "ErrorBar",
    kErrorBarProps, sizeof(kErrorBarProps) / sizeof(kErrorBarProps[0])
};

inline constexpr PropertySpec kAreaProps[] = {
    {"AlignVertexCenters", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_12, detail::schemaArrayLen(detail::kP3Enum_12), 0},
    {"EdgeAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FaceColor", PropKind::ColorOrAutoNone, PropFlag::None, "FaceColorMode", detail::kP3Enum_12, detail::schemaArrayLen(detail::kP3Enum_12), 0},
    {"FaceColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"FaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BaseLine", PropKind::Handle, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_6, detail::schemaArrayLen(detail::kP3Enum_6), 0},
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
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_7, detail::schemaArrayLen(detail::kP3Enum_7), 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_8, detail::schemaArrayLen(detail::kP3Enum_8), 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"BaseValue", PropKind::DoubleScalar, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"ShowBaseLine", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kAreaSchema{
    ClassId::Area, "matlab.graphics.chart.primitive.Area", "area", "Area",
    kAreaProps, sizeof(kAreaProps) / sizeof(kAreaProps[0])
};

// ── FunctionLine & ParameterizedFunctionLine ────────────────────────────
inline constexpr ClassSchema kFunctionLineSchema{
    ClassId::FunctionLine, "matlab.graphics.function.FunctionLine", "functionline", "FunctionLine",
    kLineProps, sizeof(kLineProps) / sizeof(kLineProps[0])
};
inline constexpr ClassSchema kParameterizedFunctionLineSchema{
    ClassId::ParameterizedFunctionLine, "matlab.graphics.function.ParameterizedFunctionLine",
    "parameterizedfunctionline", "ParameterizedFunctionLine",
    kLineProps, sizeof(kLineProps) / sizeof(kLineProps[0])
};

} // anonymous namespace

const ClassSchema &lineSchema() noexcept { return kLineSchema; }
const ClassSchema &scatterSchema() noexcept { return kScatterSchema; }
const ClassSchema &barSchema() noexcept { return kBarSchema; }
const ClassSchema &stemSchema() noexcept { return kStemSchema; }
const ClassSchema &errorBarSchema() noexcept { return kErrorBarSchema; }
const ClassSchema &areaSchema() noexcept { return kAreaSchema; }
const ClassSchema &functionLineSchema() noexcept { return kFunctionLineSchema; }
const ClassSchema &parameterizedFunctionLineSchema() noexcept { return kParameterizedFunctionLineSchema; }

Value factoryDefaultCharts2d(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    switch (cls) {
    case ClassId::Line:
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("manual", mr);
        if (prop == "XVariable") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataMode") return Value::fromString("manual", mr);
        if (prop == "YVariable") return Value::fromString("", mr);
        if (prop == "ZData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "ZDataMode") return Value::fromString("auto", mr);
        if (prop == "ZVariable") return Value::fromString("", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        if (prop == "ZDataSource") return Value::fromString("", mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.066, 0.443, 0.745}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "ColorMode") return Value::fromString("auto", mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineStyleMode") return Value::fromString("auto", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "Marker") return Value::fromString("none", mr);
        if (prop == "MarkerMode") return Value::fromString("auto", mr);
        if (prop == "MarkerSize") return Value::scalar(6.0, mr);
        if (prop == "MarkerEdgeColor") return Value::fromString("auto", mr);
        if (prop == "MarkerFaceColor") return Value::fromString("none", mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "MarkerIndices") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "AlignVertexCenters") return Value::fromString("off", mr);
        if (prop == "LineJoin") return Value::fromString("round", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("line", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        if (prop == "AffectAutoLimits") return Value::fromString("on", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Scatter:
        if (prop == "Marker") return Value::fromString("o", mr);
        if (prop == "MarkerFaceColor") return Value::fromString("none", mr);
        if (prop == "MarkerFaceAlpha") return Value::scalar(1.0, mr);
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("manual", mr);
        if (prop == "XVariable") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataMode") return Value::fromString("manual", mr);
        if (prop == "YVariable") return Value::fromString("", mr);
        if (prop == "ZData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "ZDataMode") return Value::fromString("auto", mr);
        if (prop == "ZVariable") return Value::fromString("", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        if (prop == "ZDataSource") return Value::fromString("", mr);
        if (prop == "SizeData") return Value::scalar(36.0, mr);
        if (prop == "SizeDataMode") return Value::fromString("auto", mr);
        if (prop == "SizeVariable") return Value::fromString("", mr);
        if (prop == "SizeDataSource") return Value::fromString("", mr);
        if (prop == "CData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "CDataMode") return Value::fromString("auto", mr);
        if (prop == "ColorVariable") return Value::fromString("", mr);
        if (prop == "CDataSource") return Value::fromString("", mr);
        if (prop == "AlphaDataMode") return Value::fromString("auto", mr);
        if (prop == "AlphaVariable") return Value::fromString("", mr);
        if (prop == "AlphaDataMapping") return Value::fromString("scaled", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "MarkerEdgeColor") return Value::fromString("flat", mr);
        if (prop == "MarkerEdgeAlpha") return Value::scalar(1.0, mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "XJitter") return Value::fromString("none", mr);
        if (prop == "YJitter") return Value::fromString("none", mr);
        if (prop == "ZJitter") return Value::fromString("none", mr);
        if (prop == "XJitterWidth") return Value::scalar(0.9, mr);
        if (prop == "YJitterWidth") return Value::scalar(0.9, mr);
        if (prop == "ZJitterWidth") return Value::scalar(0.9, mr);
        if (prop == "XJitterDirection") return Value::fromString("both", mr);
        if (prop == "YJitterDirection") return Value::fromString("both", mr);
        if (prop == "ZJitterDirection") return Value::fromString("both", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("scatter", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Bar:
        if (prop == "BarLayout") return Value::fromString("grouped", mr);
        if (prop == "BarWidth") return Value::scalar(0.8, mr);
        if (prop == "GroupWidth") return Value::scalar(0.8, mr);
        if (prop == "GroupWidthMode") return Value::fromString("auto", mr);
        if (prop == "EdgeColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "EdgeAlpha") return Value::scalar(1.0, mr);
        if (prop == "FaceColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.066, 0.443, 0.745}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "FaceColorMode") return Value::fromString("auto", mr);
        if (prop == "CData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "CDataMode") return Value::fromString("auto", mr);
        if (prop == "FaceAlpha") return Value::scalar(1.0, mr);
        if (prop == "Horizontal") return Value::fromString("off", mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "XEndPoints") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YEndPoints") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Labels") return Value::fromString("", mr);
        if (prop == "LabelLocation") return Value::fromString("end-outside", mr);
        if (prop == "LabelLocationMode") return Value::fromString("auto", mr);
        if (prop == "LabelColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.0, 0.0, 0.0}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "LabelColorMode") return Value::fromString("auto", mr);
        if (prop == "FontName") return Value::fromString("Helvetica", mr);
        if (prop == "FontSize") return Value::scalar(10.0, mr);
        if (prop == "FontWeight") return Value::fromString("normal", mr);
        if (prop == "FontAngle") return Value::fromString("normal", mr);
        if (prop == "Interpreter") return Value::fromString("tex", mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("bar", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("auto", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        if (prop == "BaseValue") return Value::scalar(0.0, mr);
        if (prop == "ShowBaseLine") return Value::fromString("on", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Stem:
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("auto", mr);
        if (prop == "XVariable") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataMode") return Value::fromString("manual", mr);
        if (prop == "YVariable") return Value::fromString("", mr);
        if (prop == "ZData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "ZDataMode") return Value::fromString("auto", mr);
        if (prop == "ZVariable") return Value::fromString("", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        if (prop == "ZDataSource") return Value::fromString("", mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.066, 0.443, 0.745}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "ColorMode") return Value::fromString("auto", mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineStyleMode") return Value::fromString("auto", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "Marker") return Value::fromString("o", mr);
        if (prop == "MarkerMode") return Value::fromString("auto", mr);
        if (prop == "MarkerSize") return Value::scalar(6.0, mr);
        if (prop == "MarkerEdgeColor") return Value::fromString("auto", mr);
        if (prop == "MarkerFaceColor") return Value::fromString("none", mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("stem", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        if (prop == "BaseValue") return Value::scalar(0.0, mr);
        if (prop == "ShowBaseLine") return Value::fromString("on", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::ErrorBar:
        if (prop == "AlignVertexCenters") return Value::fromString("on", mr);
        if (prop == "CapSize") return Value::scalar(6.0, mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.066, 0.443, 0.745}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "ColorMode") return Value::fromString("auto", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineStyleMode") return Value::fromString("auto", mr);
        if (prop == "Marker") return Value::fromString("none", mr);
        if (prop == "MarkerMode") return Value::fromString("auto", mr);
        if (prop == "MarkerEdgeColor") return Value::fromString("auto", mr);
        if (prop == "MarkerFaceColor") return Value::fromString("none", mr);
        if (prop == "MarkerSize") return Value::scalar(6.0, mr);
        if (prop == "XNegativeDelta") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XNegativeDeltaSource") return Value::fromString("", mr);
        if (prop == "XPositiveDelta") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XPositiveDeltaSource") return Value::fromString("", mr);
        if (prop == "YNegativeDelta") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YNegativeDeltaSource") return Value::fromString("", mr);
        if (prop == "YPositiveDelta") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YPositiveDeltaSource") return Value::fromString("", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("errorbar", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("manual", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Area:
        if (prop == "AlignVertexCenters") return Value::fromString("off", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "EdgeColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "EdgeAlpha") return Value::scalar(1.0, mr);
        if (prop == "FaceColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.066, 0.443, 0.745}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "FaceColorMode") return Value::fromString("auto", mr);
        if (prop == "FaceAlpha") return Value::scalar(1.0, mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("area", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("auto", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        if (prop == "BaseValue") return Value::scalar(0.0, mr);
        if (prop == "ShowBaseLine") return Value::fromString("on", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::FunctionLine:
        if (prop == "Type") return Value::fromString("functionline", mr);
        return factoryDefaultCharts2d(ClassId::Line, prop, mr);
    case ClassId::ParameterizedFunctionLine:
        if (prop == "Type") return Value::fromString("parameterizedfunctionline", mr);
        return factoryDefaultCharts2d(ClassId::Line, prop, mr);
    default:
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    }
}

} // namespace numkit::gfx
