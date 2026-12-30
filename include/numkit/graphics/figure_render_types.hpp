/// @file figure_render_types.hpp
/// @ingroup group_graphics
///
/// Fundamental render-state value types (colors, styles, and typed series
/// datasets) projected from GraphicsScene for figure rendering and export.
#pragma once

#include <keel/array.h>
#include <keel/core.h>
#include <keel/string.h>

namespace numkit {

/// @addtogroup group_graphics
/// @{

struct RenderRgb {
    keel::u8 r = 0u;
    keel::u8 g = 0u;
    keel::u8 b = 0u;

    constexpr RenderRgb() noexcept = default;
    constexpr RenderRgb(keel::u8 rr, keel::u8 gg, keel::u8 bb) noexcept
        : r(rr), g(gg), b(bb) {}
};

enum class RenderChartKind : keel::u8 {
    Line = 0,
    Stairs,
    Stem,
    Scatter,
    Bar,
    Histogram,
    Area,
    ErrorBar,
    Quiver,
    Polygon,
    Surface,
    Mesh,
    Waterfall,
    Plot3,
    Contour,
    ImageIndexed,
    ImageRgb,
    Text,
};

enum class RenderLineStyle : keel::u8 {
    Solid = 0,
    Dashed,
    Dotted,
    DashDot,
    None,
};

enum class RenderHAlign : keel::u8 {
    Left = 0,
    Center,
    Right,
};

enum class RenderVAlign : keel::u8 {
    Top = 0,
    Cap,
    Middle,
    Baseline,
    Bottom,
};

struct RenderFontStyle {
    keel::String family;
    keel::f64 sizePt = 0.0; // <= 0 => inherit axes default
    bool bold = false;
    bool italic = false;
    bool hasCustom = false;
};

struct RenderDataset {
    RenderChartKind kind = RenderChartKind::Line;
    bool visible = true;
    bool handleVisible = true;
    bool rightYAxis = false;

    keel::String label;   // DisplayName (chart) or String (Text)

    // Typed numeric coordinate buffers (1-D vectors, or row-major zRows x zCols grid for z)
    keel::Array<keel::f64> x;
    keel::Array<keel::f64> y;
    keel::Array<keel::f64> z;
    keel::usize zRows = 0;
    keel::usize zCols = 0;
    keel::usize xRows = 0;
    keel::usize xCols = 0;
    keel::usize yRows = 0;
    keel::usize yCols = 0;

    // Optional chart-specific auxiliary numeric vectors
    keel::Array<keel::f64> u;       // Quiver UData
    keel::Array<keel::f64> v;       // Quiver VData
    keel::Array<keel::f64> w;       // Quiver3 WData
    keel::Array<keel::f64> eNeg;    // ErrorBar YNegativeDelta
    keel::Array<keel::f64> ePos;    // ErrorBar YPositiveDelta
    keel::Array<keel::f64> sizes;   // Scatter SizeData
    keel::Array<keel::f64> cdata;   // Scatter per-point scalar or N*3 RGB CData
    keel::usize cdataCols = 1;      // 1 = scalar colormap values, 3 = direct RGB [0..1]
    keel::Array<keel::f64> levels;  // Contour LevelList
    bool contourAtZMin = false;     // surfc/meshc floor contour projection

    // Typed line & marker style
    RenderRgb color{0x00, 0x72, 0xbd};
    bool hasColor = false;
    RenderLineStyle lineStyle = RenderLineStyle::Solid;
    keel::f64 lineWidth = 0.0;      // points (0 => default)

    keel::String marker;            // "", "o", "+", "*", ".", "x", "s", "d", ...
    keel::f64 markerSize = 0.0;     // points (0 => default)
    RenderRgb markerFaceColor{0, 0, 0};
    bool hasMarkerFaceColor = false;
    bool markerFaceAuto = false;
    bool markerFaceFlat = false;
    RenderRgb markerEdgeColor{0, 0, 0};
    bool hasMarkerEdgeColor = false;
    bool markerEdgeFlat = false;
    bool markerEdgeNone = false;

    // Bar / Histogram / Patch / Area / Contour / Quiver / Surface styling
    RenderRgb faceColor{0x00, 0x72, 0xbd};
    bool hasFaceColor = false;
    bool faceNone = false;
    bool faceFlat = false;
    bool faceInterp = false;
    bool isConstantLine = false;
    bool constantLineY = false;
    bool hasLabelColor = false;
    RenderRgb labelColor{0x21, 0x21, 0x21};
    keel::String constantLineLabel;
    RenderRgb edgeColor{0xd9, 0xd9, 0xd9};
    bool hasEdgeColor = false;
    bool edgeNone = false;
    bool edgeFlat = false;
    keel::f64 faceAlpha = 1.0;
    keel::f64 binWidth = 0.0;
    keel::f64 barWidth = 0.8;
    keel::f64 baseValue = 0.0;
    bool barStacked = false;
    bool barHorizontal = false;
    bool contourFilled = false;
    bool quiverAutoScale = true;
    keel::f64 quiverAutoScaleFactor = 0.9;
    bool faceLightingNone = false;
    bool faceLightingGouraud = false;
    keel::f64 ambientStrength = 0.3;
    keel::f64 diffuseStrength = 0.6;
    keel::f64 specularStrength = 0.9;
    keel::f64 specularExponent = 10.0;

    // Text annotation properties (kind == RenderChartKind::Text)
    keel::f64 fontSize = 10.0;
    keel::String fontName;
    bool fontBold = false;
    bool fontItalic = false;
    RenderHAlign halign = RenderHAlign::Left;
    RenderVAlign valign = RenderVAlign::Middle;
    keel::f64 textMargin = 3.0;
    keel::f64 textRotation = 0.0;
    bool textClip = false;
    bool texInterpreter = true;

    // Raster image data (ImageIndexed: col-major 0..254, 255=NaN; ImageRgb: row-major RGBA)
    keel::Array<keel::u8> imagePixels;
    keel::usize imageRows = 0;
    keel::usize imageCols = 0;
    keel::f64 cmin = 0.0;
    keel::f64 cmax = 1.0;
};

/// @}

} // namespace numkit
