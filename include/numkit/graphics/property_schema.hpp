/// @file property_schema.hpp
/// @ingroup group_graphics
// Declarative Handle Graphics property schema, validators, and factory defaults.
#pragma once

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>
#include <numkit/value/value.hpp>

namespace numkit::gfx {

using NodeId = keel::i32;

inline constexpr NodeId kInvalidNodeId     = -1;
inline constexpr NodeId kPlaceholderNodeId = 0;
inline constexpr NodeId kRootNodeId        = 1;

enum class ClassId : keel::u8 {
    Placeholder = 0,
    Root,
    Figure,
    Theme,
    // Reserved for Phases 2 & 3:
    Axes,
    PolarAxes,
    TiledChartLayout,
    NumericRuler,
    Text,
    Legend,
    ColorBar,
    ConstantLine,
    Line,
    Scatter,
    Bar,
    Stem,
    ErrorBar,
    Quiver,
    Area,
    Stair,
    Surface,
    Contour,
    Image,
    Histogram,
    Patch,
    AnimatedLine,
    TextBox,
    Light,
    BoxChart,
    Histogram2,
    HeatmapChart,
    Rectangle,
    Group,
    HgTransform,
    FunctionLine,
    ParameterizedFunctionLine,
    // Phase 4: Modern UI (App Designer / uifigure)
    UiGridLayout,
    UiGridLayoutOptions,
    UiPanel,
    UiTabGroup,
    UiTab,
    UiButtonGroup,
    UiButton,
    UiStateButton,
    UiLabel,
    UiCheckBox,
    UiRadioButton,
    UiSwitch,
    UiToggleSwitch,
    UiRockerSwitch,
    UiSlider,
    UiRangeSlider,
    UiSpinner,
    UiEditField,
    UiNumericEditField,
    UiTextArea,
    UiDropDown,
    UiListBox,
    UiLamp,
    UiToggleButton, UiHyperlink, UiHtml,
    UiImage,
    UiTable,
    UiTree,
    UiCheckBoxTree,
    UiTreeNode,
    UiMenu,
    UiContextMenu,
    UiToolbar,
    UiPushTool,
    UiToggleTool,
    UiProgressDialog,
};

enum class PropKind : keel::u8 {
    DoubleScalar = 0,
    LogicalScalar,  // scalar logical (accepts logical or 0/1 numeric)
    DoubleVec,      // fixed-length row vector (vecLen)
    DoubleMatrix,   // 2-D double matrix (e.g. Colormap Nx3, PointerShapeCData 16x16)
    DoubleArray,    // arbitrary numeric array
    OnOff,          // 'on' | 'off' (accepts logical / 0 / 1)
    Enum,           // case-insensitive + unique-prefix choice from enumChoices
    ColorSpec,      // RGB triplet [r g b] (accepts 'r', 'red', '#RGB', '#RRGGBB', [r g b])
    ColorOrNone,    // ColorSpec or 'none'
    ColorOrAuto,    // ColorSpec or 'auto'
    ColorOrAutoNone,// ColorSpec or 'auto' or 'none'
    String,         // char row vector
    StringOrCellStr,// char, string, or cellstr
    Callback,       // '', [], char/string, function_handle, or {fn, args...}
    Handle,         // scalar graphics handle (or empty GraphicsPlaceholder)
    HandleArray,    // column vector of graphics handles
    Theme,          // GraphicsTheme object (or 'light'/'dark' shorthand on Figure.Theme)
    Any,            // arbitrary Value (e.g. UserData)
};

namespace PropFlag {
inline constexpr keel::u32 None            = 0u;
inline constexpr keel::u32 ReadOnly        = 1u << 0;
inline constexpr keel::u32 Hidden          = 1u << 1;
inline constexpr keel::u32 AffectsLayout   = 1u << 2;
inline constexpr keel::u32 AffectsLimits   = 1u << 3;
inline constexpr keel::u32 AffectsRender   = 1u << 4;
inline constexpr keel::u32 PreserveOnReset = 1u << 5;
} // namespace PropFlag

struct PropertySpec {
    keel::StringRef name;
    PropKind kind;
    keel::u32 flags;
    keel::StringRef pairedMode; // empty if none (e.g. "RendererMode" for "Renderer")
    const keel::StringRef *enumChoices;
    keel::usize enumCount;
    keel::usize vecLen;     // fixed length for DoubleVec (0 if variable)

    bool isReadOnly() const noexcept { return (flags & PropFlag::ReadOnly) != 0u; }
    bool isHidden() const noexcept { return (flags & PropFlag::Hidden) != 0u; }
    bool preserveOnReset() const noexcept { return (flags & PropFlag::PreserveOnReset) != 0u; }
};

struct ClassSchema {
    ClassId id;
    keel::StringRef className;     // e.g. "matlab.ui.Figure"
    keel::StringRef typeName;      // e.g. "figure"
    keel::StringRef defaultPrefix; // e.g. "Figure" (for defaultFigureColor)
    const PropertySpec *props;
    keel::usize propCount;

    const PropertySpec *findProperty(keel::StringRef raw) const noexcept;
    const PropertySpec *findExact(keel::StringRef canonical) const noexcept;
    const PropertySpec *findExactNoCase(keel::StringRef raw) const noexcept;
};

const ClassSchema &schemaFor(ClassId id) noexcept;
const ClassSchema *schemaByClassName(keel::StringRef className) noexcept;
const ClassSchema *schemaByTypeName(keel::StringRef typeName) noexcept;
const ClassSchema *schemaByDefaultPrefix(keel::StringRef prefix) noexcept;

// Case-insensitive ASCII comparison helpers.
[[nodiscard]] inline bool asciiEqualNoCase(keel::StringRef a, keel::StringRef b) noexcept
{
    return a.equals_ignore_ascii_case(b);
}
[[nodiscard]] inline bool asciiStartsWithNoCase(keel::StringRef s, keel::StringRef prefix) noexcept
{
    return s.starts_with_ignore_ascii_case(prefix);
}

// Validators / normalizers (throw numkit::Error with numkit:graphics:* ids on invalid input).
keel::String parseOnOff(const Value &v, keel::StringRef propName);
[[nodiscard]] Value parseColorSpec(const Value &v, bool allowNone, bool allowAuto,
                     keel::StringRef propName, keel::Allocator *mr = nullptr);
keel::String matchEnumChoice(const Value &v,
                             keel::ArrayRef<keel::StringRef> choices,
                             keel::StringRef propName);
[[nodiscard]] Value validatePropValue(const PropertySpec &spec, const Value &v, keel::Allocator *mr = nullptr);

// Exact R2025b factory default value for a property on `cls`.
[[nodiscard]] Value factoryDefaultValue(ClassId cls, keel::StringRef canonicalProp, keel::Allocator *mr = nullptr);

// Standard paper sizes (in inches, portrait [width, height]) for Figure.PaperType.
bool lookupPaperSizeInches(keel::StringRef paperType, keel::f64 &widthOut, keel::f64 &heightOut) noexcept;

// Default colormaps / alphamaps for Figure.
[[nodiscard]] Value makeDefaultParulaColormap(keel::Allocator *mr = nullptr);
[[nodiscard]] Value makeDefaultAlphamap(keel::Allocator *mr = nullptr);
[[nodiscard]] Value makeDefaultPointerShapeCData(keel::Allocator *mr = nullptr);

[[nodiscard]] bool isUiContainerClass(ClassId cls) noexcept;
[[nodiscard]] bool isUiComponentClass(ClassId cls) noexcept;

} // namespace numkit::gfx
