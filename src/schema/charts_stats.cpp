// src/graphics/schema_charts_stats.cpp
//
// Contour, Image, TextBox, Light, BoxChart, Histogram2, HeatmapChart, Rectangle,
// and Group schemas plus Phase-3 factory default dispatch.

#include "schema/schema_internal.hpp"

namespace numkit::gfx {

namespace {

inline constexpr PropertySpec kContourProps[] = {
    {"ContourMatrix", PropKind::DoubleArray, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"ZLocation", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_28, detail::schemaArrayLen(detail::kP3Enum_28), 0},
    {"LabelColor", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_12, detail::schemaArrayLen(detail::kP3Enum_12), 0},
    {"LabelSpacing", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LabelFormat", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LevelList", PropKind::DoubleArray, PropFlag::None, "LevelListMode", nullptr, 0, 0},
    {"LevelListMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LevelStep", PropKind::DoubleScalar, PropFlag::None, "LevelStepMode", nullptr, 0, 0},
    {"LevelStepMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"FaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_9, detail::schemaArrayLen(detail::kP3Enum_9), 0},
    {"FaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_9, detail::schemaArrayLen(detail::kP3Enum_9), 0},
    {"EdgeAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ShowText", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"TextList", PropKind::DoubleArray, PropFlag::None, "TextListMode", nullptr, 0, 0},
    {"TextListMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"TextStep", PropKind::DoubleScalar, PropFlag::None, "TextStepMode", nullptr, 0, 0},
    {"TextStepMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, "YDataMode", nullptr, 0, 0},
    {"YDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"ZDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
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
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kContourSchema{
    ClassId::Contour, "matlab.graphics.chart.primitive.Contour", "contour", "Contour",
    kContourProps, sizeof(kContourProps) / sizeof(kContourProps[0])
};

inline constexpr PropertySpec kImageProps[] = {
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Interpolation", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_33, detail::schemaArrayLen(detail::kP3Enum_33), 0},
    {"AlphaData", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlphaDataMapping", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_11, detail::schemaArrayLen(detail::kP3Enum_11), 0},
    {"CData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"CDataMapping", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_22, detail::schemaArrayLen(detail::kP3Enum_22), 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"MaxRenderedResolution", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_34, detail::schemaArrayLen(detail::kP3Enum_34), 0},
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
};
inline constexpr ClassSchema kImageSchema{
    ClassId::Image, "matlab.graphics.primitive.Image", "image", "Image",
    kImageProps, sizeof(kImageProps) / sizeof(kImageProps[0])
};

inline constexpr PropertySpec kTextBoxProps[] = {
    {"BackgroundColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FitBoxToText", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontAngle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_18, detail::schemaArrayLen(detail::kP3Enum_18), 0},
    {"FontName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontUnits", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_35, detail::schemaArrayLen(detail::kP3Enum_35), 0},
    {"FontSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontWeight", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_17, detail::schemaArrayLen(detail::kP3Enum_17), 0},
    {"HorizontalAlignment", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_36, detail::schemaArrayLen(detail::kP3Enum_36), 0},
    {"Interpreter", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_19, detail::schemaArrayLen(detail::kP3Enum_19), 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Margin", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Rotation", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"String", PropKind::StringOrCellStr, PropFlag::None, nullptr, nullptr, 0, 0},
    {"VerticalAlignment", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_37, detail::schemaArrayLen(detail::kP3Enum_37), 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Position", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units", PropKind::Enum, PropFlag::PreserveOnReset, nullptr, detail::kP3Enum_38, detail::schemaArrayLen(detail::kP3Enum_38), 0},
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
};
inline constexpr ClassSchema kTextBoxSchema{
    ClassId::TextBox, "matlab.graphics.shape.TextBox", "textboxshape", "TextBox",
    kTextBoxProps, sizeof(kTextBoxProps) / sizeof(kTextBoxProps[0])
};

// ── Light (matlab.graphics.primitive.Light) — 21 public visible properties ─
inline constexpr PropertySpec kLightProps[] = {
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Style", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Position", PropKind::DoubleVec, PropFlag::None, nullptr, nullptr, 0, 3},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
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
};
inline constexpr ClassSchema kLightSchema{
    ClassId::Light, "matlab.graphics.primitive.Light", "light", "Light",
    kLightProps, sizeof(kLightProps) / sizeof(kLightProps[0])
};

// ── BoxChart (matlab.graphics.chart.primitive.BoxChart) — 53 public props ─
inline constexpr PropertySpec kBoxChartProps[] = {
    {"XData", PropKind::Any, PropFlag::None, "XDataMode", nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::None, "YDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YDataMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BoxWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BoxFaceColor", PropKind::ColorOrAutoNone, PropFlag::None, "BoxFaceColorMode", nullptr, 0, 0},
    {"BoxEdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, "BoxEdgeColorMode", nullptr, 0, 0},
    {"BoxMedianLineColor", PropKind::ColorOrAutoNone, PropFlag::None, "BoxMedianLineColorMode", nullptr, 0, 0},
    {"BoxFaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CapWidth", PropKind::DoubleScalar, PropFlag::None, "CapWidthMode", nullptr, 0, 0},
    {"WhiskerLineColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"WhiskerLineStyle", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MarkerColor", PropKind::ColorOrAutoNone, PropFlag::None, "MarkerColorMode", nullptr, 0, 0},
    {"MarkerSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MarkerStyle", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Orientation", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorGroupLayout", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Notch", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"JitterOutliers", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorGroupWidth", PropKind::DoubleScalar, PropFlag::None, "ColorGroupWidthMode", nullptr, 0, 0},
    {"BoxFaceColorMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BoxEdgeColorMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BoxMedianLineColorMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CapWidthMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MarkerColorMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorGroupWidthMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"SourceTable", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"HitTest", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_7, detail::schemaArrayLen(detail::kP3Enum_7), 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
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
};
inline constexpr ClassSchema kBoxChartSchema{
    ClassId::BoxChart, "matlab.graphics.chart.primitive.BoxChart", "boxchart", "Boxchart",
    kBoxChartProps, sizeof(kBoxChartProps) / sizeof(kBoxChartProps[0])
};

// ── Histogram2 (matlab.graphics.chart.primitive.Histogram2) — 45 public props
inline constexpr PropertySpec kHistogram2Props[] = {
    {"Data", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BinCounts", PropKind::DoubleArray, PropFlag::None, "BinCountsMode", nullptr, 0, 0},
    {"NumBins", PropKind::DoubleVec, PropFlag::None, nullptr, nullptr, 2, 0},
    {"XBinEdges", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YBinEdges", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BinWidth", PropKind::DoubleVec, PropFlag::None, nullptr, nullptr, 2, 0},
    {"BinMethod", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XBinLimits", PropKind::DoubleVec, PropFlag::None, "XBinLimitsMode", nullptr, 2, 0},
    {"YBinLimits", PropKind::DoubleVec, PropFlag::None, "YBinLimitsMode", nullptr, 2, 0},
    {"Normalization", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FaceLighting", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BinCountsMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XBinLimitsMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YBinLimitsMode", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DisplayStyle", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ShowEmptyBins", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Values", PropKind::DoubleArray, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Children", PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"DisplayName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Annotation", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Selected", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SelectionHighlight", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HitTest", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"PickableParts", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_7, detail::schemaArrayLen(detail::kP3Enum_7), 0},
    {"ButtonDownFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ContextMenu", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_6, detail::schemaArrayLen(detail::kP3Enum_6), 0},
    {"BeingDeleted", PropKind::OnOff, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Interruptible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CreateFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DeleteFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Type", PropKind::String, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Tag", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"UserData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kHistogram2Schema{
    ClassId::Histogram2, "matlab.graphics.chart.primitive.Histogram2", "histogram2", "Histogram2",
    kHistogram2Props, sizeof(kHistogram2Props) / sizeof(kHistogram2Props[0])
};

// ── HeatmapChart (matlab.graphics.chart.HeatmapChart) — 40 public props ──
inline constexpr PropertySpec kHeatmapChartProps[] = {
    {"Title", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XLabel", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YLabel", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Interpreter", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SourceTable", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorMethod", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorData", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XDisplayData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YDisplayData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XDisplayLabels", PropKind::StringOrCellStr, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YDisplayLabels", PropKind::StringOrCellStr, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XLimits", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YLimits", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorLimits", PropKind::DoubleVec, PropFlag::None, nullptr, nullptr, 2, 0},
    {"ColorDisplayData", PropKind::DoubleArray, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"MissingDataColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Colormap", PropKind::DoubleMatrix, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CellLabelFormat", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CellLabelColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"GridVisible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FontName", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorScaling", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MissingDataLabel", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ColorbarVisible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"OuterPosition", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 4, 0},
    {"Units", PropKind::String, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"InnerPosition", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 4, 0},
    {"Position", PropKind::DoubleVec, PropFlag::PreserveOnReset, nullptr, nullptr, 4, 0},
    {"PositionConstraint", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Parent", PropKind::Handle, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Visible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_5, detail::schemaArrayLen(detail::kP3Enum_5), 0},
    {"Layout", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kHeatmapChartSchema{
    ClassId::HeatmapChart, "matlab.graphics.chart.HeatmapChart", "heatmap", "Heatmap",
    kHeatmapChartProps, sizeof(kHeatmapChartProps) / sizeof(kHeatmapChartProps[0])
};

// ── Rectangle (matlab.graphics.primitive.Rectangle) ─────────────────────
inline constexpr PropertySpec kRectangleProps[] = {
    {"Position", PropKind::DoubleVec, PropFlag::AffectsLimits, nullptr, nullptr, 0, 4},
    {"Curvature", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"FaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlignVertexCenters", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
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
};
inline constexpr ClassSchema kRectangleSchema{
    ClassId::Rectangle, "matlab.graphics.primitive.Rectangle", "rectangle", "Rectangle",
    kRectangleProps, sizeof(kRectangleProps) / sizeof(kRectangleProps[0])
};

// ── Group (matlab.graphics.primitive.Group) ─────────────────────────────
inline constexpr PropertySpec kGroupProps[] = {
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
};
inline constexpr ClassSchema kGroupSchema{
    ClassId::Group, "matlab.graphics.primitive.Group", "hggroup", "Group",
    kGroupProps, sizeof(kGroupProps) / sizeof(kGroupProps[0])
};

// ── HgTransform (matlab.graphics.primitive.Transform) ───────────────────
inline constexpr PropertySpec kHgTransformProps[] = {
    {"Matrix", PropKind::DoubleMatrix, PropFlag::AffectsLimits, nullptr, nullptr, 0, 4},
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
};
inline constexpr ClassSchema kHgTransformSchema{
    ClassId::HgTransform, "matlab.graphics.primitive.Transform", "hgtransform", "HgTransform",
    kHgTransformProps, sizeof(kHgTransformProps) / sizeof(kHgTransformProps[0])
};


} // anonymous namespace

const ClassSchema &contourSchema() noexcept { return kContourSchema; }
const ClassSchema &imageSchema() noexcept { return kImageSchema; }
const ClassSchema &textBoxSchema() noexcept { return kTextBoxSchema; }
const ClassSchema &lightSchema() noexcept { return kLightSchema; }
const ClassSchema &boxChartSchema() noexcept { return kBoxChartSchema; }
const ClassSchema &histogram2Schema() noexcept { return kHistogram2Schema; }
const ClassSchema &heatmapChartSchema() noexcept { return kHeatmapChartSchema; }
const ClassSchema &rectangleSchema() noexcept { return kRectangleSchema; }
const ClassSchema &groupSchema() noexcept { return kGroupSchema; }
const ClassSchema &hgTransformSchema() noexcept { return kHgTransformSchema; }

Value factoryDefaultChartsStats(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    switch (cls) {
    case ClassId::Contour:
        if (prop == "ContourMatrix") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "ZLocation") return Value::scalar(0.0, mr);
        if (prop == "LabelColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "LabelSpacing") return Value::scalar(144.0, mr);
        if (prop == "LevelList") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "LevelListMode") return Value::fromString("auto", mr);
        if (prop == "LevelStep") return Value::scalar(1.0, mr);
        if (prop == "LevelStepMode") return Value::fromString("auto", mr);
        if (prop == "FaceColor") return Value::fromString("none", mr);
        if (prop == "FaceAlpha") return Value::scalar(1.0, mr);
        if (prop == "EdgeColor") return Value::fromString("flat", mr);
        if (prop == "EdgeAlpha") return Value::scalar(1.0, mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "ShowText") return Value::fromString("off", mr);
        if (prop == "TextList") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "TextListMode") return Value::fromString("auto", mr);
        if (prop == "TextStep") return Value::scalar(1.0, mr);
        if (prop == "TextStepMode") return Value::fromString("auto", mr);
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("auto", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataMode") return Value::fromString("auto", mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        if (prop == "ZData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "ZDataSource") return Value::fromString("", mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("contour", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Image:
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "Interpolation") return Value::fromString("nearest", mr);
        if (prop == "AlphaData") return Value::scalar(1.0, mr);
        if (prop == "AlphaDataMapping") return Value::fromString("none", mr);
        if (prop == "CData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "CDataMapping") return Value::fromString("direct", mr);
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "MaxRenderedResolution") return Value::fromString("none", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("image", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::TextBox:
        if (prop == "BackgroundColor") return Value::fromString("none", mr);
        if (prop == "EdgeColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "FaceAlpha") return Value::scalar(1.0, mr);
        if (prop == "FitBoxToText") return Value::fromString("off", mr);
        if (prop == "FontAngle") return Value::fromString("normal", mr);
        if (prop == "FontName") return Value::fromString("Helvetica", mr);
        if (prop == "FontUnits") return Value::fromString("points", mr);
        if (prop == "FontSize") return Value::scalar(10.0, mr);
        if (prop == "FontWeight") return Value::fromString("normal", mr);
        if (prop == "HorizontalAlignment") return Value::fromString("left", mr);
        if (prop == "Interpreter") return Value::fromString("tex", mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "Margin") return Value::scalar(5.0, mr);
        if (prop == "Rotation") return Value::scalar(0.0, mr);
        if (prop == "String") return Value::fromString("", mr);
        if (prop == "VerticalAlignment") return Value::fromString("top", mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "Position") return ([&](){ static constexpr keel::f64 kV[4] = {0.1, 0.1, 0.2, 0.1}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "Units") return Value::fromString("normalized", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("textboxshape", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Light:
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {1.0, 1.0, 1.0}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "Style") return Value::fromString("infinite", mr);
        if (prop == "Position") return ([&](){ static constexpr keel::f64 kV[3] = {1.0, 0.0, 1.0}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "Type") return Value::fromString("light", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "ButtonDownFcn" || prop == "CreateFcn" || prop == "DeleteFcn") return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::BoxChart:
        if (prop == "XDataMode" || prop == "BoxFaceColorMode" || prop == "BoxEdgeColorMode"
            || prop == "BoxMedianLineColorMode" || prop == "CapWidthMode"
            || prop == "MarkerColorMode" || prop == "ColorGroupWidthMode") return Value::fromString("auto", mr);
        if (prop == "YDataMode") return Value::fromString("manual", mr);
        if (prop == "BoxWidth") return Value::scalar(0.5, mr);
        if (prop == "BoxFaceColor" || prop == "BoxEdgeColor" || prop == "BoxMedianLineColor" || prop == "MarkerColor")
            return ([&](){ static constexpr keel::f64 kV[3] = {0.066, 0.443, 0.745}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "BoxFaceAlpha") return Value::scalar(0.2, mr);
        if (prop == "CapWidth") return Value::scalar(0.25, mr);
        if (prop == "WhiskerLineColor")
            return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "LineWidth" || prop == "ColorGroupWidth" || prop == "SeriesIndex") return Value::scalar(1.0, mr);
        if (prop == "WhiskerLineStyle") return Value::fromString("-", mr);
        if (prop == "MarkerSize") return Value::scalar(6.0, mr);
        if (prop == "MarkerStyle") return Value::fromString("o", mr);
        if (prop == "Orientation") return Value::fromString("vertical", mr);
        if (prop == "ColorGroupLayout") return Value::fromString("grouped", mr);
        if (prop == "Clipping" || prop == "Visible" || prop == "HandleVisibility"
            || prop == "HitTest" || prop == "Interruptible" || prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "Notch" || prop == "JitterOutliers" || prop == "BeingDeleted" || prop == "Selected") return Value::fromString("off", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "Type") return Value::fromString("boxchart", mr);
        if (prop == "XVariable" || prop == "YVariable" || prop == "DisplayName" || prop == "Tag"
            || prop == "ButtonDownFcn" || prop == "CreateFcn" || prop == "DeleteFcn") return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Histogram2:
        if (prop == "NumBins") return ([&](){ static constexpr keel::f64 kV[2] = {1.0, 1.0}; return detail::makeSchemaVec(kV, 2, mr); })();
        if (prop == "BinWidth") return ([&](){ static constexpr keel::f64 kV[2] = {1.0, 1.0}; return detail::makeSchemaVec(kV, 2, mr); })();
        if (prop == "XBinLimits" || prop == "YBinLimits") return ([&](){ static constexpr keel::f64 kV[2] = {0.0, 1.0}; return detail::makeSchemaVec(kV, 2, mr); })();
        if (prop == "BinMethod" || prop == "FaceColor" || prop == "BinCountsMode"
            || prop == "XBinLimitsMode" || prop == "YBinLimitsMode") return Value::fromString("auto", mr);
        if (prop == "Normalization") return Value::fromString("count", mr);
        if (prop == "EdgeColor")
            return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "FaceLighting") return Value::fromString("lit", mr);
        if (prop == "DisplayStyle") return Value::fromString("bar3", mr);
        if (prop == "FaceAlpha" || prop == "EdgeAlpha" || prop == "SeriesIndex") return Value::scalar(1.0, mr);
        if (prop == "ShowEmptyBins" || prop == "Selected" || prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Visible" || prop == "HandleVisibility" || prop == "SelectionHighlight"
            || prop == "HitTest" || prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "Type") return Value::fromString("histogram2", mr);
        if (prop == "DisplayName" || prop == "Tag" || prop == "ButtonDownFcn"
            || prop == "CreateFcn" || prop == "DeleteFcn") return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::HeatmapChart:
        if (prop == "FontSize") return Value::scalar(10.0, mr);
        if (prop == "Interpreter") return Value::fromString("tex", mr);
        if (prop == "ColorMethod") return Value::fromString("none", mr);
        if (prop == "ColorLimits") return ([&](){ static constexpr keel::f64 kV[2] = {0.0, 1.0}; return detail::makeSchemaVec(kV, 2, mr); })();
        if (prop == "MissingDataColor" || prop == "FontColor")
            return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "CellLabelFormat") return Value::fromString("%0.4g", mr);
        if (prop == "CellLabelColor") return Value::fromString("auto", mr);
        if (prop == "GridVisible" || prop == "ColorbarVisible" || prop == "Visible" || prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "FontName") return Value::fromString("Helvetica", mr);
        if (prop == "ColorScaling") return Value::fromString("scaled", mr);
        if (prop == "MissingDataLabel") return Value::fromString("NaN", mr);
        if (prop == "OuterPosition") return ([&](){ static constexpr keel::f64 kV[4] = {0.0, 0.0, 1.0, 1.0}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "InnerPosition" || prop == "Position") return ([&](){ static constexpr keel::f64 kV[4] = {0.13, 0.11, 0.744849, 0.815}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "Units") return Value::fromString("normalized", mr);
        if (prop == "PositionConstraint") return Value::fromString("outerposition", mr);
        if (prop == "Title" || prop == "XLabel" || prop == "YLabel"
            || prop == "XVariable" || prop == "YVariable" || prop == "ColorVariable") return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Rectangle:
        if (prop == "Position") return ([&](){ static constexpr keel::f64 kV[4] = {0.0, 0.0, 1.0, 1.0}; return detail::makeSchemaVec(kV, 4, mr); })();
        if (prop == "Curvature") return ([&](){ static constexpr keel::f64 kV[2] = {0.0, 0.0}; return detail::makeSchemaVec(kV, 2, mr); })();
        if (prop == "FaceColor") return Value::fromString("none", mr);
        if (prop == "EdgeColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.0, 0.0, 0.0}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "AlignVertexCenters" || prop == "Selected" || prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Clipping" || prop == "Visible" || prop == "HandleVisibility"
            || prop == "SelectionHighlight" || prop == "HitTest" || prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "Type") return Value::fromString("rectangle", mr);
        if (prop == "Tag" || prop == "ButtonDownFcn" || prop == "CreateFcn" || prop == "DeleteFcn")
            return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Group:
    case ClassId::HgTransform:
        if (cls == ClassId::HgTransform && prop == "Matrix") {
            Value eye = Value::matrix(4, 4, ValueType::DOUBLE, mr);
            keel::f64 *d = eye.dataMut<keel::f64>();
            d[0] = 1.0; d[5] = 1.0; d[10] = 1.0; d[15] = 1.0;
            return eye;
        }
        if (prop == "Visible" || prop == "HandleVisibility" || prop == "SelectionHighlight"
            || prop == "HitTest" || prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "Selected" || prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "Type") return Value::fromString(cls == ClassId::HgTransform ? "hgtransform" : "hggroup", mr);
        if (prop == "Tag" || prop == "DisplayName" || prop == "ButtonDownFcn"
            || prop == "CreateFcn" || prop == "DeleteFcn") return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    default: return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    }
}

Value factoryDefaultPhase3(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    switch (cls) {
    case ClassId::Line:
    case ClassId::Scatter:
    case ClassId::Bar:
    case ClassId::Stem:
    case ClassId::ErrorBar:
    case ClassId::Area:
    case ClassId::FunctionLine:
    case ClassId::ParameterizedFunctionLine:
        return factoryDefaultCharts2d(cls, prop, mr);
    case ClassId::Surface:
    case ClassId::Patch:
    case ClassId::Quiver:
    case ClassId::Histogram:
    case ClassId::Stair:
    case ClassId::AnimatedLine:
        return factoryDefaultCharts3d(cls, prop, mr);
    default:
        return factoryDefaultChartsStats(cls, prop, mr);
    }
}

} // namespace numkit::gfx
