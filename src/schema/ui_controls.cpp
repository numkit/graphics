// src/schema/ui_controls.cpp
//
// Phase 4 Handle Graphics schemas and factory defaults for Modern UI controls:
// Button, StateButton, Label, CheckBox, RadioButton, Switch/ToggleSwitch/RockerSwitch,
// Slider/RangeSlider, Spinner, EditField/NumericEditField, TextArea, DropDown, ListBox, Lamp.

#include "schema/schema_internal.hpp"
#include <numkit/value/cell_ops.hpp>

namespace numkit::gfx {

namespace {

inline constexpr keel::StringRef kIconAlignChoices[] = {
    "left", "right", "top", "bottom", "center"
};
inline constexpr keel::StringRef kHAlignChoices[] = {
    "left", "center", "right"
};
inline constexpr keel::StringRef kVAlignChoices[] = {
    "top", "center", "bottom"
};
inline constexpr keel::StringRef kUiInterpChoices[] = {
    "none", "html", "tex", "latex"
};

#define NK_UI_COMMON_TAIL_PROPS \
    {"FontName",         PropKind::String,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0}, \
    {"FontSize",         PropKind::DoubleScalar,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0}, \
    {"FontWeight",       PropKind::Enum,            PropFlag::AffectsRender, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0}, \
    {"FontAngle",        PropKind::Enum,            PropFlag::AffectsRender, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0}, \
    {"FontColor",        PropKind::ColorSpec,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0}, \
    {"Enable",           PropKind::OnOff,           PropFlag::AffectsRender, nullptr, nullptr, 0, 0}, \
    {"Visible",          PropKind::OnOff,           PropFlag::AffectsRender, nullptr, nullptr, 0, 0}, \
    {"Tooltip",          PropKind::StringOrCellStr, PropFlag::None,          nullptr, nullptr, 0, 0}, \
    {"Position",         PropKind::DoubleVec,       PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4}, \
    {"InnerPosition",    PropKind::DoubleVec,       PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4}, \
    {"OuterPosition",    PropKind::DoubleVec,       PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4}, \
    {"Units",            PropKind::Enum,            PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0}, \
    {"Layout",           PropKind::Any,             PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0}, \
    {"ContextMenu",      PropKind::Handle,          PropFlag::None,          nullptr, nullptr, 0, 0}, \
    {"Parent",           PropKind::Handle,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0}, \
    {"Children",         PropKind::HandleArray,     PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0}, \
    {"HandleVisibility", PropKind::Enum,            PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0}, \
    {"BusyAction",       PropKind::Enum,            PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0}, \
    {"Interruptible",    PropKind::OnOff,           PropFlag::None,          nullptr, nullptr, 0, 0}, \
    {"CreateFcn",        PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0}, \
    {"DeleteFcn",        PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0}, \
    {"BeingDeleted",     PropKind::OnOff,           PropFlag::ReadOnly,      nullptr, nullptr, 0, 0}, \
    {"Type",             PropKind::String,          PropFlag::ReadOnly,      nullptr, nullptr, 0, 0}, \
    {"Tag",              PropKind::String,          PropFlag::None,          nullptr, nullptr, 0, 0}, \
    {"UserData",         PropKind::Any,             PropFlag::None,          nullptr, nullptr, 0, 0}

inline constexpr PropertySpec kUiButtonProps[] = {
    {"Text",                PropKind::StringOrCellStr, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Icon",                PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"IconAlignment",       PropKind::Enum,            PropFlag::AffectsRender, nullptr, kIconAlignChoices, detail::schemaArrayLen(kIconAlignChoices), 0},
    {"HorizontalAlignment", PropKind::Enum,            PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"VerticalAlignment",   PropKind::Enum,            PropFlag::AffectsRender, nullptr, kVAlignChoices, detail::schemaArrayLen(kVAlignChoices), 0},
    {"WordWrap",            PropKind::OnOff,           PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Interpreter",         PropKind::Enum,            PropFlag::AffectsRender, nullptr, kUiInterpChoices, detail::schemaArrayLen(kUiInterpChoices), 0},
    {"BackgroundColor",     PropKind::ColorOrNone,     PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ButtonPushedFcn",     PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiStateButtonProps[] = {
    {"Value",               PropKind::LogicalScalar,   PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Text",                PropKind::StringOrCellStr, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Icon",                PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"IconAlignment",       PropKind::Enum,            PropFlag::AffectsRender, nullptr, kIconAlignChoices, detail::schemaArrayLen(kIconAlignChoices), 0},
    {"HorizontalAlignment", PropKind::Enum,            PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"VerticalAlignment",   PropKind::Enum,            PropFlag::AffectsRender, nullptr, kVAlignChoices, detail::schemaArrayLen(kVAlignChoices), 0},
    {"WordWrap",            PropKind::OnOff,           PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Interpreter",         PropKind::Enum,            PropFlag::AffectsRender, nullptr, kUiInterpChoices, detail::schemaArrayLen(kUiInterpChoices), 0},
    {"BackgroundColor",     PropKind::ColorOrNone,     PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueChangedFcn",     PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiLabelProps[] = {
    {"Text",                PropKind::StringOrCellStr, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"HorizontalAlignment", PropKind::Enum,            PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"VerticalAlignment",   PropKind::Enum,            PropFlag::AffectsRender, nullptr, kVAlignChoices, detail::schemaArrayLen(kVAlignChoices), 0},
    {"WordWrap",            PropKind::OnOff,           PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Interpreter",         PropKind::Enum,            PropFlag::AffectsRender, nullptr, kUiInterpChoices, detail::schemaArrayLen(kUiInterpChoices), 0},
    {"BackgroundColor",     PropKind::ColorOrNone,     PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiCheckBoxProps[] = {
    {"Text",            PropKind::StringOrCellStr, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Value",           PropKind::LogicalScalar,   PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"WordWrap",        PropKind::OnOff,           PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"ValueChangedFcn", PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiRadioButtonProps[] = {
    {"Text",     PropKind::StringOrCellStr, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Value",    PropKind::LogicalScalar,   PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"WordWrap", PropKind::OnOff,           PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiSwitchProps[] = {
    {"Items",           PropKind::StringOrCellStr, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"ItemsData",       PropKind::Any,             PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Value",           PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Orientation",     PropKind::Enum,            PropFlag::AffectsLayout, nullptr, detail::kP2Enum_35, detail::schemaArrayLen(detail::kP2Enum_35), 0},
    {"ValueChangedFcn", PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiSliderProps[] = {
    {"Value",               PropKind::DoubleScalar, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Limits",              PropKind::DoubleVec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 2},
    {"Step",                PropKind::DoubleScalar, PropFlag::None,          nullptr, nullptr, 0, 0},
    {"MajorTicks",          PropKind::Any,          PropFlag::AffectsRender, "MajorTicksMode", nullptr, 0, 0},
    {"MajorTicksMode",      PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"MajorTickLabels",     PropKind::Any,          PropFlag::AffectsRender, "MajorTickLabelsMode", nullptr, 0, 0},
    {"MajorTickLabelsMode", PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"MinorTicks",          PropKind::Any,          PropFlag::AffectsRender, "MinorTicksMode", nullptr, 0, 0},
    {"MinorTicksMode",      PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"Orientation",         PropKind::Enum,         PropFlag::AffectsLayout, nullptr, detail::kP2Enum_35, detail::schemaArrayLen(detail::kP2Enum_35), 0},
    {"ValueChangedFcn",     PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ValueChangingFcn",    PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiRangeSliderProps[] = {
    {"Value",               PropKind::DoubleVec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 2},
    {"Limits",              PropKind::DoubleVec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 2},
    {"Step",                PropKind::DoubleScalar, PropFlag::None,          nullptr, nullptr, 0, 0},
    {"MajorTicks",          PropKind::Any,          PropFlag::AffectsRender, "MajorTicksMode", nullptr, 0, 0},
    {"MajorTicksMode",      PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"MajorTickLabels",     PropKind::Any,          PropFlag::AffectsRender, "MajorTickLabelsMode", nullptr, 0, 0},
    {"MajorTickLabelsMode", PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"MinorTicks",          PropKind::Any,          PropFlag::AffectsRender, "MinorTicksMode", nullptr, 0, 0},
    {"MinorTicksMode",      PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_0, detail::schemaArrayLen(detail::kP2Enum_0), 0},
    {"Orientation",         PropKind::Enum,         PropFlag::AffectsLayout, nullptr, detail::kP2Enum_35, detail::schemaArrayLen(detail::kP2Enum_35), 0},
    {"ValueChangedFcn",     PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ValueChangingFcn",    PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiSpinnerProps[] = {
    {"Value",                 PropKind::DoubleScalar, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Limits",                PropKind::DoubleVec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 2},
    {"LowerLimitInclusive",   PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UpperLimitInclusive",   PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Step",                  PropKind::DoubleScalar, PropFlag::None,          nullptr, nullptr, 0, 0},
    {"RoundFractionalValues", PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ValueDisplayFormat",    PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Editable",              PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"HorizontalAlignment",   PropKind::Enum,         PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"BackgroundColor",       PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueChangedFcn",       PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ValueChangingFcn",      PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiEditFieldProps[] = {
    {"Value",               PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Placeholder",         PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"CharacterLimits",     PropKind::DoubleVec,    PropFlag::None,          nullptr, nullptr, 0, 2},
    {"Editable",            PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"HorizontalAlignment", PropKind::Enum,         PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"BackgroundColor",     PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueChangedFcn",     PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ValueChangingFcn",    PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiNumericEditFieldProps[] = {
    {"Value",                 PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Limits",                PropKind::DoubleVec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 2},
    {"LowerLimitInclusive",   PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UpperLimitInclusive",   PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"RoundFractionalValues", PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ValueDisplayFormat",    PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"AllowEmpty",            PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Editable",              PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"HorizontalAlignment",   PropKind::Enum,         PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"BackgroundColor",       PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueChangedFcn",       PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiTextAreaProps[] = {
    {"Value",               PropKind::StringOrCellStr, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Placeholder",         PropKind::String,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Editable",            PropKind::OnOff,           PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"WordWrap",            PropKind::OnOff,           PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"HorizontalAlignment", PropKind::Enum,            PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"BackgroundColor",     PropKind::ColorOrNone,     PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueChangedFcn",     PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ValueChangingFcn",    PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiDropDownProps[] = {
    {"Items",              PropKind::StringOrCellStr, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ItemsData",          PropKind::Any,             PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Value",              PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueIndex",         PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Editable",           PropKind::OnOff,           PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Placeholder",        PropKind::String,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BackgroundColor",    PropKind::ColorOrNone,     PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueChangedFcn",    PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DropDownOpeningFcn", PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ClickedFcn",         PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiListBoxProps[] = {
    {"Items",            PropKind::StringOrCellStr, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ItemsData",        PropKind::Any,             PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Value",            PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueIndex",       PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Multiselect",      PropKind::OnOff,           PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BackgroundColor",  PropKind::ColorOrNone,     PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ValueChangedFcn",  PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ClickedFcn",       PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DoubleClickedFcn", PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiLampProps[] = {
    {"Color",           PropKind::ColorSpec,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Enable",          PropKind::OnOff,           PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Visible",         PropKind::OnOff,           PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Tooltip",         PropKind::StringOrCellStr, PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Position",        PropKind::DoubleVec,       PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",   PropKind::DoubleVec,       PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",   PropKind::DoubleVec,       PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",           PropKind::Enum,            PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Layout",          PropKind::Any,             PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"ContextMenu",     PropKind::Handle,          PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Parent",          PropKind::Handle,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",        PropKind::HandleArray,     PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility",PropKind::Enum,            PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",      PropKind::Enum,            PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",   PropKind::OnOff,           PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CreateFcn",       PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DeleteFcn",       PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"BeingDeleted",    PropKind::OnOff,           PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Type",            PropKind::String,          PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Tag",             PropKind::String,          PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UserData",        PropKind::Any,             PropFlag::None,          nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiToggleButtonProps[] = {
    {"Value",               PropKind::LogicalScalar,   PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Text",                PropKind::StringOrCellStr, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Icon",                PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"IconAlignment",       PropKind::Enum,            PropFlag::AffectsRender, nullptr, kIconAlignChoices, detail::schemaArrayLen(kIconAlignChoices), 0},
    {"HorizontalAlignment", PropKind::Enum,            PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"VerticalAlignment",   PropKind::Enum,            PropFlag::AffectsRender, nullptr, kVAlignChoices, detail::schemaArrayLen(kVAlignChoices), 0},
    {"WordWrap",            PropKind::OnOff,           PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Interpreter",         PropKind::Enum,            PropFlag::AffectsRender, nullptr, kUiInterpChoices, detail::schemaArrayLen(kUiInterpChoices), 0},
    {"BackgroundColor",     PropKind::ColorOrNone,     PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiHyperlinkProps[] = {
    {"Text",                PropKind::StringOrCellStr, PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"URL",                 PropKind::String,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"VisitedColor",        PropKind::ColorSpec,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"HorizontalAlignment", PropKind::Enum,            PropFlag::AffectsRender, nullptr, kHAlignChoices, detail::schemaArrayLen(kHAlignChoices), 0},
    {"VerticalAlignment",   PropKind::Enum,            PropFlag::AffectsRender, nullptr, kVAlignChoices, detail::schemaArrayLen(kVAlignChoices), 0},
    {"WordWrap",            PropKind::OnOff,           PropFlag::AffectsLayout, nullptr, nullptr, 0, 0},
    {"Interpreter",         PropKind::Enum,            PropFlag::AffectsRender, nullptr, kUiInterpChoices, detail::schemaArrayLen(kUiInterpChoices), 0},
    {"BackgroundColor",     PropKind::ColorOrNone,     PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"HyperlinkClickedFcn", PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ClickedFcn",          PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

inline constexpr PropertySpec kUiHtmlProps[] = {
    {"HTMLSource",           PropKind::String,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Data",                 PropKind::Any,             PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"DataChangedFcn",       PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"HTMLEventReceivedFcn", PropKind::Callback,        PropFlag::None,          nullptr, nullptr, 0, 0},
    NK_UI_COMMON_TAIL_PROPS
};

#undef NK_UI_COMMON_TAIL_PROPS

inline constexpr ClassSchema kUiButtonSchema{
    ClassId::UiButton, "matlab.ui.control.Button", "uibutton", "UiButton",
    kUiButtonProps, detail::schemaArrayLen(kUiButtonProps)
};
inline constexpr ClassSchema kUiStateButtonSchema{
    ClassId::UiStateButton, "matlab.ui.control.StateButton", "uistatebutton", "UiStateButton",
    kUiStateButtonProps, detail::schemaArrayLen(kUiStateButtonProps)
};
inline constexpr ClassSchema kUiLabelSchema{
    ClassId::UiLabel, "matlab.ui.control.Label", "uilabel", "UiLabel",
    kUiLabelProps, detail::schemaArrayLen(kUiLabelProps)
};
inline constexpr ClassSchema kUiCheckBoxSchema{
    ClassId::UiCheckBox, "matlab.ui.control.CheckBox", "uicheckbox", "UiCheckBox",
    kUiCheckBoxProps, detail::schemaArrayLen(kUiCheckBoxProps)
};
inline constexpr ClassSchema kUiRadioButtonSchema{
    ClassId::UiRadioButton, "matlab.ui.control.RadioButton", "uiradiobutton", "UiRadioButton",
    kUiRadioButtonProps, detail::schemaArrayLen(kUiRadioButtonProps)
};
inline constexpr ClassSchema kUiSwitchSchema{
    ClassId::UiSwitch, "matlab.ui.control.Switch", "uiswitch", "UiSwitch",
    kUiSwitchProps, detail::schemaArrayLen(kUiSwitchProps)
};
inline constexpr ClassSchema kUiToggleSwitchSchema{
    ClassId::UiToggleSwitch, "matlab.ui.control.ToggleSwitch", "uitoggleswitch", "UiToggleSwitch",
    kUiSwitchProps, detail::schemaArrayLen(kUiSwitchProps)
};
inline constexpr ClassSchema kUiRockerSwitchSchema{
    ClassId::UiRockerSwitch, "matlab.ui.control.RockerSwitch", "uirockerswitch", "UiRockerSwitch",
    kUiSwitchProps, detail::schemaArrayLen(kUiSwitchProps)
};
inline constexpr ClassSchema kUiSliderSchema{
    ClassId::UiSlider, "matlab.ui.control.Slider", "uislider", "UiSlider",
    kUiSliderProps, detail::schemaArrayLen(kUiSliderProps)
};
inline constexpr ClassSchema kUiRangeSliderSchema{
    ClassId::UiRangeSlider, "matlab.ui.control.RangeSlider", "uirangeslider", "UiRangeSlider",
    kUiRangeSliderProps, detail::schemaArrayLen(kUiRangeSliderProps)
};
inline constexpr ClassSchema kUiSpinnerSchema{
    ClassId::UiSpinner, "matlab.ui.control.Spinner", "uispinner", "UiSpinner",
    kUiSpinnerProps, detail::schemaArrayLen(kUiSpinnerProps)
};
inline constexpr ClassSchema kUiEditFieldSchema{
    ClassId::UiEditField, "matlab.ui.control.EditField", "uieditfield", "UiEditField",
    kUiEditFieldProps, detail::schemaArrayLen(kUiEditFieldProps)
};
inline constexpr ClassSchema kUiNumericEditFieldSchema{
    ClassId::UiNumericEditField, "matlab.ui.control.NumericEditField", "uinumericeditfield", "UiNumericEditField",
    kUiNumericEditFieldProps, detail::schemaArrayLen(kUiNumericEditFieldProps)
};
inline constexpr ClassSchema kUiTextAreaSchema{
    ClassId::UiTextArea, "matlab.ui.control.TextArea", "uitextarea", "UiTextArea",
    kUiTextAreaProps, detail::schemaArrayLen(kUiTextAreaProps)
};
inline constexpr ClassSchema kUiDropDownSchema{
    ClassId::UiDropDown, "matlab.ui.control.DropDown", "uidropdown", "UiDropDown",
    kUiDropDownProps, detail::schemaArrayLen(kUiDropDownProps)
};
inline constexpr ClassSchema kUiListBoxSchema{
    ClassId::UiListBox, "matlab.ui.control.ListBox", "uilistbox", "UiListBox",
    kUiListBoxProps, detail::schemaArrayLen(kUiListBoxProps)
};
inline constexpr ClassSchema kUiLampSchema{
    ClassId::UiLamp, "matlab.ui.control.Lamp", "uilamp", "UiLamp",
    kUiLampProps, detail::schemaArrayLen(kUiLampProps)
};
inline constexpr ClassSchema kUiToggleButtonSchema{
    ClassId::UiToggleButton, "matlab.ui.control.ToggleButton", "uitogglebutton", "UiToggleButton",
    kUiToggleButtonProps, detail::schemaArrayLen(kUiToggleButtonProps)
};
inline constexpr ClassSchema kUiHyperlinkSchema{
    ClassId::UiHyperlink, "matlab.ui.control.Hyperlink", "uihyperlink", "UiHyperlink",
    kUiHyperlinkProps, detail::schemaArrayLen(kUiHyperlinkProps)
};
inline constexpr ClassSchema kUiHtmlSchema{
    ClassId::UiHtml, "matlab.ui.control.HTML", "uihtml", "UiHtml",
    kUiHtmlProps, detail::schemaArrayLen(kUiHtmlProps)
};

Value makeCellStr(keel::ArrayRef<keel::StringRef> items, keel::Allocator *mr)
{
    Value c = cells::create(1, items.size(), mr);
    for (keel::usize i = 0; i < items.size(); ++i)
        cells::atMut(c, i) = Value::fromString(items[i], mr);
    return c;
}

} // namespace

const ClassSchema &uiButtonSchema() noexcept { return kUiButtonSchema; }
const ClassSchema &uiStateButtonSchema() noexcept { return kUiStateButtonSchema; }
const ClassSchema &uiLabelSchema() noexcept { return kUiLabelSchema; }
const ClassSchema &uiCheckBoxSchema() noexcept { return kUiCheckBoxSchema; }
const ClassSchema &uiRadioButtonSchema() noexcept { return kUiRadioButtonSchema; }
const ClassSchema &uiSwitchSchema() noexcept { return kUiSwitchSchema; }
const ClassSchema &uiToggleSwitchSchema() noexcept { return kUiToggleSwitchSchema; }
const ClassSchema &uiRockerSwitchSchema() noexcept { return kUiRockerSwitchSchema; }
const ClassSchema &uiSliderSchema() noexcept { return kUiSliderSchema; }
const ClassSchema &uiRangeSliderSchema() noexcept { return kUiRangeSliderSchema; }
const ClassSchema &uiSpinnerSchema() noexcept { return kUiSpinnerSchema; }
const ClassSchema &uiEditFieldSchema() noexcept { return kUiEditFieldSchema; }
const ClassSchema &uiNumericEditFieldSchema() noexcept { return kUiNumericEditFieldSchema; }
const ClassSchema &uiTextAreaSchema() noexcept { return kUiTextAreaSchema; }
const ClassSchema &uiDropDownSchema() noexcept { return kUiDropDownSchema; }
const ClassSchema &uiListBoxSchema() noexcept { return kUiListBoxSchema; }
const ClassSchema &uiLampSchema() noexcept { return kUiLampSchema; }
const ClassSchema &uiToggleButtonSchema() noexcept { return kUiToggleButtonSchema; }
const ClassSchema &uiHyperlinkSchema() noexcept { return kUiHyperlinkSchema; }
const ClassSchema &uiHtmlSchema() noexcept { return kUiHtmlSchema; }

Value factoryDefaultUiControls(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
{
    auto str = [&](keel::StringRef s) { return Value::fromString(s, mr); };
    auto vec2 = [&](keel::f64 a, keel::f64 b) {
        const keel::f64 v[2] = {a, b};
        return detail::makeSchemaVec(v, 2, mr);
    };
    auto vec4 = [&](keel::f64 a, keel::f64 b, keel::f64 c, keel::f64 d) {
        const keel::f64 v[4] = {a, b, c, d};
        return detail::makeSchemaVec(v, 4, mr);
    };
    auto rgb = [&](keel::f64 r, keel::f64 g, keel::f64 b) {
        const keel::f64 v[3] = {r, g, b};
        return detail::makeSchemaVec(v, 3, mr);
    };
    const keel::f64 inf = keel::Limits<keel::f64>::infinity();

    if (prop == "Type")
        return str(schemaFor(cls).typeName);
    if (prop == "Visible" || prop == "Enable" || prop == "Interruptible")
        return str("on");
    if (prop == "BeingDeleted")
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
    if (prop == "FontColor")
        return cls == ClassId::UiHyperlink ? rgb(0.0, 0.4470, 0.7410) : rgb(0.0, 0.0, 0.0);
    if (prop == "VisitedColor")
        return rgb(0.4940, 0.1840, 0.5560);
    if (prop == "VerticalAlignment")
        return str("center");
    if (prop == "IconAlignment")
        return str("left");
    if (prop == "Interpreter")
        return str("none");
    if (prop == "Orientation")
        return str(cls == ClassId::UiToggleSwitch || cls == ClassId::UiRockerSwitch ? "vertical" : "horizontal");
    if (prop == "Tooltip" || prop == "Tag" || prop == "Icon" || prop == "Placeholder"
        || prop == "URL" || prop == "HTMLSource"
        || prop == "CreateFcn" || prop == "DeleteFcn" || prop == "ButtonPushedFcn"
        || prop == "ValueChangedFcn" || prop == "ValueChangingFcn" || prop == "DropDownOpeningFcn"
        || prop == "HyperlinkClickedFcn" || prop == "DataChangedFcn" || prop == "HTMLEventReceivedFcn"
        || prop == "ClickedFcn" || prop == "DoubleClickedFcn")
        return str("");
    if (prop == "UserData" || prop == "Data")
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    if (prop == "ItemsData")
        return cells::create(0, 0, mr);

    if (prop == "WordWrap")
        return str(cls == ClassId::UiTextArea ? "on" : "off");
    if (prop == "Editable")
        return str(cls == ClassId::UiDropDown ? "off" : "on");
    if (prop == "Multiselect" || prop == "RoundFractionalValues" || prop == "AllowEmpty")
        return str("off");
    if (prop == "LowerLimitInclusive" || prop == "UpperLimitInclusive")
        return str("on");
    if (prop == "ValueDisplayFormat")
        return str("%11.4g");
    if (prop == "CharacterLimits")
        return vec2(0.0, inf);

    if (prop == "HorizontalAlignment") {
        if (cls == ClassId::UiButton || cls == ClassId::UiStateButton || cls == ClassId::UiToggleButton)
            return str("center");
        if (cls == ClassId::UiSpinner || cls == ClassId::UiNumericEditField)
            return str("right");
        return str("left");
    }
    if (prop == "BackgroundColor") {
        if (cls == ClassId::UiLabel || cls == ClassId::UiHyperlink)
            return str("none");
        if (cls == ClassId::UiButton || cls == ClassId::UiStateButton || cls == ClassId::UiToggleButton || cls == ClassId::UiDropDown)
            return rgb(0.96, 0.96, 0.96);
        return rgb(1.0, 1.0, 1.0);
    }

    if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition") {
        if (cls == ClassId::UiLabel)       return vec4(100.0, 100.0, 33.0, 22.0);
        if (cls == ClassId::UiCheckBox)    return vec4(100.0, 100.0, 81.0, 22.0);
        if (cls == ClassId::UiRadioButton) return vec4(10.0, 10.0, 91.0, 22.0);
        if (cls == ClassId::UiSwitch)      return vec4(100.0, 100.0, 45.0, 20.0);
        if (cls == ClassId::UiToggleSwitch || cls == ClassId::UiRockerSwitch)
            return vec4(100.0, 100.0, 20.0, 45.0);
        if (cls == ClassId::UiSlider || cls == ClassId::UiRangeSlider)
            return vec4(100.0, 100.0, 150.0, 3.0);
        if (cls == ClassId::UiTextArea)    return vec4(100.0, 100.0, 150.0, 60.0);
        if (cls == ClassId::UiListBox)     return vec4(100.0, 100.0, 100.0, 74.0);
        if (cls == ClassId::UiLamp)        return vec4(100.0, 100.0, 20.0, 20.0);
        return vec4(100.0, 100.0, 100.0, 22.0);
    }

    if (prop == "Text") {
        if (cls == ClassId::UiButton || cls == ClassId::UiStateButton) return str("Button");
        if (cls == ClassId::UiToggleButton) return str("Option");
        if (cls == ClassId::UiLabel)        return str("Label");
        if (cls == ClassId::UiHyperlink)    return str("Hyperlink");
        if (cls == ClassId::UiCheckBox)     return str("Check Box");
        if (cls == ClassId::UiRadioButton)  return str("Option");
        return str("");
    }
    if (prop == "Items") {
        if (cls == ClassId::UiSwitch || cls == ClassId::UiToggleSwitch || cls == ClassId::UiRockerSwitch) {
            static constexpr keel::StringRef kSw[] = {"Off", "On"};
            return makeCellStr(kSw, mr);
        }
        if (cls == ClassId::UiDropDown) {
            static constexpr keel::StringRef kDd[] = {"Option 1", "Option 2", "Option 3", "Option 4"};
            return makeCellStr(kDd, mr);
        }
        if (cls == ClassId::UiListBox) {
            static constexpr keel::StringRef kLb[] = {"Item 1", "Item 2", "Item 3", "Item 4"};
            return makeCellStr(kLb, mr);
        }
    }
    if (prop == "Limits") {
        if (cls == ClassId::UiSlider || cls == ClassId::UiRangeSlider)
            return vec2(0.0, 100.0);
        return vec2(-inf, inf);
    }
    if (prop == "Step")
        return Value::scalar(1.0, mr);
    if (prop == "MajorTicks") {
        static constexpr keel::f64 kTicks[6] = {0.0, 20.0, 40.0, 60.0, 80.0, 100.0};
        return detail::makeSchemaVec(kTicks, 6, mr);
    }
    if (prop == "MajorTickLabels") {
        static constexpr keel::StringRef kLbls[] = {"0", "20", "40", "60", "80", "100"};
        return makeCellStr(kLbls, mr);
    }
    if (prop == "MinorTicks")
        return Value::matrix(1, 0, ValueType::DOUBLE, mr);
    if (prop == "MajorTicksMode" || prop == "MajorTickLabelsMode" || prop == "MinorTicksMode")
        return str("auto");
    if (prop == "ValueIndex")
        return Value::scalar(1.0, mr);
    if (prop == "Color" && cls == ClassId::UiLamp)
        return rgb(0.0, 1.0, 0.0);

    if (prop == "Value") {
        if (cls == ClassId::UiStateButton || cls == ClassId::UiToggleButton || cls == ClassId::UiCheckBox || cls == ClassId::UiRadioButton)
            return Value::logicalScalar(false, mr);
        if (cls == ClassId::UiSwitch || cls == ClassId::UiToggleSwitch || cls == ClassId::UiRockerSwitch)
            return str("Off");
        if (cls == ClassId::UiSlider || cls == ClassId::UiSpinner || cls == ClassId::UiNumericEditField)
            return Value::scalar(0.0, mr);
        if (cls == ClassId::UiRangeSlider)
            return vec2(0.0, 100.0);
        if (cls == ClassId::UiEditField)
            return str("");
        if (cls == ClassId::UiTextArea) {
            Value c = cells::create(1, 1, mr);
            cells::atMut(c, 0) = str("");
            return c;
        }
        if (cls == ClassId::UiDropDown)
            return str("Option 1");
        if (cls == ClassId::UiListBox)
            return str("Item 1");
    }
    return Value::matrix(0, 0, ValueType::DOUBLE, mr);
}

} // namespace numkit::gfx
