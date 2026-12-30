/// @file figure_render_state.hpp
/// @ingroup group_graphics
///
/// Strongly-typed ephemeral render-state DTOs projected directly from
/// GraphicsScene for software figure export (SVG / EPS / PDF / RGB raster).
#pragma once

#include <keel/array.h>
#include <keel/core.h>
#include <keel/string.h>
#include <numkit/graphics/figure_render_types.hpp>

namespace numkit {

/// @addtogroup group_graphics
/// @{

struct RenderLight {
    keel::f64 dir[3] = {0.0, 0.0, 1.0};
    keel::f64 color[3] = {1.0, 1.0, 1.0};
    bool infinite = true;
};

struct RenderAxes {
    keel::Array<RenderDataset> datasets;

    // Normalized inner plot rectangle [left, bottom, width, height] in [0, 1]
    bool hasPosition = false;
    keel::f64 posLeft = 0.13;
    keel::f64 posBottom = 0.11;
    keel::f64 posWidth = 0.775;
    keel::f64 posHeight = 0.815;

    bool polar = false;
    bool axisVisible = true;
    bool boxOn = false;
    bool gridMajor = false;
    bool gridMinor = false;
    bool xGrid = false;
    bool yGrid = false;
    bool zGrid = false;
    bool xMinorGrid = false;
    bool yMinorGrid = false;
    bool zMinorGrid = false;
    bool thetaGrid = true;
    bool rGrid = true;
    bool rReverse = false;
    bool hasCustomGridStyle = false;
    RenderLineStyle gridLineStyle = RenderLineStyle::Solid;
    RenderLineStyle minorGridLineStyle = RenderLineStyle::Dotted;
    keel::f64 gridAlpha = 0.15;

    keel::String title;
    keel::String subtitle;
    keel::String xlabel;
    keel::String ylabel;
    keel::String ylabel2;
    keel::String zlabel;

    // Typed explicit/scene limits
    bool hasXLim = false;  keel::f64 xLo = 0.0, xHi = 1.0;
    bool hasYLim = false;  keel::f64 yLo = 0.0, yHi = 1.0;
    bool hasY2Lim = false; keel::f64 y2Lo = 0.0, y2Hi = 1.0;
    bool hasZLim = false;  keel::f64 zLo = 0.0, zHi = 1.0;
    bool hasRLim = false;  keel::f64 rLo = 0.0, rHi = 1.0;
    bool hasCLim = false;  keel::f64 cLo = 0.0, cHi = 1.0;

    // Typed ticks & labels (empty => auto-generated)
    keel::Array<keel::f64> xTicks;
    keel::Array<keel::f64> yTicks;
    keel::Array<keel::f64> zTicks;
    keel::Array<keel::f64> rTicks;
    keel::Array<keel::f64> thetaTicks;
    keel::Array<keel::String> xTickLabels;
    keel::Array<keel::String> yTickLabels;
    keel::Array<keel::String> zTickLabels;
    keel::Array<keel::String> thetaTickLabels;
    keel::String xTickFormat;
    keel::String yTickFormat;
    keel::f64 xTickRotation = 0.0;
    keel::f64 yTickRotation = 0.0;

    // Axis scale, direction, aspect ratio, dual Y
    bool xLog = false, yLog = false, y2Log = false;
    bool xReverse = false, yReverse = false;
    bool clippingOn = true;
    bool hasDataAspectRatio = false;
    keel::f64 dataAspectX = 1.0, dataAspectY = 1.0, dataAspectZ = 1.0;
    bool dataAspectExpandLimits = false;
    bool hasPlotBoxAspectRatio = false;
    keel::f64 plotBoxAspectX = 1.0, plotBoxAspectY = 1.0;
    bool yyEnabled = false;
    bool hasYLeftColor = false;
    RenderRgb yLeftColor{0x26, 0x26, 0x26};
    bool hasYRightColor = false;
    RenderRgb yRightColor{0x26, 0x26, 0x26};

    // Polar configuration
    bool thetaClockwise = false;
    keel::String thetaZeroLocation; // "right", "top", "left", "bottom"
    bool hasRAxisLocation = false;
    keel::f64 rAxisLocationDeg = 80.0;

    // 3-D camera view, scene lights & colormap / colorbar
    keel::f64 viewAz = -37.5, viewEl = 30.0;
    bool hasExplicitCamera = false;
    bool perspective = false;
    keel::f64 camPos[3] = {0.0, 0.0, 1.0};
    keel::f64 camTarget[3] = {0.0, 0.0, 0.0};
    keel::f64 camUp[3] = {0.0, 1.0, 0.0};
    keel::f64 camViewAngle = 6.6086;
    keel::Array<RenderLight> lights;
    keel::String colormapName;
    keel::Array<RenderRgb> customColormap;
    keel::String colorbarLocation;
    keel::String colorbarLabel;
    keel::Array<keel::f64> colorbarTicks;
    keel::Array<keel::String> colorbarTickLabels;
    keel::String colorbarTickDirection; // "in" (default), "out", "both", "none"
    keel::f64 colorbarLabelRotation = 90.0;
    bool hasColorbarLabelRotation = false;

    // Typography & axis line width
    keel::f64 fontSize = 10.0;
    bool fontBold = false;
    bool fontItalic = false;
    keel::String fontName;
    keel::f64 titleFontSizeMultiplier = 1.1;
    keel::f64 labelFontSizeMultiplier = 1.1;
    bool titleFontBold = true;
    bool subtitleFontBold = false;
    RenderFontStyle titleFont;
    RenderFontStyle subtitleFont;
    RenderFontStyle xlabelFont;
    RenderFontStyle ylabelFont;
    RenderFontStyle ylabel2Font;
    RenderFontStyle zlabelFont;
    RenderFontStyle legendFont;
    RenderFontStyle colorbarFont;
    RenderFontStyle colorbarLabelFont;
    keel::f64 lineWidth = 0.5;

    // Legend
    keel::Array<keel::String> legendLabels;
    keel::String legendLocation;
    bool legendBoxOn = true;
    bool legendVisible = false;
};

struct RenderAnnotation {
    keel::String type;   // "line", "arrow", "textarrow", "rectangle", "textbox", "ellipse"
    keel::f64 x1 = 0.0, y1 = 0.0, x2 = 0.0, y2 = 0.0;
    keel::f64 lineWidth = 0.5;
    keel::String text;
    RenderRgb color{33, 33, 33};
    RenderRgb faceColor{255, 255, 255};
    bool hasFaceColor = false;
    bool hasEdge = true;
    RenderHAlign halign = RenderHAlign::Left;
    RenderVAlign valign = RenderVAlign::Middle;
    keel::f64 fontSize = 10.0;
    keel::String fontName;
    bool fontBold = false;
    bool fontItalic = false;
};

struct FigureState {
    keel::i32 id = 1;
    keel::f64 figWidth = 560.0;
    keel::f64 figHeight = 420.0;
    RenderRgb bgColor{255, 255, 255};
    keel::String superTitle;
    keel::f64 superTitleFontSize = 14.0;
    bool superTitleBold = false;
    bool superTitleItalic = false;
    keel::String superTitleFontName;
    bool superTitleFromTiled = false;
    keel::Array<RenderAxes> axes;
    keel::Array<RenderAnnotation> annotations;
};

/// @}

} // namespace numkit
