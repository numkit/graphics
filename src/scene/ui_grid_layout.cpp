// src/scene/ui_grid_layout.cpp
//
// Pure-Keel 2D `uigridlayout` track solver ('fit', fixed px, weighted 'Nx',
// multi-row/column spans, and [left, bottom, right, top] padding).

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/math.h>
#include <keel/number.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/ui_dom.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/string_ops.hpp>

namespace numkit::gfx {

namespace {

bool tryParseTrackString(keel::StringRef raw, UiTrackSpec &out) noexcept
{
    keel::StringRef s = raw.trim();
    if (s.empty())
        return false;
    if (asciiEqualNoCase(s, "fit") || asciiEqualNoCase(s, "auto")) {
        out.kind = UiTrackKind::Fit;
        out.value = 0.0;
        return true;
    }
    if (s.back() == 'x' || s.back() == 'X') {
        keel::StringRef numPart = s.substr(0, s.size() - 1).trim();
        if (numPart.empty()) {
            out.kind = UiTrackKind::Weighted;
            out.value = 1.0;
            return true;
        }
        auto parsed = keel::parse_f64(numPart);
        if (parsed.is_ok() && keel::is_finite(parsed.value()) && parsed.value() > 0.0) {
            out.kind = UiTrackKind::Weighted;
            out.value = parsed.value();
            return true;
        }
        return false;
    }
    auto px = keel::parse_f64(s);
    if (px.is_ok() && keel::is_finite(px.value()) && px.value() >= 0.0) {
        out.kind = UiTrackKind::FixedPx;
        out.value = px.value();
        return true;
    }
    return false;
}

void solve1DTracks(
    keel::f64 innerAvail,
    keel::f64 spacing,
    keel::ArrayRef<UiTrackSpec> explicitSpecs,
    keel::usize numTracks,
    keel::ArrayRef<UiGridItemInput> items,
    bool isRowAxis,
    keel::Array<keel::f64> &outSizes,
    keel::f64 &outTotalUsed
)
{
    outSizes.clear();
    outTotalUsed = 0.0;
    if (numTracks == 0)
        return;

    keel::Array<UiTrackSpec> specs;
    specs.reserve(numTracks);
    for (keel::usize t = 0; t < numTracks; ++t) {
        if (t < explicitSpecs.size())
            specs.push_back(explicitSpecs[t]);
        else
            specs.push_back(UiTrackSpec{UiTrackKind::Weighted, 1.0});
    }

    outSizes.resize(numTracks, 0.0);

    // Pass 1: FixedPx and single-track Fit sizes.
    for (keel::usize t = 0; t < numTracks; ++t) {
        if (specs[t].kind == UiTrackKind::FixedPx)
            outSizes[t] = keel::max(0.0, specs[t].value);
    }
    for (keel::usize i = 0; i < items.size(); ++i) {
        const keel::i32 s1 = isRowAxis ? items[i].rowStart : items[i].colStart;
        const keel::i32 s2 = isRowAxis ? items[i].rowEnd   : items[i].colEnd;
        const keel::f64 intr = keel::max(0.0, isRowAxis ? items[i].intrinsicH : items[i].intrinsicW);
        if (s1 >= 1 && s1 == s2 && keel::as<keel::usize>(s1) <= numTracks) {
            const keel::usize idx = keel::as<keel::usize>(s1 - 1);
            if (specs[idx].kind == UiTrackKind::Fit && intr > outSizes[idx])
                outSizes[idx] = intr;
        }
    }

    // Pass 2: Multi-span items covering at least one Fit track and zero Weighted tracks.
    const keel::f64 effGap = keel::max(0.0, spacing);
    for (keel::usize i = 0; i < items.size(); ++i) {
        const keel::i32 raw1 = isRowAxis ? items[i].rowStart : items[i].colStart;
        const keel::i32 raw2 = isRowAxis ? items[i].rowEnd   : items[i].colEnd;
        const keel::usize t1 = keel::as<keel::usize>(keel::clamp<keel::i32>(raw1, 1, keel::as<keel::i32>(numTracks)) - 1);
        const keel::usize t2 = keel::as<keel::usize>(keel::clamp<keel::i32>(raw2, keel::as<keel::i32>(t1 + 1), keel::as<keel::i32>(numTracks)) - 1);
        if (t1 == t2)
            continue;
        bool anyWeighted = false;
        keel::usize fitCount = 0;
        keel::f64 curSpan = keel::as<keel::f64>(t2 - t1) * effGap;
        for (keel::usize t = t1; t <= t2; ++t) {
            curSpan += outSizes[t];
            if (specs[t].kind == UiTrackKind::Weighted) anyWeighted = true;
            else if (specs[t].kind == UiTrackKind::Fit) ++fitCount;
        }
        if (!anyWeighted && fitCount > 0) {
            const keel::f64 intr = keel::max(0.0, isRowAxis ? items[i].intrinsicH : items[i].intrinsicW);
            if (intr > curSpan) {
                const keel::f64 addEach = (intr - curSpan) / keel::as<keel::f64>(fitCount);
                for (keel::usize t = t1; t <= t2; ++t) {
                    if (specs[t].kind == UiTrackKind::Fit)
                        outSizes[t] += addEach;
                }
            }
        }
    }

    // Pass 3: Distribute remaining inner space across Weighted ('Nx') tracks.
    const keel::f64 totalGap = (numTracks > 1) ? keel::as<keel::f64>(numTracks - 1) * effGap : 0.0;
    keel::f64 fixedAndFitSum = 0.0;
    keel::f64 weightSum = 0.0;
    for (keel::usize t = 0; t < numTracks; ++t) {
        if (specs[t].kind == UiTrackKind::Weighted)
            weightSum += keel::max(0.0001, specs[t].value);
        else
            fixedAndFitSum += outSizes[t];
    }

    const keel::f64 rem = keel::max(0.0, innerAvail - totalGap - fixedAndFitSum);
    if (weightSum > 0.0 && rem > 0.0) {
        for (keel::usize t = 0; t < numTracks; ++t) {
            if (specs[t].kind == UiTrackKind::Weighted) {
                const keel::f64 w = keel::max(0.0001, specs[t].value);
                outSizes[t] = rem * (w / weightSum);
            }
        }
    }

    keel::f64 sumAll = totalGap;
    for (keel::usize t = 0; t < numTracks; ++t)
        sumAll += outSizes[t];
    outTotalUsed = sumAll;
}

} // namespace

void parseUiTrackSpecs(const Value &trackVal, keel::usize fallbackCount, keel::Array<UiTrackSpec> &outSpecs)
{
    outSpecs.clear();
    if (trackVal.isCell()) {
        const keel::usize n = trackVal.numel();
        outSpecs.reserve(n);
        for (keel::usize i = 0; i < n; ++i) {
            const Value &el = cells::at(trackVal, i);
            UiTrackSpec sp{UiTrackKind::Weighted, 1.0};
            if (el.isNumeric() && !el.isComplex() && el.numel() == 1) {
                const keel::f64 px = el.toScalar();
                if (keel::is_finite(px) && px >= 0.0) {
                    sp.kind = UiTrackKind::FixedPx;
                    sp.value = px;
                }
            } else if (el.isText()) {
                keel::discard(tryParseTrackString(el.toString(), sp));
            }
            outSpecs.push_back(sp);
        }
    } else if (trackVal.isString()) {
        const keel::usize n = trackVal.numel();
        outSpecs.reserve(n);
        for (keel::usize i = 0; i < n; ++i) {
            UiTrackSpec sp{UiTrackKind::Weighted, 1.0};
            if (!strings::isMissing(trackVal, i))
                keel::discard(tryParseTrackString(strings::elemRef(trackVal, i), sp));
            outSpecs.push_back(sp);
        }
    } else if (trackVal.isChar()) {
        UiTrackSpec sp{UiTrackKind::Weighted, 1.0};
        if (tryParseTrackString(trackVal.toString(), sp))
            outSpecs.push_back(sp);
    } else if (trackVal.isNumeric() && !trackVal.isComplex() && !trackVal.isEmpty()) {
        keel::ArenaTemp scratch = keel::get_scratch(keel::default_allocator());
        const keel::ArrayRef<keel::f64> dv = coerce::viewDouble(trackVal, scratch);
        outSpecs.reserve(dv.size());
        for (keel::usize i = 0; i < dv.size(); ++i) {
            const keel::f64 px = keel::is_finite(dv[i]) ? keel::max(0.0, dv[i]) : 0.0;
            outSpecs.push_back(UiTrackSpec{UiTrackKind::FixedPx, px});
        }
    }

    if (outSpecs.empty() && fallbackCount > 0) {
        outSpecs.resize(fallbackCount, UiTrackSpec{UiTrackKind::Weighted, 1.0});
    }
}

void solveUiGridLayout(
    keel::f64 containerW,
    keel::f64 containerH,
    keel::ArrayRef<UiTrackSpec> rows,
    keel::ArrayRef<UiTrackSpec> cols,
    keel::f64 rowSpacing,
    keel::f64 colSpacing,
    const keel::f64 paddingLBRT[4],
    keel::ArrayRef<UiGridItemInput> items,
    keel::Array<UiRectPx> &outItemRects,
    keel::f64 *outContentW,
    keel::f64 *outContentH
)
{
    outItemRects.clear();

    const keel::f64 padL = keel::max(0.0, paddingLBRT ? paddingLBRT[0] : 10.0);
    const keel::f64 padB = keel::max(0.0, paddingLBRT ? paddingLBRT[1] : 10.0);
    const keel::f64 padR = keel::max(0.0, paddingLBRT ? paddingLBRT[2] : 10.0);
    const keel::f64 padT = keel::max(0.0, paddingLBRT ? paddingLBRT[3] : 10.0);

    keel::usize numRows = rows.empty() ? 1u : rows.size();
    keel::usize numCols = cols.empty() ? 1u : cols.size();
    for (keel::usize i = 0; i < items.size(); ++i) {
        if (items[i].rowEnd > 0 && keel::as<keel::usize>(items[i].rowEnd) > numRows)
            numRows = keel::as<keel::usize>(items[i].rowEnd);
        if (items[i].colEnd > 0 && keel::as<keel::usize>(items[i].colEnd) > numCols)
            numCols = keel::as<keel::usize>(items[i].colEnd);
    }

    const keel::f64 innerW = keel::max(0.0, containerW - padL - padR);
    const keel::f64 innerH = keel::max(0.0, containerH - padT - padB);
    const keel::f64 rGap = keel::max(0.0, rowSpacing);
    const keel::f64 cGap = keel::max(0.0, colSpacing);

    keel::Array<keel::f64> rowSizes;
    keel::Array<keel::f64> colSizes;
    keel::f64 usedH = 0.0;
    keel::f64 usedW = 0.0;
    solve1DTracks(innerH, rGap, rows, numRows, items, /*isRowAxis=*/true, rowSizes, usedH);
    solve1DTracks(innerW, cGap, cols, numCols, items, /*isRowAxis=*/false, colSizes, usedW);

    if (outContentW) *outContentW = padL + usedW + padR;
    if (outContentH) *outContentH = padT + usedH + padB;

    keel::Array<keel::f64> rowOffsets;
    keel::Array<keel::f64> colOffsets;
    rowOffsets.resize(numRows, padT);
    colOffsets.resize(numCols, padL);
    for (keel::usize r = 1; r < numRows; ++r)
        rowOffsets[r] = rowOffsets[r - 1] + rowSizes[r - 1] + rGap;
    for (keel::usize c = 1; c < numCols; ++c)
        colOffsets[c] = colOffsets[c - 1] + colSizes[c - 1] + cGap;

    outItemRects.reserve(items.size());
    for (keel::usize i = 0; i < items.size(); ++i) {
        const keel::usize r1 = keel::as<keel::usize>(keel::clamp<keel::i32>(items[i].rowStart, 1, keel::as<keel::i32>(numRows)) - 1);
        const keel::usize r2 = keel::as<keel::usize>(keel::clamp<keel::i32>(items[i].rowEnd, keel::as<keel::i32>(r1 + 1), keel::as<keel::i32>(numRows)) - 1);
        const keel::usize c1 = keel::as<keel::usize>(keel::clamp<keel::i32>(items[i].colStart, 1, keel::as<keel::i32>(numCols)) - 1);
        const keel::usize c2 = keel::as<keel::usize>(keel::clamp<keel::i32>(items[i].colEnd, keel::as<keel::i32>(c1 + 1), keel::as<keel::i32>(numCols)) - 1);

        const keel::f64 x = colOffsets[c1];
        const keel::f64 y = rowOffsets[r1];
        const keel::f64 w = keel::max(0.0, (colOffsets[c2] + colSizes[c2]) - x);
        const keel::f64 h = keel::max(0.0, (rowOffsets[r2] + rowSizes[r2]) - y);
        outItemRects.push_back(UiRectPx{x, y, w, h});
    }
}

} // namespace numkit::gfx
