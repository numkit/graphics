// src/schema/ui_data_menus.cpp
//
// Phase 4 Handle Graphics schemas and factory defaults for Image, Table,
// Tree/CheckBoxTree/TreeNode, Menu/ContextMenu, Toolbar/PushTool/ToggleTool,
// and ProgressDialog.

#include "schema/schema_internal.hpp"
#include <numkit/value/cell_ops.hpp>

namespace numkit::gfx {

namespace {

inline constexpr keel::StringRef kImgScaleChoices[] = {
    "fit", "fill", "none", "stretch", "scaledown"
};
inline constexpr keel::StringRef kImgHAlignChoices[] = {
    "left", "center", "right"
};
inline constexpr keel::StringRef kImgVAlignChoices[] = {
    "top", "center", "bottom"
};
inline constexpr keel::StringRef kTableSelChoices[] = {
    "cell", "row", "column"
};

inline constexpr PropertySpec kUiImageProps[] = {
    {"ImageSource",         PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ScaleMethod",         PropKind::Enum,         PropFlag::AffectsRender, nullptr, kImgScaleChoices, detail::schemaArrayLen(kImgScaleChoices), 0},
    {"HorizontalAlignment", PropKind::Enum,         PropFlag::AffectsRender, nullptr, kImgHAlignChoices, detail::schemaArrayLen(kImgHAlignChoices), 0},
    {"VerticalAlignment",   PropKind::Enum,         PropFlag::AffectsRender, nullptr, kImgVAlignChoices, detail::schemaArrayLen(kImgVAlignChoices), 0},
    {"BackgroundColor",     PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"URL",                 PropKind::String,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ImageClickedFcn",     PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Enable",              PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Visible",             PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Tooltip",             PropKind::StringOrCellStr, PropFlag::None,       nullptr, nullptr, 0, 0},
    {"Position",            PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",       PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",       PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",               PropKind::Enum,         PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Layout",              PropKind::Any,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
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

inline constexpr PropertySpec kUiTableProps[] = {
    {"Data",                  PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"DisplayData",           PropKind::Any,          PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"ColumnName",            PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"RowName",               PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ColumnWidth",           PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ColumnEditable",        PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ColumnSortable",        PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ColumnFormat",          PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"RowStriping",           PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BackgroundColor",       PropKind::DoubleMatrix, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"ForegroundColor",       PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"SelectionType",         PropKind::Enum,         PropFlag::AffectsRender, nullptr, kTableSelChoices, detail::schemaArrayLen(kTableSelChoices), 0},
    {"Selection",             PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Multiselect",           PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontName",              PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontSize",              PropKind::DoubleScalar, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontWeight",            PropKind::Enum,         PropFlag::AffectsRender, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0},
    {"FontAngle",             PropKind::Enum,         PropFlag::AffectsRender, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0},
    {"Enable",                PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Visible",               PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Tooltip",               PropKind::StringOrCellStr, PropFlag::None,       nullptr, nullptr, 0, 0},
    {"CellEditCallback",      PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CellSelectionCallback", PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"SelectionChangedFcn",   PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DisplayDataChangedFcn", PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ClickedFcn",            PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DoubleClickedFcn",      PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Position",              PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",         PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",         PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",                 PropKind::Enum,         PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Layout",                PropKind::Any,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"ContextMenu",           PropKind::Handle,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Parent",                PropKind::Handle,       PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",              PropKind::HandleArray,  PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility",      PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",            PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",         PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CreateFcn",             PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DeleteFcn",             PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"BeingDeleted",          PropKind::OnOff,        PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Type",                  PropKind::String,       PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Tag",                   PropKind::String,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UserData",              PropKind::Any,          PropFlag::None,          nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiTreeProps[] = {
    {"SelectedNodes",          PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"CheckedNodes",           PropKind::Any,          PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Multiselect",            PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Editable",               PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"BackgroundColor",        PropKind::ColorOrNone,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontName",               PropKind::String,       PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontSize",               PropKind::DoubleScalar, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"FontWeight",             PropKind::Enum,         PropFlag::AffectsRender, nullptr, detail::kP2Enum_3, detail::schemaArrayLen(detail::kP2Enum_3), 0},
    {"FontAngle",              PropKind::Enum,         PropFlag::AffectsRender, nullptr, detail::kP2Enum_2, detail::schemaArrayLen(detail::kP2Enum_2), 0},
    {"FontColor",              PropKind::ColorSpec,    PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Enable",                 PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Visible",                PropKind::OnOff,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Tooltip",                PropKind::StringOrCellStr, PropFlag::None,       nullptr, nullptr, 0, 0},
    {"SelectionChangedFcn",    PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CheckedNodesChangedFcn", PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"NodeExpandedFcn",        PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"NodeCollapsedFcn",       PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"NodeTextChangedFcn",     PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ClickedFcn",             PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DoubleClickedFcn",       PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Position",               PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"InnerPosition",          PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"OuterPosition",          PropKind::DoubleVec,    PropFlag::AffectsLayout | PropFlag::PreserveOnReset, nullptr, nullptr, 0, 4},
    {"Units",                  PropKind::Enum,         PropFlag::PreserveOnReset, nullptr, detail::kP2Enum_16, detail::schemaArrayLen(detail::kP2Enum_16), 0},
    {"Layout",                 PropKind::Any,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"ContextMenu",            PropKind::Handle,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"Parent",                 PropKind::Handle,       PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",               PropKind::HandleArray,  PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility",       PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",             PropKind::Enum,         PropFlag::None,          nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",          PropKind::OnOff,        PropFlag::None,          nullptr, nullptr, 0, 0},
    {"CreateFcn",              PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"DeleteFcn",              PropKind::Callback,     PropFlag::None,          nullptr, nullptr, 0, 0},
    {"BeingDeleted",           PropKind::OnOff,        PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Type",                   PropKind::String,       PropFlag::ReadOnly,      nullptr, nullptr, 0, 0},
    {"Tag",                    PropKind::String,       PropFlag::None,          nullptr, nullptr, 0, 0},
    {"UserData",               PropKind::Any,          PropFlag::None,          nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiTreeNodeProps[] = {
    {"Text",             PropKind::String,      PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"NodeData",         PropKind::Any,         PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Icon",             PropKind::Any,         PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"ContextMenu",      PropKind::Handle,      PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Parent",           PropKind::Handle,      PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",         PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum,        PropFlag::None,            nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",       PropKind::Enum,        PropFlag::None,            nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",    PropKind::OnOff,       PropFlag::None,            nullptr, nullptr, 0, 0},
    {"CreateFcn",        PropKind::Callback,    PropFlag::None,            nullptr, nullptr, 0, 0},
    {"DeleteFcn",        PropKind::Callback,    PropFlag::None,            nullptr, nullptr, 0, 0},
    {"BeingDeleted",     PropKind::OnOff,       PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Type",             PropKind::String,      PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Tag",              PropKind::String,      PropFlag::None,            nullptr, nullptr, 0, 0},
    {"UserData",         PropKind::Any,         PropFlag::None,            nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiMenuProps[] = {
    {"Text",             PropKind::String,          PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Accelerator",      PropKind::String,          PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Mnemonic",         PropKind::String,          PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Checked",          PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Separator",        PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Enable",           PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Visible",          PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"ForegroundColor",  PropKind::ColorSpec,       PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Tooltip",          PropKind::StringOrCellStr, PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Position",         PropKind::DoubleScalar,    PropFlag::None,            nullptr, nullptr, 0, 0},
    {"MenuSelectedFcn",  PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Parent",           PropKind::Handle,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",         PropKind::HandleArray,     PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum,            PropFlag::None,            nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",       PropKind::Enum,            PropFlag::None,            nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",    PropKind::OnOff,           PropFlag::None,            nullptr, nullptr, 0, 0},
    {"CreateFcn",        PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"DeleteFcn",        PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"BeingDeleted",     PropKind::OnOff,           PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Type",             PropKind::String,          PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Tag",              PropKind::String,          PropFlag::None,            nullptr, nullptr, 0, 0},
    {"UserData",         PropKind::Any,             PropFlag::None,            nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiContextMenuProps[] = {
    {"Position",              PropKind::DoubleVec,   PropFlag::None,            nullptr, nullptr, 0, 2},
    {"Visible",               PropKind::OnOff,       PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"ContextMenuOpeningFcn", PropKind::Callback,    PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Parent",                PropKind::Handle,      PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",              PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility",      PropKind::Enum,        PropFlag::None,            nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",            PropKind::Enum,        PropFlag::None,            nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",         PropKind::OnOff,       PropFlag::None,            nullptr, nullptr, 0, 0},
    {"CreateFcn",             PropKind::Callback,    PropFlag::None,            nullptr, nullptr, 0, 0},
    {"DeleteFcn",             PropKind::Callback,    PropFlag::None,            nullptr, nullptr, 0, 0},
    {"BeingDeleted",          PropKind::OnOff,       PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Type",                  PropKind::String,      PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Tag",                   PropKind::String,      PropFlag::None,            nullptr, nullptr, 0, 0},
    {"UserData",              PropKind::Any,         PropFlag::None,            nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiToolbarProps[] = {
    {"BackgroundColor",  PropKind::ColorOrNone, PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Visible",          PropKind::OnOff,       PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Parent",           PropKind::Handle,      PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"Children",         PropKind::HandleArray, PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum,        PropFlag::None,            nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",       PropKind::Enum,        PropFlag::None,            nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",    PropKind::OnOff,       PropFlag::None,            nullptr, nullptr, 0, 0},
    {"CreateFcn",        PropKind::Callback,    PropFlag::None,            nullptr, nullptr, 0, 0},
    {"DeleteFcn",        PropKind::Callback,    PropFlag::None,            nullptr, nullptr, 0, 0},
    {"BeingDeleted",     PropKind::OnOff,       PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Type",             PropKind::String,      PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Tag",              PropKind::String,      PropFlag::None,            nullptr, nullptr, 0, 0},
    {"UserData",         PropKind::Any,         PropFlag::None,            nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiPushToolProps[] = {
    {"Icon",             PropKind::Any,             PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Tooltip",          PropKind::StringOrCellStr, PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Separator",        PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Enable",           PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Visible",          PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"ClickedCallback",  PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Parent",           PropKind::Handle,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum,            PropFlag::None,            nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",       PropKind::Enum,            PropFlag::None,            nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",    PropKind::OnOff,           PropFlag::None,            nullptr, nullptr, 0, 0},
    {"CreateFcn",        PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"DeleteFcn",        PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"BeingDeleted",     PropKind::OnOff,           PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Type",             PropKind::String,          PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Tag",              PropKind::String,          PropFlag::None,            nullptr, nullptr, 0, 0},
    {"UserData",         PropKind::Any,             PropFlag::None,            nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiToggleToolProps[] = {
    {"Icon",             PropKind::Any,             PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Tooltip",          PropKind::StringOrCellStr, PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Separator",        PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"State",            PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Enable",           PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"Visible",          PropKind::OnOff,           PropFlag::AffectsRender,   nullptr, nullptr, 0, 0},
    {"ClickedCallback",  PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"OnCallback",       PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"OffCallback",      PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"Parent",           PropKind::Handle,          PropFlag::PreserveOnReset, nullptr, nullptr, 0, 0},
    {"HandleVisibility", PropKind::Enum,            PropFlag::None,            nullptr, detail::kP2Enum_22, detail::schemaArrayLen(detail::kP2Enum_22), 0},
    {"BusyAction",       PropKind::Enum,            PropFlag::None,            nullptr, detail::kP2Enum_23, detail::schemaArrayLen(detail::kP2Enum_23), 0},
    {"Interruptible",    PropKind::OnOff,           PropFlag::None,            nullptr, nullptr, 0, 0},
    {"CreateFcn",        PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"DeleteFcn",        PropKind::Callback,        PropFlag::None,            nullptr, nullptr, 0, 0},
    {"BeingDeleted",     PropKind::OnOff,           PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Type",             PropKind::String,          PropFlag::ReadOnly,        nullptr, nullptr, 0, 0},
    {"Tag",              PropKind::String,          PropFlag::None,            nullptr, nullptr, 0, 0},
    {"UserData",         PropKind::Any,             PropFlag::None,            nullptr, nullptr, 0, 0},
};

inline constexpr PropertySpec kUiProgressDialogProps[] = {
    {"Title",           PropKind::String,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Message",         PropKind::StringOrCellStr, PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Value",           PropKind::DoubleScalar,  PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Indeterminate",   PropKind::OnOff,         PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Cancelable",      PropKind::OnOff,         PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"CancelText",      PropKind::String,        PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"CancelRequested", PropKind::LogicalScalar, PropFlag::None,          nullptr, nullptr, 0, 0},
    {"ShowPercentage",  PropKind::OnOff,         PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
    {"Icon",            PropKind::Any,           PropFlag::AffectsRender, nullptr, nullptr, 0, 0},
};

inline constexpr ClassSchema kUiImageSchema{
    ClassId::UiImage, "matlab.ui.control.Image", "uiimage", "UiImage",
    kUiImageProps, detail::schemaArrayLen(kUiImageProps)
};
inline constexpr ClassSchema kUiTableSchema{
    ClassId::UiTable, "matlab.ui.control.Table", "uitable", "UiTable",
    kUiTableProps, detail::schemaArrayLen(kUiTableProps)
};
inline constexpr ClassSchema kUiTreeSchema{
    ClassId::UiTree, "matlab.ui.container.Tree", "uitree", "UiTree",
    kUiTreeProps, detail::schemaArrayLen(kUiTreeProps)
};
inline constexpr ClassSchema kUiCheckBoxTreeSchema{
    ClassId::UiCheckBoxTree, "matlab.ui.container.CheckBoxTree", "uicheckboxtree", "UiCheckBoxTree",
    kUiTreeProps, detail::schemaArrayLen(kUiTreeProps)
};
inline constexpr ClassSchema kUiTreeNodeSchema{
    ClassId::UiTreeNode, "matlab.ui.container.TreeNode", "uitreenode", "UiTreeNode",
    kUiTreeNodeProps, detail::schemaArrayLen(kUiTreeNodeProps)
};
inline constexpr ClassSchema kUiMenuSchema{
    ClassId::UiMenu, "matlab.ui.container.Menu", "uimenu", "UiMenu",
    kUiMenuProps, detail::schemaArrayLen(kUiMenuProps)
};
inline constexpr ClassSchema kUiContextMenuSchema{
    ClassId::UiContextMenu, "matlab.ui.container.ContextMenu", "uicontextmenu", "UiContextMenu",
    kUiContextMenuProps, detail::schemaArrayLen(kUiContextMenuProps)
};
inline constexpr ClassSchema kUiToolbarSchema{
    ClassId::UiToolbar, "matlab.ui.container.Toolbar", "uitoolbar", "UiToolbar",
    kUiToolbarProps, detail::schemaArrayLen(kUiToolbarProps)
};
inline constexpr ClassSchema kUiPushToolSchema{
    ClassId::UiPushTool, "matlab.ui.container.toolbar.PushTool", "uipushtool", "UiPushTool",
    kUiPushToolProps, detail::schemaArrayLen(kUiPushToolProps)
};
inline constexpr ClassSchema kUiToggleToolSchema{
    ClassId::UiToggleTool, "matlab.ui.container.toolbar.ToggleTool", "uitoggletool", "UiToggleTool",
    kUiToggleToolProps, detail::schemaArrayLen(kUiToggleToolProps)
};
inline constexpr ClassSchema kUiProgressDialogSchema{
    ClassId::UiProgressDialog, "matlab.ui.dialog.ProgressDialog", "uiprogressdlg", "",
    kUiProgressDialogProps, detail::schemaArrayLen(kUiProgressDialogProps)
};

} // namespace

const ClassSchema &uiImageSchema() noexcept { return kUiImageSchema; }
const ClassSchema &uiTableSchema() noexcept { return kUiTableSchema; }
const ClassSchema &uiTreeSchema() noexcept { return kUiTreeSchema; }
const ClassSchema &uiCheckBoxTreeSchema() noexcept { return kUiCheckBoxTreeSchema; }
const ClassSchema &uiTreeNodeSchema() noexcept { return kUiTreeNodeSchema; }
const ClassSchema &uiMenuSchema() noexcept { return kUiMenuSchema; }
const ClassSchema &uiContextMenuSchema() noexcept { return kUiContextMenuSchema; }
const ClassSchema &uiToolbarSchema() noexcept { return kUiToolbarSchema; }
const ClassSchema &uiPushToolSchema() noexcept { return kUiPushToolSchema; }
const ClassSchema &uiToggleToolSchema() noexcept { return kUiToggleToolSchema; }
const ClassSchema &uiProgressDialogSchema() noexcept { return kUiProgressDialogSchema; }

Value factoryDefaultUiDataMenus(ClassId cls, keel::StringRef prop, keel::Allocator *mr)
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

    if (prop == "Type")
        return str(schemaFor(cls).typeName);
    if (prop == "Visible")
        return str(cls == ClassId::UiContextMenu ? "off" : "on");
    if (prop == "Enable" || prop == "Interruptible" || prop == "RowStriping")
        return str("on");
    if (prop == "BeingDeleted" || prop == "Checked" || prop == "Separator" || prop == "State"
        || prop == "Editable" || prop == "Indeterminate" || prop == "Cancelable" || prop == "ShowPercentage")
        return str("off");
    if (prop == "Multiselect")
        return str(cls == ClassId::UiTable ? "on" : "off");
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
    if (prop == "FontColor" || prop == "ForegroundColor")
        return rgb(0.0, 0.0, 0.0);
    if (prop == "ScaleMethod")
        return str("fit");
    if (prop == "HorizontalAlignment" || prop == "VerticalAlignment")
        return str("center");
    if (prop == "SelectionType")
        return str("cell");
    if (prop == "ColumnName" || prop == "RowName")
        return str("numbered");
    if (prop == "ColumnWidth")
        return str("auto");
    if (prop == "ColumnEditable" || prop == "ColumnSortable" || prop == "CancelRequested")
        return Value::logicalScalar(false, mr);
    if (prop == "ColumnFormat")
        return cells::create(1, 0, mr);
    if (prop == "CancelText")
        return str("Cancel");

    if (prop == "BackgroundColor") {
        if (cls == ClassId::UiImage)
            return str("none");
        if (cls == ClassId::UiToolbar)
            return rgb(0.94, 0.94, 0.94);
        if (cls == ClassId::UiTable) {
            Value m = Value::matrix(2, 3, ValueType::DOUBLE, mr);
            keel::f64 *d = m.dataMut<keel::f64>();
            d[0] = 1.0;  d[2] = 1.0;  d[4] = 1.0;
            d[1] = 0.94; d[3] = 0.94; d[5] = 0.94;
            return m;
        }
        return rgb(1.0, 1.0, 1.0);
    }

    if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition") {
        if (cls == ClassId::UiImage) return vec4(100.0, 100.0, 100.0, 100.0);
        if (cls == ClassId::UiTable) return vec4(20.0, 20.0, 300.0, 300.0);
        if (cls == ClassId::UiTree || cls == ClassId::UiCheckBoxTree)
            return vec4(20.0, 20.0, 150.0, 150.0);
        if (cls == ClassId::UiContextMenu) return vec2(0.0, 0.0);
        if (cls == ClassId::UiMenu) return Value::scalar(1.0, mr);
    }

    if (prop == "Text")
        return str(cls == ClassId::UiTreeNode ? "Node" : "");
    if (prop == "Value" && cls == ClassId::UiProgressDialog)
        return Value::scalar(0.0, mr);
    if (prop == "ImageSource" || prop == "URL" || prop == "Icon" || prop == "Title"
        || prop == "Message" || prop == "Accelerator" || prop == "Mnemonic"
        || prop == "Tooltip" || prop == "Tag" || prop == "CreateFcn" || prop == "DeleteFcn"
        || prop == "ImageClickedFcn" || prop == "CellEditCallback" || prop == "CellSelectionCallback"
        || prop == "SelectionChangedFcn" || prop == "DisplayDataChangedFcn"
        || prop == "CheckedNodesChangedFcn" || prop == "NodeExpandedFcn" || prop == "NodeCollapsedFcn"
        || prop == "NodeTextChangedFcn" || prop == "MenuSelectedFcn" || prop == "ContextMenuOpeningFcn"
        || prop == "ClickedCallback" || prop == "OnCallback" || prop == "OffCallback"
        || prop == "ClickedFcn" || prop == "DoubleClickedFcn")
        return str("");
    return Value::matrix(0, 0, ValueType::DOUBLE, mr);
}

} // namespace numkit::gfx
