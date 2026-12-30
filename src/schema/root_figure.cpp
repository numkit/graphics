// src/graphics/property_schema.cpp
//
// Declarative Handle Graphics property schemas (Root, Figure, Theme, Placeholder),
// Reference-compatible property validators, and factory default values.

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/number.h>
#include <keel/ref.h>
#include <keel/string.h>
#include <keel/utf8.h>

#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx {

// Phase 2 schemas implemented in schema_axes_decor.cpp
const ClassSchema &axesSchema() noexcept;
const ClassSchema &numericRulerSchema() noexcept;
const ClassSchema &polarAxesSchema() noexcept;
const ClassSchema &tiledChartLayoutSchema() noexcept;
const ClassSchema &textSchema() noexcept;
const ClassSchema &legendSchema() noexcept;
const ClassSchema &colorBarSchema() noexcept;
const ClassSchema &constantLineSchema() noexcept;
Value factoryDefaultPhase2(ClassId cls, keel::StringRef prop, keel::Allocator *mr);

// Phase 3 schemas implemented in schema_charts.cpp
const ClassSchema &lineSchema() noexcept;
const ClassSchema &scatterSchema() noexcept;
const ClassSchema &barSchema() noexcept;
const ClassSchema &surfaceSchema() noexcept;
const ClassSchema &patchSchema() noexcept;
const ClassSchema &quiverSchema() noexcept;
const ClassSchema &contourSchema() noexcept;
const ClassSchema &stemSchema() noexcept;
const ClassSchema &errorBarSchema() noexcept;
const ClassSchema &histogramSchema() noexcept;
const ClassSchema &areaSchema() noexcept;
const ClassSchema &imageSchema() noexcept;
const ClassSchema &stairSchema() noexcept;
const ClassSchema &animatedLineSchema() noexcept;
const ClassSchema &textBoxSchema() noexcept;
const ClassSchema &lightSchema() noexcept;
const ClassSchema &boxChartSchema() noexcept;
const ClassSchema &histogram2Schema() noexcept;
const ClassSchema &heatmapChartSchema() noexcept;
const ClassSchema &rectangleSchema() noexcept;
const ClassSchema &groupSchema() noexcept;
const ClassSchema &hgTransformSchema() noexcept;
const ClassSchema &functionLineSchema() noexcept;
const ClassSchema &parameterizedFunctionLineSchema() noexcept;
Value factoryDefaultPhase3(ClassId cls, keel::StringRef prop, keel::Allocator *mr);

// Phase 4 schemas (ui_containers.cpp, ui_controls.cpp, ui_data_menus.cpp)
const ClassSchema &uiGridLayoutSchema() noexcept;
const ClassSchema &uiGridLayoutOptionsSchema() noexcept;
const ClassSchema &uiPanelSchema() noexcept;
const ClassSchema &uiTabGroupSchema() noexcept;
const ClassSchema &uiTabSchema() noexcept;
const ClassSchema &uiButtonGroupSchema() noexcept;
const ClassSchema &uiButtonSchema() noexcept;
const ClassSchema &uiStateButtonSchema() noexcept;
const ClassSchema &uiLabelSchema() noexcept;
const ClassSchema &uiCheckBoxSchema() noexcept;
const ClassSchema &uiRadioButtonSchema() noexcept;
const ClassSchema &uiSwitchSchema() noexcept;
const ClassSchema &uiToggleSwitchSchema() noexcept;
const ClassSchema &uiRockerSwitchSchema() noexcept;
const ClassSchema &uiSliderSchema() noexcept;
const ClassSchema &uiRangeSliderSchema() noexcept;
const ClassSchema &uiSpinnerSchema() noexcept;
const ClassSchema &uiEditFieldSchema() noexcept;
const ClassSchema &uiNumericEditFieldSchema() noexcept;
const ClassSchema &uiTextAreaSchema() noexcept;
const ClassSchema &uiDropDownSchema() noexcept;
const ClassSchema &uiListBoxSchema() noexcept;
const ClassSchema &uiLampSchema() noexcept;
const ClassSchema &uiToggleButtonSchema() noexcept;
const ClassSchema &uiHyperlinkSchema() noexcept;
const ClassSchema &uiHtmlSchema() noexcept;
const ClassSchema &uiImageSchema() noexcept;
const ClassSchema &uiTableSchema() noexcept;
const ClassSchema &uiTreeSchema() noexcept;
const ClassSchema &uiCheckBoxTreeSchema() noexcept;
const ClassSchema &uiTreeNodeSchema() noexcept;
const ClassSchema &uiMenuSchema() noexcept;
const ClassSchema &uiContextMenuSchema() noexcept;
const ClassSchema &uiToolbarSchema() noexcept;
const ClassSchema &uiPushToolSchema() noexcept;
const ClassSchema &uiToggleToolSchema() noexcept;
const ClassSchema &uiProgressDialogSchema() noexcept;
Value factoryDefaultUiContainers(ClassId cls, keel::StringRef prop, keel::Allocator *mr);
Value factoryDefaultUiControls(ClassId cls, keel::StringRef prop, keel::Allocator *mr);
Value factoryDefaultUiDataMenus(ClassId cls, keel::StringRef prop, keel::Allocator *mr);

namespace {

template <keel::usize N>
inline constexpr keel::usize arrayLen(const keel::StringRef (&)[N]) noexcept { return N; }

// ── Shared enum choice tables (verified against reference engine) ───────

inline constexpr keel::StringRef kUnitsChoices[] = {
    "inches", "centimeters", "characters", "normalized", "points", "pixels"
};
inline constexpr keel::StringRef kPaperUnitsChoices[] = {
    "inches", "centimeters", "normalized", "points"
};
inline constexpr keel::StringRef kHandleVisChoices[] = {
    "on", "callback", "off"
};
inline constexpr keel::StringRef kRendererChoices[] = {
    "painters", "opengl"
};
inline constexpr keel::StringRef kAutoManualChoices[] = {
    "auto", "manual"
};
inline constexpr keel::StringRef kSelectionTypeChoices[] = {
    "normal", "open", "extend", "alt"
};
inline constexpr keel::StringRef kFigNextPlotChoices[] = {
    "new", "add", "replace", "replacechildren"
};
inline constexpr keel::StringRef kMenuBarChoices[] = {
    "none", "figure"
};
inline constexpr keel::StringRef kToolBarChoices[] = {
    "none", "auto", "figure"
};
inline constexpr keel::StringRef kPointerChoices[] = {
    "arrow", "ibeam", "crosshair", "watch", "topl", "topr", "botl", "botr",
    "circle", "cross", "fleur", "custom", "left", "top", "right", "bottom", "hand"
};
inline constexpr keel::StringRef kBusyActionChoices[] = {
    "queue", "cancel"
};
inline constexpr keel::StringRef kWindowStyleChoices[] = {
    "normal", "modal", "docked", "alwaysontop"
};
inline constexpr keel::StringRef kWindowStateChoices[] = {
    "normal", "maximized", "minimized", "fullscreen"
};
inline constexpr keel::StringRef kPaperTypeChoices[] = {
    "usletter", "uslegal",
    "A0", "A1", "A2", "A3", "A4", "A5",
    "B0", "B1", "B2", "B3", "B4", "B5",
    "A", "B", "C", "D", "E",
    "arch-A", "arch-B", "arch-C", "arch-D", "arch-E",
    "tabloid", "<custom>"
};
inline constexpr keel::StringRef kPaperOrientationChoices[] = {
    "portrait", "landscape", "rotated"
};
inline constexpr keel::StringRef kThemeStyleChoices[] = {
    "light", "dark"
};

// ── Root (matlab.ui.Root) — all 16 public visible properties ──────────────

inline constexpr PropertySpec kRootProps[] = {
    {"CurrentFigure",       PropKind::Handle,       PropFlag::None,                 nullptr, nullptr, 0, 0},
    {"Units",               PropKind::Enum,         PropFlag::None,                 nullptr, kUnitsChoices, arrayLen(kUnitsChoices), 0},
    {"ScreenDepth",         PropKind::DoubleScalar, PropFlag::None,                 nullptr, nullptr, 0, 0},
    {"PointerLocation",     PropKind::DoubleVec,    PropFlag::None,                 nullptr, nullptr, 0, 2},
    {"CallbackObject",      PropKind::Handle,       PropFlag::ReadOnly,             nullptr, nullptr, 0, 0},
    {"FixedWidthFontName",  PropKind::String,       PropFlag::None,                 nullptr, nullptr, 0, 0},
    {"ShowHiddenHandles",   PropKind::OnOff,        PropFlag::None,                 nullptr, nullptr, 0, 0},
    {"ScreenPixelsPerInch", PropKind::DoubleScalar, PropFlag::None,                 nullptr, nullptr, 0, 0},
    {"MonitorPositions",    PropKind::DoubleMatrix, PropFlag::ReadOnly,             nullptr, nullptr, 0, 4},
    {"ScreenSize",          PropKind::DoubleVec,    PropFlag::None,                 nullptr, nullptr, 0, 4},
    {"Children",            PropKind::HandleArray,  PropFlag::None,                 nullptr, nullptr, 0, 0},
    {"Parent",              PropKind::Handle,       PropFlag::None,                 nullptr, nullptr, 0, 0},
    {"HandleVisibility",    PropKind::Enum,         PropFlag::None,                 nullptr, kHandleVisChoices, arrayLen(kHandleVisChoices), 0},
    {"Type",                PropKind::String,       PropFlag::ReadOnly,             nullptr, nullptr, 0, 0},
    {"Tag",                 PropKind::String,       PropFlag::None,                 nullptr, nullptr, 0, 0},
    {"UserData",            PropKind::Any,          PropFlag::None,                 nullptr, nullptr, 0, 0},
};

// ── Figure (matlab.ui.Figure) — all 68 public visible properties ────────

inline constexpr PropertySpec kFigureProps[] = {
    {"Position",              PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",         PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",         PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",                 PropKind::Enum,         PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, kUnitsChoices, arrayLen(kUnitsChoices), 0},
    {"Renderer",              PropKind::Enum,         PropFlag::AffectsRender,      "RendererMode",      kRendererChoices, arrayLen(kRendererChoices), 0},
    {"RendererMode",          PropKind::Enum,         PropFlag::None,               nullptr,             kAutoManualChoices, arrayLen(kAutoManualChoices), 0},
    {"Visible",               PropKind::OnOff,        PropFlag::AffectsRender,      nullptr, nullptr, 0, 0},
    {"Color",                 PropKind::ColorOrNone,  PropFlag::AffectsRender,      nullptr, nullptr, 0, 0},
    {"CloseRequestFcn",       PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"CurrentAxes",           PropKind::Handle,       PropFlag::None,               nullptr, nullptr, 0, 0},
    {"CurrentCharacter",      PropKind::String,       PropFlag::None,               nullptr, nullptr, 0, 0},
    {"CurrentObject",         PropKind::Handle,       PropFlag::None,               nullptr, nullptr, 0, 0},
    {"CurrentPoint",          PropKind::DoubleVec,    PropFlag::None,               nullptr, nullptr, 0, 2},
    {"SelectionType",         PropKind::Enum,         PropFlag::None,               nullptr, kSelectionTypeChoices, arrayLen(kSelectionTypeChoices), 0},
    {"SizeChangedFcn",        PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"FileName",              PropKind::String,       PropFlag::None,               nullptr, nullptr, 0, 0},
    {"IntegerHandle",         PropKind::OnOff,        PropFlag::None,               nullptr, nullptr, 0, 0},
    {"NextPlot",              PropKind::Enum,         PropFlag::None,               nullptr, kFigNextPlotChoices, arrayLen(kFigNextPlotChoices), 0},
    {"Alphamap",              PropKind::DoubleArray,  PropFlag::AffectsRender,      nullptr, nullptr, 0, 0},
    {"Colormap",              PropKind::DoubleMatrix, PropFlag::AffectsRender,      nullptr, nullptr, 0, 3},
    {"GraphicsSmoothing",     PropKind::OnOff,        PropFlag::AffectsRender,      nullptr, nullptr, 0, 0},
    {"WindowButtonDownFcn",   PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"WindowButtonUpFcn",     PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"WindowButtonMotionFcn", PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"WindowScrollWheelFcn",  PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"WindowKeyPressFcn",     PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"WindowKeyReleaseFcn",   PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"MenuBar",               PropKind::Enum,         PropFlag::AffectsLayout,      nullptr, kMenuBarChoices, arrayLen(kMenuBarChoices), 0},
    {"ToolBar",               PropKind::Enum,         PropFlag::AffectsLayout,      nullptr, kToolBarChoices, arrayLen(kToolBarChoices), 0},
    {"Pointer",               PropKind::Enum,         PropFlag::None,               nullptr, kPointerChoices, arrayLen(kPointerChoices), 0},
    {"PointerShapeCData",     PropKind::DoubleMatrix, PropFlag::None,               nullptr, nullptr, 0, 16},
    {"PointerShapeHotSpot",   PropKind::DoubleVec,    PropFlag::None,               nullptr, nullptr, 0, 2},
    {"Name",                  PropKind::String,       PropFlag::AffectsRender,      nullptr, nullptr, 0, 0},
    {"NumberTitle",           PropKind::OnOff,        PropFlag::AffectsRender,      nullptr, nullptr, 0, 0},
    {"Icon",                  PropKind::String,       PropFlag::AffectsRender,      nullptr, nullptr, 0, 0},
    {"Number",                PropKind::DoubleScalar, PropFlag::ReadOnly | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",              PropKind::HandleArray,  PropFlag::PreserveOnReset,    nullptr, nullptr, 0, 0},
    {"Parent",                PropKind::Handle,       PropFlag::PreserveOnReset,    nullptr, nullptr, 0, 0},
    {"HandleVisibility",      PropKind::Enum,         PropFlag::None,               nullptr, kHandleVisChoices, arrayLen(kHandleVisChoices), 0},
    {"ButtonDownFcn",         PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"ContextMenu",           PropKind::Handle,       PropFlag::None,               nullptr, nullptr, 0, 0},
    {"BusyAction",            PropKind::Enum,         PropFlag::None,               nullptr, kBusyActionChoices, arrayLen(kBusyActionChoices), 0},
    {"BeingDeleted",          PropKind::OnOff,        PropFlag::ReadOnly,           nullptr, nullptr, 0, 0},
    {"Interruptible",         PropKind::OnOff,        PropFlag::None,               nullptr, nullptr, 0, 0},
    {"CreateFcn",             PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"DeleteFcn",             PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"Type",                  PropKind::String,       PropFlag::ReadOnly,           nullptr, nullptr, 0, 0},
    {"Tag",                   PropKind::String,       PropFlag::None,               nullptr, nullptr, 0, 0},
    {"UserData",              PropKind::Any,          PropFlag::None,               nullptr, nullptr, 0, 0},
    {"Clipping",              PropKind::OnOff,        PropFlag::AffectsRender,      nullptr, nullptr, 0, 0},
    {"Scrollable",            PropKind::OnOff,        PropFlag::AffectsLayout,      nullptr, nullptr, 0, 0},
    {"WindowStyle",           PropKind::Enum,         PropFlag::AffectsLayout,      nullptr, kWindowStyleChoices, arrayLen(kWindowStyleChoices), 0},
    {"WindowState",           PropKind::Enum,         PropFlag::AffectsLayout,      nullptr, kWindowStateChoices, arrayLen(kWindowStateChoices), 0},
    {"DockControls",          PropKind::OnOff,        PropFlag::AffectsLayout,      nullptr, nullptr, 0, 0},
    {"Resize",                PropKind::OnOff,        PropFlag::AffectsLayout,      nullptr, nullptr, 0, 0},
    {"PaperPosition",         PropKind::DoubleVec,    PropFlag::None,               "PaperPositionMode", nullptr, 0, 4},
    {"PaperPositionMode",     PropKind::Enum,         PropFlag::None,               nullptr, kAutoManualChoices, arrayLen(kAutoManualChoices), 0},
    {"PaperSize",             PropKind::DoubleVec,    PropFlag::None,               nullptr, nullptr, 0, 2},
    {"PaperType",             PropKind::Enum,         PropFlag::None,               nullptr, kPaperTypeChoices, arrayLen(kPaperTypeChoices), 0},
    {"PaperUnits",            PropKind::Enum,         PropFlag::None,               nullptr, kPaperUnitsChoices, arrayLen(kPaperUnitsChoices), 0},
    {"InvertHardcopy",        PropKind::OnOff,        PropFlag::None,               nullptr, nullptr, 0, 0},
    {"PaperOrientation",      PropKind::Enum,         PropFlag::None,               nullptr, kPaperOrientationChoices, arrayLen(kPaperOrientationChoices), 0},
    {"KeyPressFcn",           PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"KeyReleaseFcn",         PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"Theme",                 PropKind::Theme,        PropFlag::AffectsRender | PropFlag::PreserveOnReset, "ThemeMode", nullptr, 0, 0},
    {"ThemeMode",             PropKind::Enum,         PropFlag::None,               nullptr, kAutoManualChoices, arrayLen(kAutoManualChoices), 0},
    {"ThemeChangedFcn",       PropKind::Callback,     PropFlag::None,               nullptr, nullptr, 0, 0},
    {"AutoResizeChildren",    PropKind::OnOff,        PropFlag::AffectsLayout,      nullptr, nullptr, 0, 0},
};

// ── Theme (matlab.graphics.theme.GraphicsTheme) ─────────────────────────

inline constexpr PropertySpec kThemeProps[] = {
    {"Name",           PropKind::String, PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"BaseColorStyle", PropKind::Enum,   PropFlag::AffectsRender, nullptr, kThemeStyleChoices, arrayLen(kThemeStyleChoices), 0},
};

// ── Schema registry ─────────────────────────────────────────────────────

inline constexpr ClassSchema kPlaceholderSchema{
    ClassId::Placeholder, "matlab.graphics.GraphicsPlaceholder", "placeholder", "", nullptr, 0
};
inline constexpr ClassSchema kRootSchema{
    ClassId::Root, "matlab.ui.Root", "root", "Root", kRootProps, sizeof(kRootProps) / sizeof(kRootProps[0])
};
inline constexpr ClassSchema kFigureSchema{
    ClassId::Figure, "matlab.ui.Figure", "figure", "Figure", kFigureProps, sizeof(kFigureProps) / sizeof(kFigureProps[0])
};
inline constexpr ClassSchema kThemeSchema{
    ClassId::Theme, "matlab.graphics.theme.GraphicsTheme", "theme", "Theme", kThemeProps, sizeof(kThemeProps) / sizeof(kThemeProps[0])
};


Value makeRgb(keel::f64 r, keel::f64 g, keel::f64 b, keel::Allocator *mr)
{
    Value out = Value::matrix(1, 3, ValueType::DOUBLE, mr);
    out.dataMut<keel::f64>()[0] = r;
    out.dataMut<keel::f64>()[1] = g;
    out.dataMut<keel::f64>()[2] = b;
    return out;
}

Value makeVec2(keel::f64 a, keel::f64 b, keel::Allocator *mr)
{
    Value out = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    out.dataMut<keel::f64>()[0] = a;
    out.dataMut<keel::f64>()[1] = b;
    return out;
}

Value makeVec4(keel::f64 a, keel::f64 b, keel::f64 c, keel::f64 d, keel::Allocator *mr)
{
    Value out = Value::matrix(1, 4, ValueType::DOUBLE, mr);
    out.dataMut<keel::f64>()[0] = a;
    out.dataMut<keel::f64>()[1] = b;
    out.dataMut<keel::f64>()[2] = c;
    out.dataMut<keel::f64>()[3] = d;
    return out;
}

} // anonymous namespace

const PropertySpec *ClassSchema::findExact(keel::StringRef canonical) const noexcept
{
    for (keel::usize i = 0; i < propCount; ++i) {
        if (keel::StringRef(props[i].name) == canonical)
            return &props[i];
    }
    return nullptr;
}

const PropertySpec *ClassSchema::findExactNoCase(keel::StringRef raw) const noexcept
{
    for (keel::usize i = 0; i < propCount; ++i) {
        if (asciiEqualNoCase(props[i].name, raw))
            return &props[i];
    }
    return nullptr;
}

const PropertySpec *ClassSchema::findProperty(keel::StringRef raw) const noexcept
{
    if (raw.empty())
        return nullptr;
    // 1. Exact case-insensitive match takes precedence.
    for (keel::usize i = 0; i < propCount; ++i) {
        if (asciiEqualNoCase(props[i].name, raw))
            return &props[i];
    }
    // 2. Unique case-insensitive prefix match (e.g. 'Pos' -> 'Position').
    const PropertySpec *hit = nullptr;
    for (keel::usize i = 0; i < propCount; ++i) {
        if (asciiStartsWithNoCase(props[i].name, raw)) {
            if (hit != nullptr)
                return nullptr; // ambiguous prefix
            hit = &props[i];
        }
    }
    return hit;
}

const ClassSchema &schemaFor(ClassId id) noexcept
{
    switch (id) {
    case ClassId::Placeholder:      return kPlaceholderSchema;
    case ClassId::Root:             return kRootSchema;
    case ClassId::Figure:           return kFigureSchema;
    case ClassId::Theme:            return kThemeSchema;
    case ClassId::Axes:             return axesSchema();
    case ClassId::NumericRuler:     return numericRulerSchema();
    case ClassId::PolarAxes:        return polarAxesSchema();
    case ClassId::TiledChartLayout: return tiledChartLayoutSchema();
    case ClassId::Text:             return textSchema();
    case ClassId::Legend:           return legendSchema();
    case ClassId::ColorBar:         return colorBarSchema();
    case ClassId::ConstantLine:     return constantLineSchema();
    case ClassId::Line:             return lineSchema();
    case ClassId::Scatter:          return scatterSchema();
    case ClassId::Bar:              return barSchema();
    case ClassId::Surface:          return surfaceSchema();
    case ClassId::Patch:            return patchSchema();
    case ClassId::Quiver:           return quiverSchema();
    case ClassId::Contour:          return contourSchema();
    case ClassId::Stem:             return stemSchema();
    case ClassId::ErrorBar:         return errorBarSchema();
    case ClassId::Histogram:        return histogramSchema();
    case ClassId::Area:             return areaSchema();
    case ClassId::Image:            return imageSchema();
    case ClassId::Stair:            return stairSchema();
    case ClassId::AnimatedLine:     return animatedLineSchema();
    case ClassId::TextBox:          return textBoxSchema();
    case ClassId::Light:            return lightSchema();
    case ClassId::BoxChart:         return boxChartSchema();
    case ClassId::Histogram2:       return histogram2Schema();
    case ClassId::HeatmapChart:     return heatmapChartSchema();
    case ClassId::Rectangle:        return rectangleSchema();
    case ClassId::Group:            return groupSchema();
    case ClassId::HgTransform:      return hgTransformSchema();
    case ClassId::FunctionLine:     return functionLineSchema();
    case ClassId::ParameterizedFunctionLine: return parameterizedFunctionLineSchema();
    case ClassId::UiGridLayout:     return uiGridLayoutSchema();
    case ClassId::UiGridLayoutOptions: return uiGridLayoutOptionsSchema();
    case ClassId::UiPanel:          return uiPanelSchema();
    case ClassId::UiTabGroup:       return uiTabGroupSchema();
    case ClassId::UiTab:            return uiTabSchema();
    case ClassId::UiButtonGroup:    return uiButtonGroupSchema();
    case ClassId::UiButton:         return uiButtonSchema();
    case ClassId::UiStateButton:    return uiStateButtonSchema();
    case ClassId::UiLabel:          return uiLabelSchema();
    case ClassId::UiCheckBox:       return uiCheckBoxSchema();
    case ClassId::UiRadioButton:    return uiRadioButtonSchema();
    case ClassId::UiSwitch:         return uiSwitchSchema();
    case ClassId::UiToggleSwitch:   return uiToggleSwitchSchema();
    case ClassId::UiRockerSwitch:   return uiRockerSwitchSchema();
    case ClassId::UiSlider:         return uiSliderSchema();
    case ClassId::UiRangeSlider:    return uiRangeSliderSchema();
    case ClassId::UiSpinner:        return uiSpinnerSchema();
    case ClassId::UiEditField:      return uiEditFieldSchema();
    case ClassId::UiNumericEditField: return uiNumericEditFieldSchema();
    case ClassId::UiTextArea:       return uiTextAreaSchema();
    case ClassId::UiDropDown:       return uiDropDownSchema();
    case ClassId::UiListBox:        return uiListBoxSchema();
    case ClassId::UiLamp:           return uiLampSchema();
    case ClassId::UiToggleButton:   return uiToggleButtonSchema();
    case ClassId::UiHyperlink:      return uiHyperlinkSchema();
    case ClassId::UiHtml:           return uiHtmlSchema();
    case ClassId::UiImage:          return uiImageSchema();
    case ClassId::UiTable:          return uiTableSchema();
    case ClassId::UiTree:           return uiTreeSchema();
    case ClassId::UiCheckBoxTree:   return uiCheckBoxTreeSchema();
    case ClassId::UiTreeNode:       return uiTreeNodeSchema();
    case ClassId::UiMenu:           return uiMenuSchema();
    case ClassId::UiContextMenu:    return uiContextMenuSchema();
    case ClassId::UiToolbar:        return uiToolbarSchema();
    case ClassId::UiPushTool:       return uiPushToolSchema();
    case ClassId::UiToggleTool:     return uiToggleToolSchema();
    case ClassId::UiProgressDialog: return uiProgressDialogSchema();
    default:                        return kPlaceholderSchema;
    }
}

namespace {
inline constexpr ClassId kRegisteredSchemaIds[] = {
    ClassId::Placeholder,
    ClassId::Root,
    ClassId::Figure,
    ClassId::Theme,
    ClassId::Axes,
    ClassId::NumericRuler,
    ClassId::PolarAxes,
    ClassId::TiledChartLayout,
    ClassId::Text,
    ClassId::Legend,
    ClassId::ColorBar,
    ClassId::ConstantLine,
    ClassId::Line,
    ClassId::Scatter,
    ClassId::Bar,
    ClassId::Surface,
    ClassId::Patch,
    ClassId::Quiver,
    ClassId::Contour,
    ClassId::Stem,
    ClassId::ErrorBar,
    ClassId::Histogram,
    ClassId::Area,
    ClassId::Image,
    ClassId::Stair,
    ClassId::AnimatedLine,
    ClassId::TextBox,
    ClassId::Light,
    ClassId::BoxChart,
    ClassId::Histogram2,
    ClassId::HeatmapChart,
    ClassId::Rectangle,
    ClassId::Group,
    ClassId::HgTransform,
    ClassId::FunctionLine,
    ClassId::ParameterizedFunctionLine,
    ClassId::UiGridLayout,
    ClassId::UiGridLayoutOptions,
    ClassId::UiPanel,
    ClassId::UiTabGroup,
    ClassId::UiTab,
    ClassId::UiButtonGroup,
    ClassId::UiButton,
    ClassId::UiStateButton,
    ClassId::UiLabel,
    ClassId::UiCheckBox,
    ClassId::UiRadioButton,
    ClassId::UiSwitch,
    ClassId::UiToggleSwitch,
    ClassId::UiRockerSwitch,
    ClassId::UiSlider,
    ClassId::UiRangeSlider,
    ClassId::UiSpinner,
    ClassId::UiEditField,
    ClassId::UiNumericEditField,
    ClassId::UiTextArea,
    ClassId::UiDropDown,
    ClassId::UiListBox,
    ClassId::UiLamp,
    ClassId::UiToggleButton,
    ClassId::UiHyperlink,
    ClassId::UiHtml,
    ClassId::UiImage,
    ClassId::UiTable,
    ClassId::UiTree,
    ClassId::UiCheckBoxTree,
    ClassId::UiTreeNode,
    ClassId::UiMenu,
    ClassId::UiContextMenu,
    ClassId::UiToolbar,
    ClassId::UiPushTool,
    ClassId::UiToggleTool,
    ClassId::UiProgressDialog,
};
} // anonymous namespace

const ClassSchema *schemaByClassName(keel::StringRef className) noexcept
{
    for (ClassId cid : kRegisteredSchemaIds) {
        const ClassSchema &s = schemaFor(cid);
        if (keel::StringRef(s.className) == className)
            return &s;
    }
    return nullptr;
}

const ClassSchema *schemaByTypeName(keel::StringRef typeName) noexcept
{
    for (ClassId cid : kRegisteredSchemaIds) {
        const ClassSchema &s = schemaFor(cid);
        if (!s.typeName.empty() && asciiEqualNoCase(s.typeName, typeName))
            return &s;
    }
    return nullptr;
}

const ClassSchema *schemaByDefaultPrefix(keel::StringRef prefix) noexcept
{
    for (ClassId cid : kRegisteredSchemaIds) {
        const ClassSchema &s = schemaFor(cid);
        if (!s.defaultPrefix.empty() && asciiEqualNoCase(s.defaultPrefix, prefix))
            return &s;
    }
    return nullptr;
}


Value makeDefaultParulaColormap(keel::Allocator *mr)
{
    keel::i32 nPal = 0;
    const keel::u8 *pal = numkit::figrender::namedPalette("parula", nPal);
    const keel::usize n = (nPal > 0) ? keel::as<keel::usize>(nPal) : 256u;
    Value out = Value::matrix(n, 3, ValueType::DOUBLE, mr);
    keel::f64 *d = out.dataMut<keel::f64>();
    for (keel::usize i = 0; i < n; ++i) {
        d[i + 0 * n] = keel::as<keel::f64>(pal[i * 3 + 0]) / 255.0;
        d[i + 1 * n] = keel::as<keel::f64>(pal[i * 3 + 1]) / 255.0;
        d[i + 2 * n] = keel::as<keel::f64>(pal[i * 3 + 2]) / 255.0;
    }
    return out;
}

Value makeDefaultAlphamap(keel::Allocator *mr)
{
    Value out = Value::matrix(1, 64, ValueType::DOUBLE, mr);
    keel::f64 *d = out.dataMut<keel::f64>();
    for (keel::usize i = 0; i < 64; ++i)
        d[i] = keel::as<keel::f64>(i) / 63.0;
    return out;
}

Value makeDefaultPointerShapeCData(keel::Allocator *mr)
{
    Value out = Value::matrix(16, 16, ValueType::DOUBLE, mr);
    keel::f64 *d = out.dataMut<keel::f64>();
    const keel::f64 qnan = keel::Limits<keel::f64>::quiet_nan();
    for (keel::usize i = 0; i < 256; ++i)
        d[i] = qnan;
    return out;
}

Value factoryDefaultValue(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    auto str = [&](keel::StringRef s) { return Value::fromString(s, mr); };

    if (cls == ClassId::Root) {
        if (prop == "Units")               return str("pixels");
        if (prop == "ScreenDepth")         return Value::scalar(32.0, mr);
        if (prop == "PointerLocation")     return makeVec2(0.0, 0.0, mr);
        if (prop == "FixedWidthFontName")  return str("Courier New");
        if (prop == "ShowHiddenHandles")   return str("off");
        if (prop == "ScreenPixelsPerInch") return Value::scalar(96.0, mr);
        if (prop == "MonitorPositions")    return makeVec4(1.0, 1.0, 1920.0, 1080.0, mr);
        if (prop == "ScreenSize")          return makeVec4(1.0, 1.0, 1920.0, 1080.0, mr);
        if (prop == "HandleVisibility")    return str("on");
        if (prop == "Type")                return str("root");
        if (prop == "Tag")                 return str("");
        if (prop == "UserData")            return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    }

    if (cls == ClassId::Theme) {
        if (prop == "Name")           return str("Light Theme");
        if (prop == "BaseColorStyle") return str("light");
        return str("");
    }

    if (cls == ClassId::Figure) {
        if (prop == "Position")              return makeVec4(360.0, 200.0, 560.0, 420.0, mr);
        if (prop == "OuterPosition")         return makeVec4(360.0, 200.0, 560.0, 420.0, mr);
        if (prop == "InnerPosition")         return makeVec4(360.0, 200.0, 560.0, 420.0, mr);
        if (prop == "Units")                 return str("pixels");
        if (prop == "Renderer")              return str("opengl");
        if (prop == "RendererMode")          return str("auto");
        if (prop == "Visible")               return str("on");
        if (prop == "Color")                 return makeRgb(0.94, 0.94, 0.94, mr);
        if (prop == "CloseRequestFcn")       return str("closereq");
        if (prop == "CurrentCharacter")      return str("");
        if (prop == "CurrentPoint")          return makeVec2(0.0, 0.0, mr);
        if (prop == "SelectionType")         return str("normal");
        if (prop == "SizeChangedFcn")        return str("");
        if (prop == "FileName")              return str("");
        if (prop == "IntegerHandle")         return str("on");
        if (prop == "NextPlot")              return str("add");
        if (prop == "Alphamap")              return makeDefaultAlphamap(mr);
        if (prop == "Colormap")              return makeDefaultParulaColormap(mr);
        if (prop == "GraphicsSmoothing")     return str("on");
        if (prop == "WindowButtonDownFcn")   return str("");
        if (prop == "WindowButtonUpFcn")     return str("");
        if (prop == "WindowButtonMotionFcn") return str("");
        if (prop == "WindowScrollWheelFcn")  return str("");
        if (prop == "WindowKeyPressFcn")     return str("");
        if (prop == "WindowKeyReleaseFcn")   return str("");
        if (prop == "MenuBar")               return str("figure");
        if (prop == "ToolBar")               return str("auto");
        if (prop == "Pointer")               return str("arrow");
        if (prop == "PointerShapeCData")     return makeDefaultPointerShapeCData(mr);
        if (prop == "PointerShapeHotSpot")   return makeVec2(1.0, 1.0, mr);
        if (prop == "Name")                  return str("");
        if (prop == "NumberTitle")           return str("on");
        if (prop == "Icon")                  return str("");
        if (prop == "HandleVisibility")      return str("on");
        if (prop == "ButtonDownFcn")         return str("");
        if (prop == "BusyAction")            return str("queue");
        if (prop == "BeingDeleted")          return str("off");
        if (prop == "Interruptible")         return str("on");
        if (prop == "CreateFcn")             return str("");
        if (prop == "DeleteFcn")             return str("");
        if (prop == "Type")                  return str("figure");
        if (prop == "Tag")                   return str("");
        if (prop == "UserData")              return Value::matrix(0, 0, ValueType::DOUBLE, mr);
        if (prop == "Clipping")              return str("on");
        if (prop == "Scrollable")            return str("off");
        if (prop == "WindowStyle")           return str("normal");
        if (prop == "WindowState")           return str("normal");
        if (prop == "DockControls")          return str("on");
        if (prop == "Resize")                return str("on");
        if (prop == "PaperPosition")         return makeVec4(0.25, 2.5, 8.0, 6.0, mr);
        if (prop == "PaperPositionMode")     return str("auto");
        if (prop == "PaperSize")             return makeVec2(8.5, 11.0, mr);
        if (prop == "PaperType")             return str("usletter");
        if (prop == "PaperUnits")            return str("inches");
        if (prop == "InvertHardcopy")        return str("on");
        if (prop == "PaperOrientation")      return str("portrait");
        if (prop == "KeyPressFcn")           return str("");
        if (prop == "KeyReleaseFcn")         return str("");
        if (prop == "ThemeMode")             return str("auto");
        if (prop == "ThemeChangedFcn")       return str("");
        if (prop == "AutoResizeChildren")    return str("off");
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    }

    if (cls == ClassId::Axes || cls == ClassId::NumericRuler || cls == ClassId::PolarAxes
        || cls == ClassId::TiledChartLayout || cls == ClassId::Text || cls == ClassId::Legend
        || cls == ClassId::ColorBar || cls == ClassId::ConstantLine) {
        return factoryDefaultPhase2(cls, prop, mr);
    }
    if (isUiContainerClass(cls) || cls == ClassId::UiGridLayoutOptions)
        return factoryDefaultUiContainers(cls, prop, mr);
    if (cls >= ClassId::UiButton && cls <= ClassId::UiHtml)
        return factoryDefaultUiControls(cls, prop, mr);
    if (cls >= ClassId::UiImage && cls <= ClassId::UiProgressDialog)
        return factoryDefaultUiDataMenus(cls, prop, mr);
    return factoryDefaultPhase3(cls, prop, mr);
}

} // namespace numkit::gfx
