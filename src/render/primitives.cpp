// src/graphics/render/render_primitives.cpp
#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/math.h>
#include <keel/number.h>
#include <keel/utf8.h>
#include <keel/array.h>

namespace numkit::figrender::detail {

namespace {

bool clipSegmentToRect(keel::f64 &x0, keel::f64 &y0, keel::f64 &x1, keel::f64 &y1,
                       const Rect &r) noexcept
{
    if (!keel::is_finite(x0) || !keel::is_finite(y0)
        || !keel::is_finite(x1) || !keel::is_finite(y1))
        return false;
    const keel::f64 dx = x1 - x0;
    const keel::f64 dy = y1 - y0;
    keel::f64 t0 = 0.0, t1 = 1.0;
    auto clipTest = [&](keel::f64 p, keel::f64 q) -> bool {
        if (keel::abs(p) < 1e-12)
            return q >= 0.0;
        const keel::f64 u = q / p;
        if (p < 0.0) {
            if (u > t1) return false;
            if (u > t0) t0 = u;
        } else {
            if (u < t0) return false;
            if (u < t1) t1 = u;
        }
        return true;
    };
    if (!clipTest(-dx, x0 - r.x0)) return false;
    if (!clipTest( dx, r.x1 - x0)) return false;
    if (!clipTest(-dy, y0 - r.y0)) return false;
    if (!clipTest( dy, r.y1 - y0)) return false;
    const keel::f64 nx0 = x0 + t0 * dx, ny0 = y0 + t0 * dy;
    const keel::f64 nx1 = x0 + t1 * dx, ny1 = y0 + t1 * dy;
    x0 = nx0; y0 = ny0; x1 = nx1; y1 = ny1;
    return true;
}

} // namespace

void renderFigureAnnotations(const FigureState &fig, keel::i32 W, keel::i32 H,
                             keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out)
{
    for (const auto &an : fig.annotations) {
        const keel::f64 ax0 = an.x1 * keel::as<keel::f64>(W);
        const keel::f64 ay0 = (1.0 - an.y1) * keel::as<keel::f64>(H);
        const keel::f64 ax1 = an.x2 * keel::as<keel::f64>(W);
        const keel::f64 ay1 = (1.0 - an.y2) * keel::as<keel::f64>(H);
        const keel::f64 strokeW = keel::max(0.75, 0.75 * uiScale);

        if (an.type == "line" || an.type == "arrow" || an.type == "textarrow") {
            addSeg(out, ax0, ay0, ax1, ay1, an.color, strokeW);
            if (an.type != "line") {
                const keel::f64 dx = ax1 - ax0, dy = ay1 - ay0;
                const keel::f64 len = keel::hypot(dx, dy);
                if (len > 1e-9) {
                    const keel::f64 hl = keel::max(4.0 * uiScale, len * 0.12);
                    const keel::f64 ux = dx / len, uy = dy / len;
                    const keel::f64 c1 = keel::cos(0.45), s1 = keel::sin(0.45);
                    addSeg(out, ax1 - hl * (ux * c1 - uy * s1), ay1 - hl * (uy * c1 + ux * s1),
                           ax1, ay1, an.color, strokeW);
                    addSeg(out, ax1 - hl * (ux * c1 + uy * s1), ay1 - hl * (uy * c1 - ux * s1),
                           ax1, ay1, an.color, strokeW);
                }
            }
            if (an.type == "textarrow" && !an.text.empty()) {
                addAlignedText(out, an.text, ax0 - 6.0 * uiScale, ay0,
                               an.fontSize * ptToPx, an.color, RenderHAlign::Right, TextVAlign::Middle,
                               false, an.fontBold, an.fontName, an.fontItalic);
            }
        } else if (an.type == "rectangle" || an.type == "textbox") {
            const keel::f64 x0p = keel::min(ax0, ax1), x1p = keel::max(ax0, ax1);
            const keel::f64 y0p = keel::min(ay0, ay1), y1p = keel::max(ay0, ay1);
            if (an.hasFaceColor)
                addRectPoly(out, x0p, y0p, x1p, y1p, an.faceColor, true);
            addRectLine(out, x0p, y0p, x1p, y1p, an.color, strokeW);
            if (an.type == "textbox" && !an.text.empty()) {
                addAlignedText(out, an.text, x0p + 6.0 * uiScale, (y0p + y1p) * 0.5,
                               an.fontSize * ptToPx, kTextCol, RenderHAlign::Left, TextVAlign::Middle,
                               false, an.fontBold, an.fontName, an.fontItalic);
            }
        } else if (an.type == "ellipse") {
            const keel::f64 cx = (ax0 + ax1) * 0.5, cy = (ay0 + ay1) * 0.5;
            const keel::f64 rx = keel::abs(ax1 - ax0) * 0.5, ry = keel::abs(ay1 - ay0) * 0.5;
            keel::Array<keel::f64> ex, ey;
            ex.reserve(65); ey.reserve(65);
            for (keel::i32 k = 0; k <= 64; ++k) {
                const keel::f64 t = keel::kTau * keel::as<keel::f64>(k) / 64.0;
                ex.push_back(cx + rx * keel::cos(t));
                ey.push_back(cy + ry * keel::sin(t));
            }
            if (an.hasFaceColor) addPoly(out, ex, ey, an.faceColor, true);
            addLine(out, ex, ey, an.color, strokeW);
        }
    }
}

// ── Shared display-list primitives ───────────────────────────────────
void addLine(keel::Array<Cmd> &out, keel::ArrayRef<keel::f64> xs,
             keel::ArrayRef<keel::f64> ys, RenderRgb c, keel::f64 w,
             RenderLineStyle ls)
{
    const keel::usize n = keel::min(xs.size(), ys.size());
    if (n < 2 || ls == RenderLineStyle::None)
        return;
    for (keel::usize i = 0; i < n; ++i) {
        if (!keel::is_finite(xs[i]) || !keel::is_finite(ys[i]))
            return;
    }
    Cmd cmd;
    cmd.kind = Cmd::Kind::Line;
    cmd.xs.reserve(n);
    for (keel::usize i = 0; i < n; ++i) cmd.xs.push_back(xs[i]);
    cmd.ys.reserve(n);
    for (keel::usize i = 0; i < n; ++i) cmd.ys.push_back(ys[i]);
    cmd.color = c;
    cmd.width = w;
    cmd.lineStyle = ls;
    out.push_back(keel::move(cmd));
}

void addClippedLine(keel::Array<Cmd> &out, keel::ArrayRef<keel::f64> xs,
                    keel::ArrayRef<keel::f64> ys, const Rect &clip, RenderRgb c,
                    keel::f64 w, RenderLineStyle ls)
{
    if (xs.size() < 2 || ys.size() < 2 || ls == RenderLineStyle::None)
        return;
    const keel::usize n = keel::min(xs.size(), ys.size());
    keel::Array<keel::f64> runX, runY;
    auto flush = [&]() {
        if (runX.size() >= 2)
            addLine(out, runX, runY, c, w, ls);
        runX.clear();
        runY.clear();
    };
    for (keel::usize i = 0; i + 1 < n; ++i) {
        keel::f64 ax = xs[i], ay = ys[i];
        keel::f64 bx = xs[i + 1], by = ys[i + 1];
        if (!clipSegmentToRect(ax, ay, bx, by, clip)) {
            flush();
            continue;
        }
        if (runX.empty()) {
            runX.push_back(ax); runY.push_back(ay);
        } else if (keel::abs(runX.back() - ax) > 1e-4 || keel::abs(runY.back() - ay) > 1e-4) {
            flush();
            runX.push_back(ax); runY.push_back(ay);
        }
        runX.push_back(bx); runY.push_back(by);
    }
    flush();
}

void addClippedSeg(keel::Array<Cmd> &out, keel::f64 x0, keel::f64 y0,
                   keel::f64 x1, keel::f64 y1, const Rect &clip, RenderRgb c,
                   keel::f64 w, RenderLineStyle ls)
{
    if (ls == RenderLineStyle::None) return;
    if (!clipSegmentToRect(x0, y0, x1, y1, clip)) return;
    addSeg(out, x0, y0, x1, y1, c, w, ls);
}

void addPoly(keel::Array<Cmd> &out, keel::ArrayRef<keel::f64> xs,
             keel::ArrayRef<keel::f64> ys, RenderRgb c, bool fill)
{
    const keel::usize n = keel::min(xs.size(), ys.size());
    if (n < 2) return;
    for (keel::usize i = 0; i < n; ++i) {
        if (!keel::is_finite(xs[i]) || !keel::is_finite(ys[i]))
            return;
    }
    Cmd cmd;
    cmd.kind = Cmd::Kind::Poly;
    cmd.xs.reserve(n);
    for (keel::usize i = 0; i < n; ++i) cmd.xs.push_back(xs[i]);
    cmd.ys.reserve(n);
    for (keel::usize i = 0; i < n; ++i) cmd.ys.push_back(ys[i]);
    cmd.color = c;
    cmd.fill = fill;
    cmd.width = 1.0;
    out.push_back(keel::move(cmd));
}

void addMarker(keel::Array<Cmd> &out, keel::f64 x, keel::f64 y, keel::f64 size,
               RenderRgb edgeColor, keel::StringRef kind, bool hasFill,
               RenderRgb fillColor, bool noEdge, keel::f64 strokeW)
{
    if (!keel::is_finite(x) || !keel::is_finite(y) || !keel::is_finite(size))
        return;
    Cmd cmd;
    cmd.kind = Cmd::Kind::Mark;
    cmd.x = x; cmd.y = y;
    cmd.width = size;
    cmd.strokeWidth = strokeW;
    cmd.color = edgeColor;
    cmd.fillColor = fillColor;
    cmd.text = keel::String::from(kind);
    cmd.fill = hasFill;
    cmd.noEdge = noEdge;
    out.push_back(keel::move(cmd));
}


namespace {

struct TexRun {
    keel::String text;
    keel::i8 script = 0; // 0 = normal, +1 = superscript, -1 = subscript
};

keel::Array<TexRun> parseTexScriptRuns(keel::StringRef line)
{
    keel::Array<TexRun> runs;
    keel::String cur;
    auto flushCur = [&]() {
        if (!cur.empty()) {
            runs.push_back(TexRun{keel::move(cur), 0});
            cur = keel::String{};
        }
    };
    keel::usize i = 0;
    while (i < line.size()) {
        if (line[i] == '\\' && i + 1 < line.size()
            && (line[i + 1] == '^' || line[i + 1] == '_' || line[i + 1] == '{' || line[i + 1] == '}')) {
            cur.push_back(line[i + 1]);
            i += 2;
            continue;
        }
        if ((line[i] == '^' || line[i] == '_') && i + 1 < line.size()) {
            const keel::i8 sc = (line[i] == '^') ? 1 : -1;
            keel::String body;
            keel::usize next = i + 1;
            if (line[next] == '{') {
                ++next;
                keel::i32 depth = 1;
                const keel::usize start = next;
                while (next < line.size() && depth > 0) {
                    if (line[next] == '{') ++depth;
                    else if (line[next] == '}') --depth;
                    if (depth > 0) ++next;
                }
                body = keel::String::from(line.substr(start, next - start));
                if (next < line.size() && line[next] == '}') ++next;
            } else {
                const keel::usize start = next;
                keel::discard(keel::utf8_decode_next(line, next));
                body = keel::String::from(line.substr(start, next - start));
            }
            if (!body.empty()) {
                flushCur();
                runs.push_back(TexRun{keel::move(body), sc});
                i = next;
                continue;
            }
        }
        cur.push_back(line[i]);
        ++i;
    }
    flushCur();
    return runs;
}

} // anonymous namespace

keel::f64 addAlignedText(keel::Array<Cmd> &out, keel::StringRef rawText,
                         keel::f64 anchorX, keel::f64 anchorY,
                         keel::f64 fontSizePx, RenderRgb color,
                         RenderHAlign halign, TextVAlign valign,
                         bool rot90, bool bold, keel::StringRef family, bool italic)
{
    if (rawText.empty()) return 0.0;
    keel::String decoded = decodeTexToUtf8(rawText);
    if (decoded.empty()) return 0.0;

    // Split on '\n' to support multiline titles, labels, and text() annotations.
    keel::Array<keel::StringRef> lines;
    keel::usize pos = 0;
    while (pos <= decoded.size()) {
        const keel::usize nl = decoded.find('\n', pos);
        keel::StringRef seg = (nl == keel::kInvalidIndex)
                                  ? decoded.substr(pos)
                                  : decoded.substr(pos, nl - pos);
        if (!seg.empty() && seg.back() == '\r')
            seg = seg.substr(0, seg.size() - 1);
        lines.push_back(seg);
        if (nl == keel::kInvalidIndex)
            break;
        pos = nl + 1;
    }
    if (lines.empty())
        return 0.0;

    const keel::f64 capH = fontCapHeightPx(fontSizePx, bold, italic, family);
    const keel::f64 lineStep = fontSizePx * 1.32;
    const keel::f64 nLines = keel::as<keel::f64>(lines.size());
    keel::f64 maxTw = 0.0;

    // When Baseline-aligned, lift the block if the bottom line has a subscript
    // so the subscript descent does not intrude into the margin below.
    keel::f64 baselineSubLift = 0.0;
    if (valign == TextVAlign::Baseline) {
        const keel::Array<TexRun> lastRuns = parseTexScriptRuns(lines.back());
        for (const TexRun &r : lastRuns) {
            if (r.script < 0) {
                baselineSubLift = capH * 0.30;
                break;
            }
        }
    }

    for (keel::usize li = 0; li < lines.size(); ++li) {
        const keel::Array<TexRun> runs = parseTexScriptRuns(lines[li]);
        if (runs.empty())
            continue;

        keel::Array<keel::f64> runWidths;
        runWidths.reserve(runs.size());
        keel::f64 tw = 0.0;
        for (const TexRun &r : runs) {
            const keel::f64 rfs = (r.script != 0) ? (fontSizePx * 0.72) : fontSizePx;
            const keel::f64 rw = measureTextWidthPx(r.text, rfs, bold, italic, family);
            runWidths.push_back(rw);
            tw += rw;
        }
        if (tw > maxTw)
            maxTw = tw;

        keel::f64 lineOff = -baselineSubLift;
        if (lines.size() > 1) {
            const keel::f64 idxF = keel::as<keel::f64>(li);
            if (valign == TextVAlign::Baseline)
                lineOff += -(nLines - 1.0 - idxF) * lineStep;
            else if (valign == TextVAlign::Top)
                lineOff += idxF * lineStep;
            else
                lineOff += (idxF - 0.5 * (nLines - 1.0)) * lineStep;
        }

        keel::f64 x = anchorX, y = anchorY;
        if (!rot90) {
            if (halign == RenderHAlign::Center) x -= tw * 0.5;
            else if (halign == RenderHAlign::Right) x -= tw;
            if (valign == TextVAlign::Top) y += capH;
            else if (valign == TextVAlign::Middle) y += capH * 0.36;
            y += lineOff;

            keel::f64 pen = 0.0;
            for (keel::usize ri = 0; ri < runs.size(); ++ri) {
                const TexRun &r = runs[ri];
                const keel::f64 rfs = (r.script != 0) ? (fontSizePx * 0.72) : fontSizePx;
                const keel::f64 dy = (r.script > 0) ? (-capH * 0.44)
                                   : (r.script < 0) ? (capH * 0.28) : 0.0;
                Cmd cmd;
                cmd.kind = Cmd::Kind::Text;
                cmd.text = r.text.clone();
                cmd.x = x + pen;
                cmd.y = y + dy;
                cmd.fontSize = rfs;
                cmd.color = color;
                cmd.rot90 = false;
                cmd.rotDeg = 0.0;
                cmd.bold = bold;
                cmd.italic = italic;
                cmd.fontFamily = keel::String::from(family);
                out.push_back(keel::move(cmd));
                pen += runWidths[ri];
            }
        } else {
            if (halign == RenderHAlign::Center) y += tw * 0.5;
            else if (halign == RenderHAlign::Right) y += tw;
            x += lineOff;

            keel::f64 pen = 0.0;
            for (keel::usize ri = 0; ri < runs.size(); ++ri) {
                const TexRun &r = runs[ri];
                const keel::f64 rfs = (r.script != 0) ? (fontSizePx * 0.72) : fontSizePx;
                const keel::f64 dx = (r.script > 0) ? (-capH * 0.44)
                                   : (r.script < 0) ? (capH * 0.28) : 0.0;
                Cmd cmd;
                cmd.kind = Cmd::Kind::Text;
                cmd.text = r.text.clone();
                cmd.x = x + dx;
                cmd.y = y - pen;
                cmd.fontSize = rfs;
                cmd.color = color;
                cmd.rot90 = true;
                cmd.rotDeg = 90.0;
                cmd.bold = bold;
                cmd.italic = italic;
                cmd.fontFamily = keel::String::from(family);
                out.push_back(keel::move(cmd));
                pen += runWidths[ri];
            }
        }
    }
    return maxTw;
}

void renderTitleAndSubtitle(const RenderAxes &ax, const Rect &plot,
                            keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out)
{
    const keel::f64 baseFS = ax.fontSize > 0.0 ? ax.fontSize : 10.0;
    const keel::f64 titlePt = (ax.titleFont.hasCustom && ax.titleFont.sizePt > 0.0)
                                  ? ax.titleFont.sizePt
                                  : (baseFS * ax.titleFontSizeMultiplier);
    const keel::f64 subPt = (ax.subtitleFont.hasCustom && ax.subtitleFont.sizePt > 0.0)
                                ? ax.subtitleFont.sizePt
                                : (baseFS * ax.titleFontSizeMultiplier);
    const keel::f64 titleFS = titlePt * ptToPx;
    const keel::f64 subFS = subPt * ptToPx;
    const keel::StringRef titleFam = (ax.titleFont.hasCustom && !ax.titleFont.family.empty())
                                         ? ax.titleFont.family.as_ref() : ax.fontName.as_ref();
    const bool titleBold = ax.titleFont.hasCustom ? ax.titleFont.bold : ax.titleFontBold;
    const bool titleItalic = ax.titleFont.hasCustom ? ax.titleFont.italic : ax.fontItalic;
    const keel::StringRef subFam = (ax.subtitleFont.hasCustom && !ax.subtitleFont.family.empty())
                                       ? ax.subtitleFont.family.as_ref() : ax.fontName.as_ref();
    const bool subBold = ax.subtitleFont.hasCustom ? ax.subtitleFont.bold : ax.subtitleFontBold;
    const bool subItalic = ax.subtitleFont.hasCustom ? ax.subtitleFont.italic : ax.fontItalic;
    const keel::f64 cx = (plot.x0 + plot.x1) * 0.5;
    keel::f64 baseY = plot.y0 - gfx::layout::kAxisTitleGapPx * uiScale;

    if (!ax.subtitle.empty()) {
        addAlignedText(out, ax.subtitle, cx, baseY, subFS, kTextCol,
                       RenderHAlign::Center, TextVAlign::Baseline, false, subBold, subFam, subItalic);
        baseY -= fontCapHeightPx(subFS, subBold, subItalic, subFam) + 9.0 * uiScale;
    }
    if (!ax.title.empty()) {
        addAlignedText(out, ax.title, cx, baseY, titleFS, kTextCol,
                       RenderHAlign::Center, TextVAlign::Baseline, false, titleBold, titleFam, titleItalic);
    }
}

void renderLegend(const RenderAxes &ax, const Rect &plot,
                  keel::f64 uiScale, keel::f64 ptToPx, keel::Array<Cmd> &out)
{
    if (ax.legendLabels.empty() || !ax.legendVisible)
        return;

    const keel::f64 baseFS = ax.fontSize > 0.0 ? ax.fontSize : 10.0;
    const keel::f64 lgPt = (ax.legendFont.hasCustom && ax.legendFont.sizePt > 0.0)
                               ? ax.legendFont.sizePt : (baseFS * 0.9);
    const keel::StringRef lgFam = (ax.legendFont.hasCustom && !ax.legendFont.family.empty())
                                      ? ax.legendFont.family.as_ref() : ax.fontName.as_ref();
    const bool lgBold = ax.legendFont.hasCustom ? ax.legendFont.bold : false;
    const bool lgItalic = ax.legendFont.hasCustom ? ax.legendFont.italic : false;
    const keel::f64 lgFS = lgPt * ptToPx;
    const keel::f64 lgCapH = fontCapHeightPx(lgFS, lgBold, lgItalic, lgFam);
    const keel::f64 rowH = keel::max(lgCapH * 1.65, 14.0 * uiScale);
    const keel::f64 padX = 8.0 * uiScale, padY = 6.0 * uiScale;
    const keel::f64 swatchW = 28.0 * uiScale, gap = 7.0 * uiScale;

    keel::Array<keel::String> decodedLabels;
    decodedLabels.reserve(ax.legendLabels.size());
    keel::f64 maxTw = 0.0;
    for (const auto &raw : ax.legendLabels) {
        keel::String dec = decodeTexToUtf8(raw);
        maxTw = keel::max(maxTw, measureTextWidthPx(dec, lgFS, lgBold, lgItalic, lgFam));
        decodedLabels.push_back(keel::move(dec));
    }

    const keel::f64 wLegend = padX + swatchW + gap + maxTw + padX;
    const keel::f64 hLegend = padY + rowH * keel::as<keel::f64>(ax.legendLabels.size()) + padY;
    const keel::f64 margin = 8.0 * uiScale;
    const keel::String &loc = ax.legendLocation;
    const bool isOut = (loc.find("outside") != keel::kInvalidIndex);
    const bool hasN = (loc.find("north") != keel::kInvalidIndex);
    const bool hasS = (loc.find("south") != keel::kInvalidIndex);
    const bool hasE = (loc.find("east") != keel::kInvalidIndex);
    const bool hasW = (loc.find("west") != keel::kInvalidIndex);

    keel::f64 lx = plot.x1 - margin - wLegend;
    keel::f64 ly = plot.y0 + margin;
    if (isOut) {
        const keel::f64 outGap = 10.0 * uiScale;
        if (hasN && !hasE && !hasW) {
            lx = (plot.x0 + plot.x1 - wLegend) * 0.5;
            const keel::f64 titleClear = (ax.title.empty() ? 8.0 : 25.0) * uiScale;
            ly = plot.y0 - titleClear - hLegend;
        } else if (hasS && !hasE && !hasW) {
            lx = (plot.x0 + plot.x1 - wLegend) * 0.5;
            ly = plot.y1 + 28.0 * uiScale;
        } else if (hasW) {
            lx = plot.x0 - outGap - wLegend;
            ly = hasN ? plot.y0 : (hasS ? (plot.y1 - hLegend) : ((plot.y0 + plot.y1 - hLegend) * 0.5));
        } else {
            lx = plot.x1 + outGap;
            ly = hasN ? plot.y0 : (hasS ? (plot.y1 - hLegend) : ((plot.y0 + plot.y1 - hLegend) * 0.5));
        }
    } else {
        if (hasW) lx = plot.x0 + margin;
        else if (!hasE && (hasN || hasS)) lx = (plot.x0 + plot.x1 - wLegend) * 0.5;
        if (hasS) ly = plot.y1 - margin - hLegend;
        else if (!hasN && (hasE || hasW)) ly = (plot.y0 + plot.y1 - hLegend) * 0.5;
    }

    addRectPoly(out, lx, ly, lx + wLegend, ly + hLegend, RenderRgb(255u, 255u, 255u), true);
    if (ax.legendBoxOn) {
        addRectLine(out, lx, ly, lx + wLegend, ly + hLegend, kAxisCol,
                    keel::max(0.75, 0.75 * uiScale));
    }

    keel::Array<const RenderDataset *> visibleSeries;
    for (const auto &ds : ax.datasets) {
        if (!ds.visible || !ds.handleVisible || ds.kind == RenderChartKind::Text
            || ds.kind == RenderChartKind::ImageIndexed || ds.kind == RenderChartKind::ImageRgb)
            continue;
        visibleSeries.push_back(&ds);
    }

    for (keel::usize k = 0; k < ax.legendLabels.size(); ++k) {
        const keel::f64 ry = ly + padY + rowH * keel::as<keel::f64>(k) + rowH * 0.5;
        const RenderDataset *matched = nullptr;
        for (const RenderDataset *ds : visibleSeries) {
            if (ds->label == ax.legendLabels[k]) { matched = ds; break; }
        }
        if (!matched && k < visibleSeries.size())
            matched = visibleSeries[k];

        RenderRgb c = seriesPalette()[k % seriesPalette().size()];
        RenderLineStyle ls = RenderLineStyle::Solid;
        keel::f64 swLw = keel::max(1.2, 1.4 * ptToPx);
        if (matched) {
            if (matched->hasColor) c = matched->color;
            ls = matched->lineStyle;
            if (matched->lineWidth > 0.0) swLw = keel::max(1.0, matched->lineWidth * ptToPx);
        }
        if (ls != RenderLineStyle::None)
            addSeg(out, lx + padX, ry, lx + padX + swatchW, ry, c, swLw, ls);
        if (matched && !matched->marker.empty()) {
            const keel::f64 msPts = matched->markerSize > 0.0 ? matched->markerSize : 6.0;
            const RenderRgb mkEdge = matched->hasMarkerEdgeColor ? matched->markerEdgeColor : c;
            const bool mkHasFill = matched->hasMarkerFaceColor || matched->markerFaceAuto;
            const RenderRgb mkFill = matched->hasMarkerFaceColor ? matched->markerFaceColor : c;
            addMarker(out, lx + padX + swatchW * 0.5, ry, msPts * ptToPx, mkEdge,
                      matched->marker, mkHasFill, mkFill, matched->markerEdgeNone,
                      keel::max(1.0, swLw));
        }

        Cmd tcmd;
        tcmd.kind = Cmd::Kind::Text;
        tcmd.text = keel::move(decodedLabels[k]);
        tcmd.x = lx + padX + swatchW + gap;
        tcmd.y = ry + lgCapH * 0.36;
        tcmd.fontSize = lgFS;
        tcmd.color = kTextCol;
        tcmd.bold = lgBold;
        tcmd.italic = lgItalic;
        tcmd.fontFamily = keel::String::from(lgFam);
        out.push_back(keel::move(tcmd));
    }
}


} // namespace numkit::figrender::detail
