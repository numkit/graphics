// src/schema/ui_containers.cpp
//
// Phase 4 Handle Graphics schemas and factory defaults for Modern UI containers:
// GridLayout, GridLayoutOptions, Panel, TabGroup, Tab, ButtonGroup.

#include "schema/schema_internal.hpp"
#include <numkit/value/cell_ops.hpp>

namespace numkit::gfx {

bool isUiContainerClass(ClassId cls) noexcept
{
    return cls == ClassId::UiGridLayout
        || cls == ClassId::UiPanel
        || cls == ClassId::UiTabGroup
        || cls == ClassId::UiTab
        || cls == ClassId::UiButtonGroup;
}

bool isUiComponentClass(ClassId cls) noexcept
{
    switch (cls) {
    case ClassId::UiGridLayout:
    case ClassId::UiGridLayoutOptions:
    case ClassId::UiPanel:
    case ClassId::UiTabGroup:
    case ClassId::UiTab:
    case ClassId::UiButtonGroup:
    case ClassId::UiButton:
    case ClassId::UiStateButton:
    case ClassId::UiLabel:
    case ClassId::UiCheckBox:
    case ClassId::UiRadioButton:
    case ClassId::UiSwitch:
    case ClassId::UiToggleSwitch:
    case ClassId::UiRockerSwitch:
    case ClassId::UiSlider:
    case ClassId::UiRangeSlider:
    case ClassId::UiSpinner:
    case ClassId::UiEditField:
    case ClassId::UiNumericEditField:
    case ClassId::UiTextArea:
    case ClassId::UiDropDown:
    case ClassId::UiListBox:
    case ClassId::UiLamp:
    case ClassId::UiToggleButton:
    case ClassId::UiHyperlink:
    case ClassId::UiHtml:
    case ClassId::UiImage:
    case ClassId::UiTable:
    case ClassId::UiTree:
    case ClassId::UiCheckBoxTree:
    case ClassId::UiTreeNode:
    case ClassId::UiMenu:
    case ClassId::UiContextMenu:
    case ClassId::UiToolbar:
    case ClassId::UiPushTool:
    case ClassId::UiToggleTool:
    case ClassId::UiProgressDialog:
        return true;
    default:
        return false;
    }
}

namespace {

inline constexpr keel::StringRef kTitlePosChoices[] = {
    "lefttop", "centertop", "righttop", "leftbottom", "centerbottom", "rightbottom"
};
inline constexpr keel::StringRef kBorderTypeChoices[] = {
    "line", "none", "etchedin", "etchedout", "beveledin", "beveledout"
};
inline constexpr keel::StringRef kTabLocChoices[] = {
    "top", "bottom", "left", "right"
};

Value make2x1xCell(keel::Allocator *mr)
{
    Value c = cells::create(1, 2, mr);
    cells::atMut(c, 0) = Value::fromString("1x", mr);
    cells::atMut(c, 1) = Value::fromString("1x", mr);
    return c;
}

Value makeVec4Ui(keel::f64 a, keel::f64 b, keel::f64 c, keel::f64 d, keel::Allocator *mr)
{
    const keel::f64 v[4] = {a, b, c, d};
    return detail::makeSchemaVec(v, 4, mr);
}

Value makeRgbUi(keel::f64 r, keel::f64 g, keel::f64 b, keel::Allocator *mr)
{
    const keel::f64 v[3] = {r, g, b};
    return detail::makeSchemaVec(v, 3, mr);
}

inline constexpr PropertySpec kUiGridLayoutProps[] = {
    {"ColumnWidth",      PropKind::Any,          PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"RowHeight",        PropKind::Any,          PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"ColumnSpacing",    PropKind::DoubleScalar, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"RowSpacing",       PropKind::DoubleScalar, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Padding",          PropKind::DoubleVec,    PropFlag::AffectsLayout, nullptr, nullptr, 0, 4},
    {"Scrollable",       PropKind::OnOff,        PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"BackgroundColor",  PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Visible",          PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Tooltip",          PropKind::StringOrCellStr, PropFlag::None,       nullptr, nullptr, 0, 0},
    {"ContextMenu",      PropKind::Handle,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Layout",           PropKind::Any,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Parent",           PropKind::Handle,       PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",         PropKind::HandleArray,  PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",       PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",    PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CreateFcn",        PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DeleteFcn",        PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"BeingDeleted",     PropKind::OnOff,        PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Type",             PropKind::String,       PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Tag",              PropKind::String,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UserData",         PropKind::Any,          PropFlag::None,          nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiGridLayoutOptionsProps[] = {
    {"Row",    PropKind::Any, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Column", PropKind::Any, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiPanelProps[] = {
    {"Title",              PropKind::String,       PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"TitlePosition",      PropKind::Enum,         PropFlag::AffectsLayout, nullptr, kTitlePosChoices, detail::schemaArrayLen(kTitlePosChoices), 0},
    {"BorderType",         PropKind::Enum,         PropFlag::AffectsRender, nullptr, kBorderTypeChoices, detail::schemaArrayLen(kBorderTypeChoices), 0},
    {"BorderWidth",        PropKind::DoubleScalar, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BorderColor",        PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BackgroundColor",    PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ForegroundColor",    PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"HighlightColor",     PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ShadowColor",        PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontName",           PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontSize",           PropKind::DoubleScalar, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontWeight",         PropKind::Enum,         PropFlag::AffectsRender, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0},
    {"FontAngle",          PropKind::Enum,         PropFlag::AffectsRender, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0},
    {"FontUnits",          PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_19, detail::schemaArrayLen(detail::kP2Enum_19), 0},
    {"Enable",             PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Visible",            PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Scrollable",         PropKind::OnOff,        PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"AutoResizeChildren", PropKind::OnOff,        PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Position",           PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",      PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",      PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",              PropKind::Enum,         PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Layout",             PropKind::Any,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"SizeChangedFcn",     PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ButtonDownFcn",      PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Tooltip",            PropKind::StringOrCellStr, PropFlag::None,       nullptr, nullptr, 0, 0},
    {"ContextMenu",        PropKind::Handle,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Parent",             PropKind::Handle,       PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",           PropKind::HandleArray,  PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility",   PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",         PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",      PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CreateFcn",          PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DeleteFcn",          PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"BeingDeleted",       PropKind::OnOff,        PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Type",               PropKind::String,       PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Tag",                PropKind::String,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UserData",           PropKind::Any,          PropFlag::None,          nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiTabGroupProps[] = {
    {"SelectedTab",         PropKind::Handle,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"TabLocation",         PropKind::Enum,         PropFlag::AffectsLayout, nullptr, kTabLocChoices, detail::schemaArrayLen(kTabLocChoices), 0},
    {"SelectionChangedFcn", PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"AutoResizeChildren",  PropKind::OnOff,        PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Position",            PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",       PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",       PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",               PropKind::Enum,         PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Visible",             PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Tooltip",             PropKind::StringOrCellStr, PropFlag::None,       nullptr, nullptr, 0, 0},
    {"ContextMenu",         PropKind::Handle,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Layout",              PropKind::Any,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"SizeChangedFcn",      PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ButtonDownFcn",       PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Parent",              PropKind::Handle,       PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",            PropKind::HandleArray,  PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility",    PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",          PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",       PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CreateFcn",           PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DeleteFcn",           PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"BeingDeleted",        PropKind::OnOff,        PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Type",                PropKind::String,       PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Tag",                 PropKind::String,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UserData",            PropKind::Any,          PropFlag::None,          nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiTabProps[] = {
    {"Title",              PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BackgroundColor",    PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ForegroundColor",    PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Scrollable",         PropKind::OnOff,        PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"AutoResizeChildren", PropKind::OnOff,        PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Position",           PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",      PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",      PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",              PropKind::Enum,         PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Tooltip",            PropKind::StringOrCellStr, PropFlag::None,       nullptr, nullptr, 0, 0},
    {"ContextMenu",        PropKind::Handle,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"SizeChangedFcn",     PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ButtonDownFcn",      PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Parent",             PropKind::Handle,       PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",           PropKind::HandleArray,  PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility",   PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",         PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",      PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CreateFcn",          PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DeleteFcn",          PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"BeingDeleted",       PropKind::OnOff,        PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Type",               PropKind::String,       PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Tag",                PropKind::String,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UserData",           PropKind::Any,          PropFlag::None,          nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiButtonGroupProps[] = {
    {"SelectedObject",      PropKind::Handle,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Buttons",             PropKind::HandleArray,  PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"SelectionChangedFcn", PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Title",               PropKind::String,       PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"TitlePosition",       PropKind::Enum,         PropFlag::AffectsLayout, nullptr, kTitlePosChoices, detail::schemaArrayLen(kTitlePosChoices), 0},
    {"BorderType",          PropKind::Enum,         PropFlag::AffectsRender, nullptr, kBorderTypeChoices, detail::schemaArrayLen(kBorderTypeChoices), 0},
    {"BorderWidth",         PropKind::DoubleScalar, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BorderColor",         PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BackgroundColor",     PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ForegroundColor",     PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontName",            PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontSize",            PropKind::DoubleScalar, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontWeight",          PropKind::Enum,         PropFlag::AffectsRender, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0},
    {"FontAngle",           PropKind::Enum,         PropFlag::AffectsRender, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0},
    {"FontUnits",           PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_19, detail::schemaArrayLen(detail::kP2Enum_19), 0},
    {"Enable",              PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Visible",             PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Scrollable",          PropKind::OnOff,        PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"AutoResizeChildren",  PropKind::OnOff,        PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Position",            PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",       PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",       PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",               PropKind::Enum,         PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Layout",              PropKind::Any,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"SizeChangedFcn",      PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ButtonDownFcn",       PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Tooltip",             PropKind::StringOrCellStr, PropFlag::None,       nullptr, nullptr, 0, 0},
    {"ContextMenu",         PropKind::Handle,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Parent",              PropKind::Handle,       PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",            PropKind::HandleArray,  PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility",    PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",          PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",       PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CreateFcn",           PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DeleteFcn",           PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"BeingDeleted",        PropKind::OnOff,        PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Type",                PropKind::String,       PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Tag",                 PropKind::String,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UserData",            PropKind::Any,          PropFlag::None,          nullptr, nullptr, 0, 0},
};

inline constexpr ClassSchema kUiGridLayoutSchema{
    ClassId::UiGridLayout, "matlab.ui.container.GridLayout", "uigridlayout", "UiGridLayout",
    kUiGridLayoutProps, detail::schemaArrayLen(kUiGridLayoutProps)
};
inline constexpr ClassSchema kUiGridLayoutOptionsSchema{
    ClassId::UiGridLayoutOptions, "matlab.ui.layout.GridLayoutOptions", "gridlayoutoptions", "",
    kUiGridLayoutOptionsProps, detail::schemaArrayLen(kUiGridLayoutOptionsProps)
};
inline constexpr ClassSchema kUiPanelSchema{
    ClassId::UiPanel, "matlab.ui.container.Panel", "uipanel", "UiPanel",
    kUiPanelProps, detail::schemaArrayLen(kUiPanelProps)
};
inline constexpr ClassSchema kUiTabGroupSchema{
    ClassId::UiTabGroup, "matlab.ui.container.TabGroup", "uitabgroup", "UiTabGroup",
    kUiTabGroupProps, detail::schemaArrayLen(kUiTabGroupProps)
};
inline constexpr ClassSchema kUiTabSchema{
    ClassId::UiTab, "matlab.ui.container.Tab", "uitab", "UiTab",
    kUiTabProps, detail::schemaArrayLen(kUiTabProps)
};
inline constexpr ClassSchema kUiButtonGroupSchema{
    ClassId::UiButtonGroup, "matlab.ui.container.ButtonGroup", "uibuttongroup", "UiButtonGroup",
    kUiButtonGroupProps, detail::schemaArrayLen(kUiButtonGroupProps)
};

} // namespace

const ClassSchema &uiGridLayoutSchema() noexcept { return kUiGridLayoutSchema; }
const ClassSchema &uiGridLayoutOptionsSchema() noexcept { return kUiGridLayoutOptionsSchema; }
const ClassSchema &uiPanelSchema() noexcept { return kUiPanelSchema; }
const ClassSchema &uiTabGroupSchema() noexcept { return kUiTabGroupSchema; }
const ClassSchema &uiTabSchema() noexcept { return kUiTabSchema; }
const ClassSchema &uiButtonGroupSchema() noexcept { return kUiButtonGroupSchema; }

Value factoryDefaultUiContainers(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    auto str = [&](keel::StringRef s) { return Value::fromString(s, mr); };

    // Common defaults across containers
    if (prop == "Visible" || prop == "Enable" || prop == "AutoResizeChildren" || prop == "Interruptible")
        return str("on");
    if (prop == "Scrollable" || prop == "BeingDeleted")
        return str("off");
    if (prop == "HandleVisibility")
        return str("on");
    if (prop == "BusyAction")
        return str("queue");
    if (prop == "Units")
        return str("pixels");
    if (prop == "FontName")
        return str("Helvetica");
    if (prop == "FontSize")
        return Value::scalar(12.0, mr);
    if (prop == "FontWeight" || prop == "FontAngle")
        return str("normal");
    if (prop == "FontUnits")
        return str("pixels");
    if (prop == "BackgroundColor")
        return makeRgbUi(0.94, 0.94, 0.94, mr);
    if (prop == "ForegroundColor")
        return makeRgbUi(0.0, 0.0, 0.0, mr);
    if (prop == "BorderColor")
        return makeRgbUi(0.49, 0.49, 0.49, mr);
    if (prop == "HighlightColor")
        return makeRgbUi(1.0, 1.0, 1.0, mr);
    if (prop == "ShadowColor")
        return makeRgbUi(0.7, 0.7, 0.7, mr);
    if (prop == "BorderType")
        return str("line");
    if (prop == "BorderWidth")
        return Value::scalar(1.0, mr);
    if (prop == "TitlePosition")
        return str("lefttop");
    if (prop == "TabLocation")
        return str("top");
    if (prop == "Tooltip" || prop == "Tag" || prop == "CreateFcn" || prop == "DeleteFcn"
        || prop == "SizeChangedFcn" || prop == "ButtonDownFcn" || prop == "SelectionChangedFcn")
        return str("");
    if (prop == "UserData")
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);

    if (cls == ClassId::UiGridLayoutOptions) {
        if (prop == "Row" || prop == "Column")
            return Value::scalar(1.0, mr);
    }
    if (cls == ClassId::UiGridLayout) {
        if (prop == "ColumnWidth" || prop == "RowHeight")
            return make2x1xCell(mr);
        if (prop == "ColumnSpacing" || prop == "RowSpacing")
            return Value::scalar(10.0, mr);
        if (prop == "Padding")
            return makeVec4Ui(10.0, 10.0, 10.0, 10.0, mr);
        if (prop == "Type")
            return str("uigridlayout");
    }
    if (cls == ClassId::UiPanel) {
        if (prop == "Title")
            return str("");
        if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition")
            return makeVec4Ui(20.0, 20.0, 260.0, 221.0, mr);
        if (prop == "Type")
            return str("uipanel");
    }
    if (cls == ClassId::UiTabGroup) {
        if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition")
            return makeVec4Ui(20.0, 20.0, 250.0, 210.0, mr);
        if (prop == "Type")
            return str("uitabgroup");
    }
    if (cls == ClassId::UiTab) {
        if (prop == "Title")
            return str("Tab");
        if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition")
            return makeVec4Ui(1.0, 1.0, 248.0, 180.0, mr);
        if (prop == "Type")
            return str("uitab");
    }
    if (cls == ClassId::UiButtonGroup) {
        if (prop == "Title")
            return str("Button Group");
        if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition")
            return makeVec4Ui(20.0, 20.0, 123.0, 106.0, mr);
        if (prop == "Type")
            return str("uibuttongroup");
    }
    return Value::matrix(0, 0, ValueType::DOUBLE, mr);
}

} // namespace numkit::gfx
