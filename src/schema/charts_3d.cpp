// src/graphics/schema_charts_3d.cpp
//
// Surface, Patch, Quiver, Histogram, Stair, and AnimatedLine property schemas.

#include "schema/schema_internal.hpp"

namespace numkit::gfx {

namespace {

inline constexpr PropertySpec kSurfaceProps[] = {
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CData", PropKind::DoubleArray, PropFlag::AffectsLimits, "CDataMode", nullptr, 0, 0},
    {"CDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"AlphaData", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_20, detail::schemaArrayLen(detail::kP3Enum_20), 0},
    {"EdgeAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_21, detail::schemaArrayLen(detail::kP3Enum_21), 0},
    {"FaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_20, detail::schemaArrayLen(detail::kP3Enum_20), 0},
    {"FaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_21, detail::schemaArrayLen(detail::kP3Enum_21), 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlignVertexCenters", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AmbientStrength", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DiffuseStrength", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SpecularStrength", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SpecularExponent", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SpecularColorReflectance", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Marker", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_2, detail::schemaArrayLen(detail::kP3Enum_2), 0},
    {"MarkerSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MarkerEdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_9, detail::schemaArrayLen(detail::kP3Enum_9), 0},
    {"MarkerFaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_9, detail::schemaArrayLen(detail::kP3Enum_9), 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CDataMapping", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_22, detail::schemaArrayLen(detail::kP3Enum_22), 0},
    {"AlphaDataMapping", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_11, detail::schemaArrayLen(detail::kP3Enum_11), 0},
    {"MeshStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_23, detail::schemaArrayLen(detail::kP3Enum_23), 0},
    {"EdgeLighting", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_24, detail::schemaArrayLen(detail::kP3Enum_24), 0},
    {"FaceLighting", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_24, detail::schemaArrayLen(detail::kP3Enum_24), 0},
    {"BackFaceLighting", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_25, detail::schemaArrayLen(detail::kP3Enum_25), 0},
    {"VertexNormalsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"VertexNormals", PropKind::DoubleArray, PropFlag::None, "VertexNormalsMode", nullptr, 0, 0},
    {"FaceNormalsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"FaceNormals", PropKind::DoubleArray, PropFlag::None, "FaceNormalsMode", nullptr, 0, 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, "YDataMode", nullptr, 0, 0},
    {"YDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"ZData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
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
inline constexpr ClassSchema kSurfaceSchema{
    ClassId::Surface, "matlab.graphics.chart.primitive.Surface", "surface", "Surface",
    kSurfaceProps, sizeof(kSurfaceProps) / sizeof(kSurfaceProps[0])
};

inline constexpr PropertySpec kPatchProps[] = {
    {"CDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"CDataMapping", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_22, detail::schemaArrayLen(detail::kP3Enum_22), 0},
    {"FaceVertexCData", PropKind::DoubleArray, PropFlag::None, "FaceVertexCDataMode", nullptr, 0, 0},
    {"FaceVertexCDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_26, detail::schemaArrayLen(detail::kP3Enum_26), 0},
    {"FaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_26, detail::schemaArrayLen(detail::kP3Enum_26), 0},
    {"Faces", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineJoin", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_4, detail::schemaArrayLen(detail::kP3Enum_4), 0},
    {"VertexNormals", PropKind::DoubleArray, PropFlag::None, "VertexNormalsMode", nullptr, 0, 0},
    {"VertexNormalsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"FaceNormals", PropKind::DoubleArray, PropFlag::None, "FaceNormalsMode", nullptr, 0, 0},
    {"FaceNormalsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"AmbientStrength", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DiffuseStrength", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SpecularStrength", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SpecularExponent", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SpecularColorReflectance", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Marker", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_2, detail::schemaArrayLen(detail::kP3Enum_2), 0},
    {"MarkerEdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_9, detail::schemaArrayLen(detail::kP3Enum_9), 0},
    {"MarkerFaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_9, detail::schemaArrayLen(detail::kP3Enum_9), 0},
    {"MarkerSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Vertices", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"Clipping", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlignVertexCenters", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlphaDataMapping", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_11, detail::schemaArrayLen(detail::kP3Enum_11), 0},
    {"CData", PropKind::DoubleArray, PropFlag::AffectsLimits, "CDataMode", nullptr, 0, 0},
    {"FaceVertexAlphaData", PropKind::DoubleArray, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_21, detail::schemaArrayLen(detail::kP3Enum_21), 0},
    {"FaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_21, detail::schemaArrayLen(detail::kP3Enum_21), 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"ZData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"FaceLighting", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_24, detail::schemaArrayLen(detail::kP3Enum_24), 0},
    {"EdgeLighting", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_24, detail::schemaArrayLen(detail::kP3Enum_24), 0},
    {"BackFaceLighting", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_25, detail::schemaArrayLen(detail::kP3Enum_25), 0},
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
};
inline constexpr ClassSchema kPatchSchema{
    ClassId::Patch, "matlab.graphics.primitive.Patch", "patch", "Patch",
    kPatchProps, sizeof(kPatchProps) / sizeof(kPatchProps[0])
};

inline constexpr PropertySpec kQuiverProps[] = {
    {"AlignVertexCenters", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AutoScale", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AutoScaleFactor", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ScaleFactor", PropKind::DoubleScalar, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, "ColorMode", nullptr, 0, 0},
    {"ColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, "LineStyleMode", detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineStyleMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Marker", PropKind::Enum, PropFlag::None, "MarkerMode", detail::kP3Enum_2, detail::schemaArrayLen(detail::kP3Enum_2), 0},
    {"MarkerMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"MarkerEdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"MarkerFaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"MarkerSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"MaxHeadSize", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ShowArrowHead", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Alignment", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_27, detail::schemaArrayLen(detail::kP3Enum_27), 0},
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, "YDataMode", nullptr, 0, 0},
    {"YDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"ZData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"ZDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"UData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"UDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"VData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"VDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"WData", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"WDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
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
    {"DataTipTemplate", PropKind::Any, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
};
inline constexpr ClassSchema kQuiverSchema{
    ClassId::Quiver, "matlab.graphics.chart.primitive.Quiver", "quiver", "Quiver",
    kQuiverProps, sizeof(kQuiverProps) / sizeof(kQuiverProps[0])
};

inline constexpr PropertySpec kHistogramProps[] = {
    {"Data", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"BinCounts", PropKind::DoubleArray, PropFlag::None, "BinCountsMode", nullptr, 0, 0},
    {"NumBins", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BinEdges", PropKind::DoubleArray, PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
    {"BinWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BinMethod", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_29, detail::schemaArrayLen(detail::kP3Enum_29), 0},
    {"BinLimits", PropKind::DoubleArray, PropFlag::None, "BinLimitsMode", nullptr, 0, 0},
    {"Normalization", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_30, detail::schemaArrayLen(detail::kP3Enum_30), 0},
    {"FaceColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"EdgeColor", PropKind::ColorOrAutoNone, PropFlag::None, nullptr, detail::kP3Enum_3, detail::schemaArrayLen(detail::kP3Enum_3), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"BinCountsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"BinLimitsMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"Orientation", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_31, detail::schemaArrayLen(detail::kP3Enum_31), 0},
    {"DisplayStyle", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_32, detail::schemaArrayLen(detail::kP3Enum_32), 0},
    {"FaceAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"EdgeAlpha", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Values", PropKind::DoubleArray, PropFlag::ReadOnly | PropFlag::AffectsLimits, nullptr, nullptr, 0, 0},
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
    {"ContextMenu", PropKind::Handle, PropFlag::None, nullptr, nullptr, 0, 0},
    {"BusyAction", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_6, detail::schemaArrayLen(detail::kP3Enum_6), 0},
    {"BeingDeleted", PropKind::OnOff, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Interruptible", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
    {"CreateFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"DeleteFcn", PropKind::Callback, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Type", PropKind::String, PropFlag::ReadOnly, nullptr, nullptr, 0, 0},
    {"Tag", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"UserData", PropKind::Any, PropFlag::None, nullptr, nullptr, 0, 0},
    {"SeriesIndex", PropKind::DoubleScalar, PropFlag::None, nullptr, detail::kP3Enum_8, detail::schemaArrayLen(detail::kP3Enum_8), 0},
};
inline constexpr ClassSchema kHistogramSchema{
    ClassId::Histogram, "matlab.graphics.chart.primitive.Histogram", "histogram", "Histogram",
    kHistogramProps, sizeof(kHistogramProps) / sizeof(kHistogramProps[0])
};

inline constexpr PropertySpec kStairProps[] = {
    {"XData", PropKind::DoubleArray, PropFlag::AffectsLimits, "XDataMode", nullptr, 0, 0},
    {"XDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"XVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YData", PropKind::DoubleArray, PropFlag::AffectsLimits, "YDataMode", nullptr, 0, 0},
    {"YDataMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"YVariable", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"XDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
    {"YDataSource", PropKind::String, PropFlag::None, nullptr, nullptr, 0, 0},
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
};
inline constexpr ClassSchema kStairSchema{
    ClassId::Stair, "matlab.graphics.chart.primitive.Stair", "stair", "Stair",
    kStairProps, sizeof(kStairProps) / sizeof(kStairProps[0])
};

inline constexpr PropertySpec kAnimatedLineProps[] = {
    {"MaximumNumPoints", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"Color", PropKind::ColorOrAutoNone, PropFlag::None, "ColorMode", nullptr, 0, 0},
    {"ColorMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineStyle", PropKind::Enum, PropFlag::None, "LineStyleMode", detail::kP3Enum_1, detail::schemaArrayLen(detail::kP3Enum_1), 0},
    {"LineStyleMode", PropKind::Enum, PropFlag::None, nullptr, detail::kP3Enum_0, detail::schemaArrayLen(detail::kP3Enum_0), 0},
    {"LineWidth", PropKind::DoubleScalar, PropFlag::None, nullptr, nullptr, 0, 0},
    {"AlignVertexCenters", PropKind::OnOff, PropFlag::None, nullptr, nullptr, 0, 0},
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
};
inline constexpr ClassSchema kAnimatedLineSchema{
    ClassId::AnimatedLine, "matlab.graphics.animation.AnimatedLine", "animatedline", "AnimatedLine",
    kAnimatedLineProps, sizeof(kAnimatedLineProps) / sizeof(kAnimatedLineProps[0])
};


} // anonymous namespace

const ClassSchema &surfaceSchema() noexcept { return kSurfaceSchema; }
const ClassSchema &patchSchema() noexcept { return kPatchSchema; }
const ClassSchema &quiverSchema() noexcept { return kQuiverSchema; }
const ClassSchema &histogramSchema() noexcept { return kHistogramSchema; }
const ClassSchema &stairSchema() noexcept { return kStairSchema; }
const ClassSchema &animatedLineSchema() noexcept { return kAnimatedLineSchema; }

Value factoryDefaultCharts3d(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    switch (cls) {
    case ClassId::Surface:
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        if (prop == "CDataSource") return Value::fromString("", mr);
        if (prop == "ZDataSource") return Value::fromString("", mr);
        if (prop == "CData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "CDataMode") return Value::fromString("auto", mr);
        if (prop == "AlphaData") return Value::scalar(1.0, mr);
        if (prop == "EdgeColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "EdgeAlpha") return Value::scalar(1.0, mr);
        if (prop == "FaceColor") return Value::fromString("flat", mr);
        if (prop == "FaceAlpha") return Value::scalar(1.0, mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "AlignVertexCenters") return Value::fromString("off", mr);
        if (prop == "AmbientStrength") return Value::scalar(0.3, mr);
        if (prop == "DiffuseStrength") return Value::scalar(0.6, mr);
        if (prop == "SpecularStrength") return Value::scalar(0.9, mr);
        if (prop == "SpecularExponent") return Value::scalar(10.0, mr);
        if (prop == "SpecularColorReflectance") return Value::scalar(1.0, mr);
        if (prop == "Marker") return Value::fromString("none", mr);
        if (prop == "MarkerSize") return Value::scalar(6.0, mr);
        if (prop == "MarkerEdgeColor") return Value::fromString("auto", mr);
        if (prop == "MarkerFaceColor") return Value::fromString("none", mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "CDataMapping") return Value::fromString("scaled", mr);
        if (prop == "AlphaDataMapping") return Value::fromString("scaled", mr);
        if (prop == "MeshStyle") return Value::fromString("both", mr);
        if (prop == "EdgeLighting") return Value::fromString("none", mr);
        if (prop == "FaceLighting") return Value::fromString("flat", mr);
        if (prop == "BackFaceLighting") return Value::fromString("reverselit", mr);
        if (prop == "VertexNormalsMode") return Value::fromString("auto", mr);
        if (prop == "FaceNormalsMode") return Value::fromString("auto", mr);
        if (prop == "FaceNormals") return ([&](){ static constexpr keel::f64 kV[3] = {-0.4082482904638631, -0.8164965809277261, 0.4082482904638631}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("auto", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataMode") return Value::fromString("auto", mr);
        if (prop == "ZData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("surface", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Patch:
        if (prop == "CDataMode") return Value::fromString("auto", mr);
        if (prop == "CDataMapping") return Value::fromString("scaled", mr);
        if (prop == "FaceVertexCData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "FaceVertexCDataMode") return Value::fromString("auto", mr);
        if (prop == "EdgeColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "FaceColor") return ([&](){ static constexpr keel::f64 kV[3] = {1.0, 0.0, 0.0}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "Faces") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "LineJoin") return Value::fromString("miter", mr);
        if (prop == "VertexNormalsMode") return Value::fromString("auto", mr);
        if (prop == "FaceNormalsMode") return Value::fromString("auto", mr);
        if (prop == "AmbientStrength") return Value::scalar(0.3, mr);
        if (prop == "DiffuseStrength") return Value::scalar(0.6, mr);
        if (prop == "SpecularStrength") return Value::scalar(0.9, mr);
        if (prop == "SpecularExponent") return Value::scalar(10.0, mr);
        if (prop == "SpecularColorReflectance") return Value::scalar(1.0, mr);
        if (prop == "Marker") return Value::fromString("none", mr);
        if (prop == "MarkerEdgeColor") return Value::fromString("auto", mr);
        if (prop == "MarkerFaceColor") return Value::fromString("none", mr);
        if (prop == "MarkerSize") return Value::scalar(6.0, mr);
        if (prop == "Vertices") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "AlignVertexCenters") return Value::fromString("off", mr);
        if (prop == "AlphaDataMapping") return Value::fromString("scaled", mr);
        if (prop == "CData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "FaceVertexAlphaData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "EdgeAlpha") return Value::scalar(1.0, mr);
        if (prop == "FaceAlpha") return Value::scalar(1.0, mr);
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "ZData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "FaceLighting") return Value::fromString("flat", mr);
        if (prop == "EdgeLighting") return Value::fromString("none", mr);
        if (prop == "BackFaceLighting") return Value::fromString("reverselit", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("patch", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Quiver:
        if (prop == "AlignVertexCenters") return Value::fromString("off", mr);
        if (prop == "AutoScale") return Value::fromString("on", mr);
        if (prop == "AutoScaleFactor") return Value::scalar(0.9, mr);
        if (prop == "ScaleFactor") return Value::scalar(0.9, mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.066, 0.443, 0.745}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "ColorMode") return Value::fromString("auto", mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineStyleMode") return Value::fromString("auto", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "Marker") return Value::fromString("none", mr);
        if (prop == "MarkerMode") return Value::fromString("auto", mr);
        if (prop == "MarkerEdgeColor") return Value::fromString("auto", mr);
        if (prop == "MarkerFaceColor") return Value::fromString("none", mr);
        if (prop == "MarkerSize") return Value::scalar(6.0, mr);
        if (prop == "MaxHeadSize") return Value::scalar(0.2, mr);
        if (prop == "ShowArrowHead") return Value::fromString("on", mr);
        if (prop == "Alignment") return Value::fromString("tail", mr);
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("manual", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataMode") return Value::fromString("manual", mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
        if (prop == "ZData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "ZDataSource") return Value::fromString("", mr);
        if (prop == "UData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "UDataSource") return Value::fromString("", mr);
        if (prop == "VData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "VDataSource") return Value::fromString("", mr);
        if (prop == "WData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "WDataSource") return Value::fromString("", mr);
        if (prop == "Clipping") return Value::fromString("on", mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("quiver", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Histogram:
        if (prop == "Data") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "BinCounts") return ([&](){ static constexpr keel::f64 kV[3] = {1.0, 2.0, 3.0}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "NumBins") return Value::scalar(0.0, mr);
        if (prop == "BinEdges") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "BinWidth") return Value::scalar(1.0, mr);
        if (prop == "BinMethod") return Value::fromString("auto", mr);
        if (prop == "BinLimits") return ([&](){ static constexpr keel::f64 kV[2] = {0.0, 1.0}; return detail::makeSchemaVec(kV, 2, mr); })();
        if (prop == "Normalization") return Value::fromString("count", mr);
        if (prop == "FaceColor") return Value::fromString("auto", mr);
        if (prop == "EdgeColor") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "BinCountsMode") return Value::fromString("auto", mr);
        if (prop == "BinLimitsMode") return Value::fromString("auto", mr);
        if (prop == "Orientation") return Value::fromString("vertical", mr);
        if (prop == "DisplayStyle") return Value::fromString("bar", mr);
        if (prop == "FaceAlpha") return Value::scalar(0.6, mr);
        if (prop == "EdgeAlpha") return Value::scalar(1.0, mr);
        if (prop == "Values") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("histogram", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::Stair:
        if (prop == "XData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "XDataMode") return Value::fromString("auto", mr);
        if (prop == "XVariable") return Value::fromString("", mr);
        if (prop == "YData") return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "YDataMode") return Value::fromString("manual", mr);
        if (prop == "YVariable") return Value::fromString("", mr);
        if (prop == "XDataSource") return Value::fromString("", mr);
        if (prop == "YDataSource") return Value::fromString("", mr);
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
        if (prop == "Visible") return Value::fromString("on", mr);
        if (prop == "HandleVisibility") return Value::fromString("on", mr);
        if (prop == "ButtonDownFcn") return Value::fromString("", mr);
        if (prop == "BusyAction") return Value::fromString("queue", mr);
        if (prop == "BeingDeleted") return Value::fromString("off", mr);
        if (prop == "Interruptible") return Value::fromString("on", mr);
        if (prop == "CreateFcn") return Value::fromString("", mr);
        if (prop == "DeleteFcn") return Value::fromString("", mr);
        if (prop == "Type") return Value::fromString("stair", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    case ClassId::AnimatedLine:
        if (prop == "MaximumNumPoints") return Value::scalar(1000000.0, mr);
        if (prop == "Color") return ([&](){ static constexpr keel::f64 kV[3] = {0.12941176470588237, 0.12941176470588237, 0.12941176470588237}; return detail::makeSchemaVec(kV, 3, mr); })();
        if (prop == "ColorMode") return Value::fromString("auto", mr);
        if (prop == "LineStyle") return Value::fromString("-", mr);
        if (prop == "LineStyleMode") return Value::fromString("auto", mr);
        if (prop == "LineWidth") return Value::scalar(0.5, mr);
        if (prop == "AlignVertexCenters") return Value::fromString("off", mr);
        if (prop == "Marker") return Value::fromString("none", mr);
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
        if (prop == "Type") return Value::fromString("animatedline", mr);
        if (prop == "Tag") return Value::fromString("", mr);
        if (prop == "Selected") return Value::fromString("off", mr);
        if (prop == "SelectionHighlight") return Value::fromString("on", mr);
        if (prop == "HitTest") return Value::fromString("on", mr);
        if (prop == "PickableParts") return Value::fromString("visible", mr);
        if (prop == "DisplayName") return Value::fromString("", mr);
        if (prop == "SeriesIndex") return Value::fromString("none", mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    default: return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    }
}

} // namespace numkit::gfx
