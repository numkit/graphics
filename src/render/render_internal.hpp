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

inline bool isDarkRgb(RenderRgb c) noexcept {
    const keel::f64 lum = 0.2126 * keel::as<keel::f64>(c.r) +
                          0.7152 * keel::as<keel::f64>(c.g) +
                          0.0722 * keel::as<keel::f64>(c.b);
    return lum < 128.0;
}

inline RenderRgb axisColFor(bool dark) noexcept {
    return dark ? RenderRgb(214u, 220u, 230u) : kAxisCol;
}

inline RenderRgb textColFor(bool dark) noexcept {
    return dark ? RenderRgb(232u, 236u, 242u) : kTextCol;
}

inline RenderRgb plotBoxBgFor(bool dark) noexcept {
    return dark ? RenderRgb(26u, 31u, 41u) : RenderRgb(255u, 255u, 255u);
}

inline RenderRgb legendBgFor(bool dark) noexcept {
    return dark ? RenderRgb(28u, 33u, 44u) : RenderRgb(255u, 255u, 255u);
}

inline RenderRgb adaptInkForSurface(RenderRgb c, bool dark) noexcept {
    if (!dark) return c;
    const keel::u8 hi = keel::max(keel::max(c.r, c.g), c.b);
    const keel::u8 lo = keel::min(keel::min(c.r, c.g), c.b);
    const keel::f64 lum = 0.2126 * keel::as<keel::f64>(c.r) +
                          0.7152 * keel::as<keel::f64>(c.g) +
                          0.0722 * keel::as<keel::f64>(c.b);
    if ((hi - lo) <= 18u && lum < 85.0) {
        return RenderRgb(232u, 236u, 242u);
    }
    return c;
}

inline RenderRgb blendRgb(RenderRgb fg, RenderRgb bg, keel::f64 alpha) noexcept {
    const keel::f64 a = keel::clamp(alpha, 0.0, 1.0);
    const keel::f64 inv = 1.0 - a;
    auto mix = [a, inv](keel::u8 f, keel::u8 b) noexcept -> keel::u8 {
        const keel::i64 v = keel::round_i64(keel::as<keel::f64>(f) * a + keel::as<keel::f64>(b) * inv);
        return keel::as<keel::u8>(keel::clamp<keel::i64>(v, 0, 255));
    };
    return RenderRgb(mix(fg.r, bg.r), mix(fg.g, bg.g), mix(fg.b, bg.b));
}

inline keel::f64 resolveMajorGridAlphaF(keel::f64 rawAlpha, bool dark) noexcept {
    const keel::f64 norm = keel::clamp(rawAlpha, 0.04, 0.65) / 0.65;
    const keel::f64 a = keel::sqrt(norm) * (dark ? 0.56 : 0.62) + (dark ? 0.08 : 0.06);
    return keel::clamp(a, 0.10, 0.72);
}

inline RenderRgb majorGridColFor(const RenderAxes &ax, bool dark) noexcept {
    if (!dark && !ax.hasCustomGridStyle) return kGridCol;
    const RenderRgb fg = dark ? RenderRgb(215u, 222u, 234u) : RenderRgb(38u, 38u, 38u);
    return blendRgb(fg, plotBoxBgFor(dark), resolveMajorGridAlphaF(ax.gridAlpha, dark));
}

inline RenderRgb minorGridColFor(const RenderAxes &ax, bool dark) noexcept {
    if (!dark && !ax.hasCustomGridStyle) return kMinorGridCol;
    const RenderRgb fg = dark ? RenderRgb(215u, 222u, 234u) : RenderRgb(38u, 38u, 38u);
    const keel::f64 a = keel::clamp(resolveMajorGridAlphaF(ax.gridAlpha, dark) * 0.58, 0.06, 0.45);
    return blendRgb(fg, plotBoxBgFor(dark), a);
}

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
        || (ds.kind == RenderChartKind::Plot3 && !ds.z.empty());
}

inline bool is3dDataset(const RenderAxes &ax, const RenderDataset &ds) noexcept
{
    if (is2dFlatSurface(ax, ds))
        return false;
    return is3dDataset(ds);
}

inline char canonicalMarkerGlyph(keel::StringRef k) noexcept
{
    if (k.empty()) return 'o';
    if (k == "s" || k == "square")    return 's';
    if (k == "d" || k == "diamond")   return 'd';
    if (k == "p" || k == "pentagram") return 'p';
    if (k == "h" || k == "hexagram")  return 'h';
    const char c = k[0];
    if (c == 'o' || c == '+' || c == 'x' || c == '*' || c == '.'
        || c == '^' || c == 'v' || c == '>' || c == '<')
        return c;
    return 'o';
}

/// Generates screen-space polygon vertices (y-down) for polygonal markers
/// ('s', 'd', '^', 'v', '>', '<', 'p', 'h'). Returns vertex count (0 if non-polygon).
inline keel::i32 buildMarkerPolygon(char glyph, keel::f64 cx, keel::f64 cy, keel::f64 r,
                                    keel::f64 outX[12], keel::f64 outY[12]) noexcept
{
    switch (glyph) {
    case 's': {
        const keel::f64 s = r * 0.92;
        outX[0] = cx - s; outY[0] = cy - s;
        outX[1] = cx + s; outY[1] = cy - s;
        outX[2] = cx + s; outY[2] = cy + s;
        outX[3] = cx - s; outY[3] = cy + s;
        return 4;
    }
    case 'd': {
        const keel::f64 rx = r * 0.85, ry = r * 1.15;
        outX[0] = cx;      outY[0] = cy - ry;
        outX[1] = cx + rx; outY[1] = cy;
        outX[2] = cx;      outY[2] = cy + ry;
        outX[3] = cx - rx; outY[3] = cy;
        return 4;
    }
    case '^': {
        const keel::f64 w = r * 1.05, top = r * 1.05, bot = r * 0.72;
        outX[0] = cx;     outY[0] = cy - top;
        outX[1] = cx + w; outY[1] = cy + bot;
        outX[2] = cx - w; outY[2] = cy + bot;
        return 3;
    }
    case 'v': {
        const keel::f64 w = r * 1.05, top = r * 0.72, bot = r * 1.05;
        outX[0] = cx - w; outY[0] = cy - top;
        outX[1] = cx + w; outY[1] = cy - top;
        outX[2] = cx;     outY[2] = cy + bot;
        return 3;
    }
    case '>': {
        const keel::f64 h = r * 1.05, tip = r * 1.05, back = r * 0.72;
        outX[0] = cx - back; outY[0] = cy - h;
        outX[1] = cx + tip;  outY[1] = cy;
        outX[2] = cx - back; outY[2] = cy + h;
        return 3;
    }
    case '<': {
        const keel::f64 h = r * 1.05, tip = r * 1.05, back = r * 0.72;
        outX[0] = cx + back; outY[0] = cy - h;
        outX[1] = cx + back; outY[1] = cy + h;
        outX[2] = cx - tip;  outY[2] = cy;
        return 3;
    }
    case 'p': {
        const keel::f64 rOut = r * 1.15, rIn = r * 0.48;
        for (keel::i32 i = 0; i < 10; ++i) {
            const keel::f64 ang = -keel::kPi * 0.5 + keel::as<keel::f64>(i) * (keel::kPi / 5.0);
            const keel::f64 rad = (i % 2 == 0) ? rOut : rIn;
            outX[i] = cx + rad * keel::cos(ang);
            outY[i] = cy + rad * keel::sin(ang);
        }
        return 10;
    }
    case 'h': {
        const keel::f64 rOut = r * 1.15, rIn = r * 0.62;
        for (keel::i32 i = 0; i < 12; ++i) {
            const keel::f64 ang = -keel::kPi * 0.5 + keel::as<keel::f64>(i) * (keel::kPi / 6.0);
            const keel::f64 rad = (i % 2 == 0) ? rOut : rIn;
            outX[i] = cx + rad * keel::cos(ang);
            outY[i] = cy + rad * keel::sin(ang);
        }
        return 12;
    }
    default:
        return 0;
    }
}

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
void render2dSeries(const RenderAxes &ax, const PlotTransform &tf, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);
void renderPolarAxes(const RenderAxes &ax, const Rect &plot, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);
void render3dContent(const RenderAxes &ax, const Rect &plot, keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out, bool darkSurface = false);

// ── Top-level display-list entry point ───────────────────────────────
keel::Array<Cmd> buildFigureDisplayList(const FigureState &fig, keel::i32 W, keel::i32 H);

} // namespace numkit::figrender::detail
