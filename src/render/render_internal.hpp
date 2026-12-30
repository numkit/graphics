/// @file render_internal.hpp
/// Internal display-list and helper declarations shared across the figure renderer modules.
#pragma once

#include <keel/array.h>
#include <keel/core.h>
#include <keel/font.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/ref.h>
#include <keel/static_array.h>
#include <keel/string.h>
#include <numkit/graphics/figure_render.hpp>
#include "common/layout_metrics.hpp"

namespace numkit::figrender::detail {

inline constexpr RenderRgb kAxisCol(0x26, 0x26, 0x26);
inline constexpr RenderRgb kGridCol(0xde, 0xde, 0xde);
inline constexpr RenderRgb kMinorGridCol(0xd4, 0xd4, 0xd4);
inline constexpr RenderRgb kTextCol(0x18, 0x18, 0x18);

bool isDarkRgb(RenderRgb c) noexcept;
RenderRgb axisColFor(bool dark) noexcept;
RenderRgb textColFor(bool dark) noexcept;
RenderRgb plotBoxBgFor(bool dark) noexcept;
RenderRgb legendBgFor(bool dark) noexcept;
RenderRgb adaptInkForSurface(RenderRgb c, bool dark) noexcept;
RenderRgb blendRgb(RenderRgb fg, RenderRgb bg, keel::f64 alpha) noexcept;
keel::f64 resolveMajorGridAlphaF(keel::f64 rawAlpha, bool dark) noexcept;
RenderRgb majorGridColFor(const RenderAxes &ax, bool dark) noexcept;
RenderRgb minorGridColFor(const RenderAxes &ax, bool dark) noexcept;

struct Rect {
    keel::f64 x0 = 0.0;
    keel::f64 y0 = 0.0;
    keel::f64 x1 = 0.0;
    keel::f64 y1 = 0.0;
};

struct AxisRange {
    keel::f64 lo = 0.0;
    keel::f64 hi = 1.0;
    bool log = false;

    keel::f64 map(keel::f64 v, keel::f64 p0, keel::f64 p1) const noexcept
    {
        keel::f64 t = 0.0;
        if (log) {
            const keel::f64 a = keel::log10(lo);
            const keel::f64 b = keel::log10(hi);
            t = (keel::log10(v) - a) / (b - a);
        } else {
            t = (v - lo) / (hi - lo);
        }
        return p0 + t * (p1 - p0);
    }
};

struct PlotTransform {
    Rect plot;
    AxisRange xr;
    AxisRange yr;
    AxisRange yr2;
    keel::f64 px0 = 0.0, px1 = 0.0;
    keel::f64 py0 = 0.0, py1 = 0.0;

    keel::f64 X(keel::f64 v) const noexcept { return xr.map(v, px0, px1); }
    keel::f64 Y(keel::f64 v) const noexcept { return yr.map(v, py0, py1); }
    keel::f64 Y2(keel::f64 v) const noexcept { return yr2.map(v, py0, py1); }
    keel::f64 Ys(keel::f64 v, bool rightY) const noexcept { return rightY ? Y2(v) : Y(v); }
    const AxisRange &yRange(bool rightY) const noexcept { return rightY ? yr2 : yr; }
    bool markerInPlot(keel::f64 mx, keel::f64 my) const noexcept
    {
        return mx >= plot.x0 - 2.0 && mx <= plot.x1 + 2.0
            && my >= plot.y0 - 2.0 && my <= plot.y1 + 2.0;
    }
};

enum class TextVAlign : keel::u8 {
    Baseline = 0,
    Top,
    Middle,
};

struct Cmd {
    enum class Kind : keel::u8 { Line = 0, Poly, Text, Mark, Image };
    Kind kind = Kind::Line;

    keel::Array<keel::f64> xs;
    keel::Array<keel::f64> ys;
    RenderRgb color{};
    RenderRgb fillColor{};
    keel::f64 width = 1.0;          // stroke width or marker diameter (px)
    keel::f64 strokeWidth = 1.4;    // marker outline width (px)
    bool fill = false;              // Poly: filled; Mark: filled face
    bool noEdge = false;            // Mark: MarkerEdgeColor == 'none'
    RenderLineStyle lineStyle = RenderLineStyle::Solid;

    keel::String text;              // Text UTF-8 payload, or Mark glyph selector
    keel::f64 fontSize = 12.0;      // Text size (px)
    keel::f64 x = 0.0;              // Text baseline anchor / Mark center
    keel::f64 y = 0.0;
    bool rot90 = false;             // Text rotated 90 deg CCW
    keel::f64 rotDeg = 0.0;         // General text rotation in degrees CCW (0 = horizontal)
    bool bold = false;
    bool italic = false;
    keel::String fontFamily;

    // Image payload (indexed column-major 0..254 + 255=NaN, or direct row-major RGBA)
    keel::Array<keel::u8> img;
    keel::i32 imgW = 0;
    keel::i32 imgH = 0;
    keel::f64 qLo = 0.0;
    keel::f64 qHi = 1.0;
    keel::f64 climLo = 0.0;
    keel::f64 climHi = 1.0;
    keel::String cmap;
    keel::Array<RenderRgb> customCmap;
    bool rgbDirect = false;
    bool hasAlpha = false;
};

inline bool isTopDown2dView(const RenderAxes &ax) noexcept
{
    if (ax.hasExplicitCamera)
        return false;
    const keel::f64 az = keel::fmod(keel::abs(ax.viewAz), 360.0);
    return (az < 1e-3 || az > 360.0 - 1e-3) && keel::abs(keel::abs(ax.viewEl) - 90.0) < 1e-3;
}

inline bool is2dFlatSurface(const RenderAxes &ax, const RenderDataset &ds) noexcept
{
    return ds.kind == RenderChartKind::Surface && isTopDown2dView(ax);
}

inline bool is3dDataset(const RenderDataset &ds) noexcept
{
    return ds.kind == RenderChartKind::Surface
        || ds.kind == RenderChartKind::Mesh
        || ds.kind == RenderChartKind::Waterfall
        || ds.contourAtZMin
        || (ds.kind == RenderChartKind::Plot3 && !ds.z.empty())
        || (ds.kind == RenderChartKind::Scatter && !ds.z.empty())
        || (ds.kind == RenderChartKind::Stem && !ds.z.empty())
        || (ds.kind == RenderChartKind::Quiver && !ds.z.empty())
        || (ds.kind == RenderChartKind::Polygon && !ds.z.empty());
}

inline bool is3dDataset(const RenderAxes &ax, const RenderDataset &ds) noexcept
{
    if (is2dFlatSurface(ax, ds))
        return false;
    if (ds.kind == RenderChartKind::Contour && !isTopDown2dView(ax))
        return true;
    return is3dDataset(ds);
}

/// Renders 3D front rulers, ticks, and axis labels when `ax.axisVisible` is true.
void render3dFrontChrome(
    const RenderAxes &ax,
    keel::f64 xlo3, keel::f64 xhi3,
    keel::f64 ylo3, keel::f64 yhi3,
    keel::f64 zlo3, keel::f64 zhi3,
    keel::i32 backX, keel::i32 backY, keel::i32 backZ,
    keel::i32 zCornerX, keel::i32 zCornerY,
    keel::ArrayRef<keel::f64> tx,
    keel::ArrayRef<keel::f64> ty,
    keel::ArrayRef<keel::f64> tz,
    const keel::Function<void(keel::f64, keel::f64, keel::f64, keel::f64 &, keel::f64 &)> &projPx,
    keel::f64 uiScale, keel::f64 ptToPx, bool darkSurface,
    keel::Array<Cmd> &out
);

char canonicalMarkerGlyph(keel::StringRef k) noexcept;

/// Generates screen-space polygon vertices (y-down) for polygonal markers
/// ('s', 'd', '^', 'v', '>', '<', 'p', 'h'). Returns vertex count (0 if non-polygon).
keel::i32 buildMarkerPolygon(char glyph, keel::f64 cx, keel::f64 cy, keel::f64 r,
                             keel::f64 outX[12], keel::f64 outY[12]) noexcept;

/// Computes auto-scale multiplier for a Quiver dataset (1.0 if disabled).
keel::f64 computeQuiverScale(const RenderDataset &ds);

// ── Palette helpers (render_palette.cpp) ─────────────────────────────
const keel::StaticArray<RenderRgb, 8> &seriesPalette() noexcept;
RenderRgb sampleColormap(keel::f64 t, keel::StringRef cmapName,
                         keel::ArrayRef<RenderRgb> customCmap) noexcept;
keel::Array<keel::u8> imageCmdRgb(const Cmd &c);

// ── Typography & TeX helpers (render_text.cpp) ───────────────────────
const keel::font::FontFace *getPlotFontFace(keel::StringRef family, bool bold, bool italic,
                                            bool &syntheticBold, bool &syntheticItalic);
const keel::u8 *font5x7(char c) noexcept;

// ── Display-list primitives (render_primitives.cpp) ──────────────────
void addLine(keel::Array<Cmd> &out, keel::ArrayRef<keel::f64> xs,
             keel::ArrayRef<keel::f64> ys, RenderRgb c, keel::f64 w,
             RenderLineStyle ls = RenderLineStyle::Solid);
template <keel::usize N>
inline void addLine(keel::Array<Cmd> &out, const keel::f64 (&xs)[N],
                    const keel::f64 (&ys)[N], RenderRgb c, keel::f64 w,
                    RenderLineStyle ls = RenderLineStyle::Solid)
{
    addLine(out, keel::ArrayRef<keel::f64>(xs, N),
            keel::ArrayRef<keel::f64>(ys, N), c, w, ls);
}
inline void addSeg(keel::Array<Cmd> &out, keel::f64 x0, keel::f64 y0,
                   keel::f64 x1, keel::f64 y1, RenderRgb c, keel::f64 w,
                   RenderLineStyle ls = RenderLineStyle::Solid)
{
    const keel::f64 xs[2] = {x0, x1};
    const keel::f64 ys[2] = {y0, y1};
    addLine(out, xs, ys, c, w, ls);
}
inline void addRectLine(keel::Array<Cmd> &out, keel::f64 x0, keel::f64 y0,
                        keel::f64 x1, keel::f64 y1, RenderRgb c, keel::f64 w,
                        RenderLineStyle ls = RenderLineStyle::Solid)
{
    const keel::f64 xs[5] = {x0, x1, x1, x0, x0};
    const keel::f64 ys[5] = {y0, y0, y1, y1, y0};
    addLine(out, xs, ys, c, w, ls);
}
void addClippedLine(keel::Array<Cmd> &out, keel::ArrayRef<keel::f64> xs,
                    keel::ArrayRef<keel::f64> ys, const Rect &clip, RenderRgb c,
                    keel::f64 w, RenderLineStyle ls);
void addClippedSeg(keel::Array<Cmd> &out, keel::f64 x0, keel::f64 y0,
                   keel::f64 x1, keel::f64 y1, const Rect &clip, RenderRgb c,
                   keel::f64 w, RenderLineStyle ls = RenderLineStyle::Solid);
void addPoly(keel::Array<Cmd> &out, keel::ArrayRef<keel::f64> xs,
             keel::ArrayRef<keel::f64> ys, RenderRgb c, bool fill);
template <keel::usize N>
inline void addPoly(keel::Array<Cmd> &out, const keel::f64 (&xs)[N],
                    const keel::f64 (&ys)[N], RenderRgb c, bool fill)
{
    addPoly(out, keel::ArrayRef<keel::f64>(xs, N),
            keel::ArrayRef<keel::f64>(ys, N), c, fill);
}
inline void addRectPoly(keel::Array<Cmd> &out, keel::f64 x0, keel::f64 y0,
                        keel::f64 x1, keel::f64 y1, RenderRgb c, bool fill)
{
    const keel::f64 xs[4] = {x0, x1, x1, x0};
    const keel::f64 ys[4] = {y0, y0, y1, y1};
    addPoly(out, xs, ys, c, fill);
}
void addMarker(keel::Array<Cmd> &out, keel::f64 x, keel::f64 y, keel::f64 size, RenderRgb edgeColor,
               keel::StringRef kind, bool hasFill = false, RenderRgb fillColor = RenderRgb(0, 0, 0),
               bool noEdge = false, keel::f64 strokeW = 1.4);
keel::f64 addAlignedText(keel::Array<Cmd> &out, keel::StringRef rawText, keel::f64 anchorX, keel::f64 anchorY,
                         keel::f64 fontSizePx, RenderRgb color, RenderHAlign halign = RenderHAlign::Left,
                         TextVAlign valign = TextVAlign::Baseline, bool rot90 = false, bool bold = false,
                         keel::StringRef family = "", bool italic = false);
void renderTextDatasetAtScreenPt(const RenderAxes &ax, const RenderDataset &ds, keel::f64 anchorX,
                                 keel::f64 anchorY, const Rect &clipPlot, keel::f64 ptToPx, keel::Array<Cmd> &out);
void renderTextDataset(const RenderAxes &ax, const RenderDataset &ds, const PlotTransform &tf, keel::f64 ptToPx, keel::Array<Cmd> &out);
void renderTitleAndSubtitle(const RenderAxes &ax, const Rect &plot, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);
void renderLegend(const RenderAxes &ax, const Rect &plot, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);

// ── Ticks, contour, chrome, and annotation helpers ───────────────────
inline bool validPoint(const PlotTransform &tf, bool rightY, keel::f64 xv, keel::f64 yv) noexcept {
    if (!keel::is_finite(xv) || !keel::is_finite(yv)) return false;
    if (tf.xr.log && !(xv > 0.0)) return false;
    return !(tf.yRange(rightY).log && !(yv > 0.0));
}
keel::String formatTickSpec(keel::StringRef fmt, keel::f64 v);
void dataRange(keel::ArrayRef<keel::f64> v, keel::f64 &lo, keel::f64 &hi) noexcept;
void imageEdges(keel::ArrayRef<keel::f64> v, keel::usize cells, keel::f64 &e0, keel::f64 &e1, keel::f64 &pad) noexcept;
keel::Array<keel::f64> minorTickPositions(const AxisRange &ar, keel::ArrayRef<keel::f64> major);
void renderContourDataset(const RenderAxes &ax, const RenderDataset &ds, const PlotTransform &tf, keel::f64 lw, keel::Array<Cmd> &out);
void renderColorbar(const RenderAxes &ax, const Rect &plot, keel::StringRef cbSide, keel::f64 rightXTickOverhangPx, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);
void renderAxesGrid(const RenderAxes &ax, const PlotTransform &tf, keel::ArrayRef<keel::f64> tx, keel::ArrayRef<keel::f64> ty, keel::f64 uiScale, keel::Array<Cmd> &out, bool darkSurface = false);
void renderAxesChrome(const RenderAxes &ax, const PlotTransform &tf, keel::ArrayRef<keel::f64> tx, keel::ArrayRef<keel::f64> ty, bool has3d, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);
void renderFigureAnnotations(const FigureState &fig, keel::i32 W, keel::i32 H, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out);

// ── Specialized renderers ────────────────────────────────────────────
void renderSurface2dDataset(const RenderAxes &ax, const RenderDataset &ds, const PlotTransform &tf, keel::f64 lw, keel::Array<Cmd> &out, bool darkSurface);
void render2dSeries(const RenderAxes &ax, const PlotTransform &tf, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);
void renderPolarAxes(const RenderAxes &ax, const Rect &plot, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);
void render3dContent(const RenderAxes &ax, const Rect &plot, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);

// ── Top-level display-list entry point ───────────────────────────────
keel::Array<Cmd> buildFigureDisplayList(const FigureState &fig, keel::i32 W, keel::i32 H);

} // namespace numkit::figrender::detail
