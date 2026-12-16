// src/graphics/scene_layout_measure.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_internal.hpp"
#include "scene/layout_measure.hpp"
#include <numkit/value/error.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>
#include "common/layout_metrics.hpp"

namespace numkit::gfx::detail {

void buildNiceTicks(keel::f64 lo, keel::f64 hi, bool isLog,
                    keel::f64 axisPt, bool isHorizontal,
                    Value &ticksOut, Value &labelsOut, keel::Allocator *mr)
{
    keel::Array<keel::f64> tv(mr);
    if (isLog && lo > 0.0 && hi > lo) {
        const keel::i32 p0 = keel::as<keel::i32>(keel::ceil(keel::log10(lo) - 1e-12));
        const keel::i32 p1 = keel::as<keel::i32>(keel::floor(keel::log10(hi) + 1e-12));
        for (keel::i32 p = p0; p <= p1 && tv.size() < 32; ++p)
            tv.push_back(keel::pow(10.0, keel::as<keel::f64>(p)));
    } else if (hi > lo && keel::is_finite(lo) && keel::is_finite(hi)) {
        const keel::Array<keel::f64> generated =
            numkit::figrender::niceTicksForAxis(lo, hi, axisPt, isHorizontal);
        for (keel::f64 v : generated)
            tv.push_back(v);
    }
    ticksOut = Value::matrix(1, tv.size(), ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < tv.size(); ++i)
        ticksOut.dataMut<keel::f64>()[i] = tv[i];

    labelsOut = cells::create(tv.size(), 1, mr);
    for (keel::usize i = 0; i < tv.size(); ++i)
        cells::atMut(labelsOut, i) = Value::fromString(keel::format("{:.6g}", tv[i]), mr);
}

Value makeVec4Local(keel::f64 a, keel::f64 b, keel::f64 c, keel::f64 d, keel::Allocator *mr)
{
    Value out = Value::matrix(1, 4, ValueType::DOUBLE, mr);
    out.dataMut<keel::f64>()[0] = a;
    out.dataMut<keel::f64>()[1] = b;
    out.dataMut<keel::f64>()[2] = c;
    out.dataMut<keel::f64>()[3] = d;
    return out;
}

Value makeVec3Local(keel::f64 a, keel::f64 b, keel::f64 c, keel::Allocator *mr)
{
    Value out = Value::matrix(1, 3, ValueType::DOUBLE, mr);
    out.dataMut<keel::f64>()[0] = a;
    out.dataMut<keel::f64>()[1] = b;
    out.dataMut<keel::f64>()[2] = c;
    return out;
}

void figureSizePx(const GraphicsScene &scene, NodeId anyId,
                  keel::f64 &figW, keel::f64 &figH, keel::Allocator *res)
{
    figW = 560.0;
    figH = 420.0;
    const NodeId figId = scene.containingFigure(anyId);
    if (figId != kInvalidNodeId) {
        const Value fp = scene.getProperty(figId, "Position", res);
        if (fp.isNumeric() && fp.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> fv = coerce::viewDouble(fp, scratch);
            if (fv[2] > 0.0 && fv[3] > 0.0) {
                figW = fv[2];
                figH = fv[3];
            }
        }
    }
}

bool hasNonEmptyTextNode(const GraphicsScene &scene, NodeId textId, keel::Allocator *res)
{
    return scene.hasNode(textId)
           && !scene.getProperty(textId, "String", res).toString().empty();
}

NodeFontInfo readNodeFontInfo(const GraphicsScene &scene, NodeId id, keel::Allocator *res)
{
    NodeFontInfo fi;
    fi.pt = scene.fontSizeInPoints(id, res);
    fi.px = fi.pt * layout::kPtToPx;
    if (scene.hasProperty(id, "FontName"))
        fi.family = scene.getProperty(id, "FontName", res).toString();
    if (scene.hasProperty(id, "FontWeight"))
        fi.bold = asciiEqualNoCase(scene.getProperty(id, "FontWeight", res).toString(), "bold");
    if (scene.hasProperty(id, "FontAngle"))
        fi.italic = asciiEqualNoCase(scene.getProperty(id, "FontAngle", res).toString(), "italic");
    return fi;
}

keel::f64 measureTickLabelsMaxWidthPx(const GraphicsScene &scene,
                                      NodeId id,
                                      keel::StringRef lblProp,
                                      keel::StringRef lblModeProp,
                                      keel::StringRef tickProp,
                                      keel::StringRef tickModeProp,
                                      const Value &limVal,
                                      keel::f64 estAxisPt,
                                      bool isHoriz,
                                      const NodeFontInfo &fi,
                                      keel::Allocator *res)
{
    auto measureRaw = [&](keel::StringRef raw) -> keel::f64 {
        const keel::String dec = numkit::figrender::detail::decodeTexToUtf8(raw);
        return numkit::figrender::detail::measureTextWidthPx(
            dec, fi.px, fi.bold, fi.italic, fi.family);
    };

    const bool lblManual = !lblModeProp.empty() && scene.hasProperty(id, lblModeProp)
                           && asciiEqualNoCase(scene.getProperty(id, lblModeProp, res).toString(), "manual");
    if (lblManual && !lblProp.empty() && scene.hasProperty(id, lblProp)) {
        const Value lv = scene.getProperty(id, lblProp, res);
        keel::f64 best = 0.0;
        if (lv.isCell() && lv.numel() > 0) {
            const keel::usize n = keel::min<keel::usize>(lv.numel(), 32u);
            for (keel::usize k = 0; k < n; ++k)
                best = keel::max(best, measureRaw(cells::at(lv, k).toString()));
            return keel::clamp(best, 0.0, 140.0);
        }
        if (lv.isText()) {
            const keel::String s = lv.toString();
            if (!s.empty())
                return keel::clamp(measureRaw(s), 0.0, 140.0);
        }
    }

    const bool tickManual = !tickModeProp.empty() && scene.hasProperty(id, tickModeProp)
                            && asciiEqualNoCase(scene.getProperty(id, tickModeProp, res).toString(), "manual");
    if (tickManual && !tickProp.empty() && scene.hasProperty(id, tickProp)) {
        const Value tv = scene.getProperty(id, tickProp, res);
        if (tv.isNumeric() && tv.numel() > 0) {
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> tvv = coerce::viewDouble(tv, scratch);
            keel::f64 best = 0.0;
            const keel::usize n = keel::min<keel::usize>(tvv.size(), 32u);
            for (keel::usize k = 0; k < n; ++k) {
                const keel::f64 v = tvv[k];
                if (keel::is_finite(v))
                    best = keel::max(best, measureRaw(numkit::figrender::tickLabel(v)));
            }
            return keel::clamp(best, 0.0, 140.0);
        }
    }

    if (limVal.isNumeric() && limVal.numel() >= 2) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> lvv = coerce::viewDouble(limVal, scratch);
        const keel::f64 lo = lvv[0];
        const keel::f64 hi = lvv[1];
        if (keel::is_finite(lo) && keel::is_finite(hi) && hi > lo) {
            const auto gen = numkit::figrender::niceTicksForAxis(lo, hi, estAxisPt, isHoriz);
            keel::f64 best = 0.0;
            for (keel::f64 v : gen)
                best = keel::max(best, measureRaw(numkit::figrender::tickLabel(v)));
            return keel::clamp(best, 0.0, 140.0);
        }
    }
    return measureRaw("100");
}

keel::f64 measureRightXTickOverhangPx(const GraphicsScene &scene,
                                      NodeId axId,
                                      keel::f64 estTileW,
                                      const NodeFontInfo &fi,
                                      keel::Allocator *res)
{
    const Value lm = scene.hasProperty(axId, "XLim") ? scene.getProperty(axId, "XLim", res) : Value();
    if (!lm.isNumeric() || lm.numel() < 2)
        return 0.0;
    keel::ArenaTemp scratch = keel::get_scratch(res);
    const keel::ArrayRef<keel::f64> lmv = coerce::viewDouble(lm, scratch);
    const keel::f64 xLo = lmv[0];
    const keel::f64 xHi = lmv[1];
    if (!keel::is_finite(xLo) || !keel::is_finite(xHi) || !(xHi > xLo))
        return 0.0;

    keel::Array<keel::f64> ticks(res);
    const bool xTickManual = scene.hasProperty(axId, "XTickMode")
                             && asciiEqualNoCase(scene.getProperty(axId, "XTickMode", res).toString(), "manual");
    if (xTickManual && scene.hasProperty(axId, "XTick")) {
        const Value tv = scene.getProperty(axId, "XTick", res);
        if (tv.isNumeric()) {
            const keel::ArrayRef<keel::f64> tvv = coerce::viewDouble(tv, scratch);
            const keel::usize n = keel::min<keel::usize>(tvv.size(), 64u);
            for (keel::usize k = 0; k < n; ++k)
                ticks.push_back(tvv[k]);
        }
    } else {
        const auto gen = numkit::figrender::niceTicksForAxis(xLo, xHi, estTileW, true);
        for (keel::f64 v : gen)
            ticks.push_back(v);
    }
    if (ticks.empty())
        return 0.0;

    const bool xLblManual = scene.hasProperty(axId, "XTickLabelMode")
                            && asciiEqualNoCase(scene.getProperty(axId, "XTickLabelMode", res).toString(), "manual");
    const Value lv = (xLblManual && scene.hasProperty(axId, "XTickLabel"))
                         ? scene.getProperty(axId, "XTickLabel", res)
                         : Value();
    const bool xRev = scene.hasProperty(axId, "XDir")
                      && asciiEqualNoCase(scene.getProperty(axId, "XDir", res).toString(), "reverse");
    const keel::f64 rot = scene.hasProperty(axId, "XTickLabelRotation")
                              ? scene.getProperty(axId, "XTickLabelRotation", res).toScalar()
                              : 0.0;
    const keel::f64 eps = (xHi - xLo) * 1e-6;
    keel::f64 maxOver = 0.0;
    for (keel::usize k = 0; k < ticks.size(); ++k) {
        const keel::f64 v = ticks[k];
        if (!keel::is_finite(v) || v < xLo - eps || v > xHi + eps)
            continue;
        keel::f64 u = (v - xLo) / (xHi - xLo);
        if (xRev)
            u = 1.0 - u;
        keel::String lab = (lv.isCell() && k < lv.numel())
                               ? cells::at(lv, k).toString()
                               : numkit::figrender::tickLabel(v);
        const keel::f64 over = layout::tickLabelRightOverhangPx(
            lab, u, estTileW, fi.px, fi.bold, fi.italic, fi.family, rot);
        if (over > maxOver)
            maxOver = over;
    }
    return keel::clamp(maxOver, 0.0, 48.0);
}

OutsideColorBarMeasurement measureOutsideColorBar(const GraphicsScene &scene,
                                                  NodeId axId,
                                                  keel::f64 estW,
                                                  keel::f64 estH,
                                                  keel::f64 rightXOverhangPx,
                                                  keel::Allocator *res)
{
    OutsideColorBarMeasurement out;
    const NodeId cbId = scene.decorationId(axId, DecorationSlot::ColorBar);
    if (cbId == kInvalidNodeId || asciiEqualNoCase(scene.getProperty(cbId, "Visible", res).toString(), "off"))
        return out;

    keel::String cbLoc = scene.getProperty(cbId, "Location", res).toString();
    cbLoc.to_ascii_lower_in_place();
    if (cbLoc.empty())
        cbLoc = keel::String::from("eastoutside", res);
    if (cbLoc.size() <= 7 || cbLoc.substr(cbLoc.size() - 7) != "outside")
        return out;

    const NodeFontInfo cbFi = readNodeFontInfo(scene, cbId, res);
    const Value cbLim = scene.hasProperty(cbId, "Limits")
                            ? scene.getProperty(cbId, "Limits", res)
                            : scene.getProperty(axId, "CLim", res);
    const bool cbHoriz = (cbLoc == "northoutside" || cbLoc == "southoutside");
    const keel::f64 cbAxisPt = (cbHoriz ? estW : estH) / keel::max(0.6, cbFi.pt / 10.0);
    const keel::f64 cbTickW = measureTickLabelsMaxWidthPx(
        scene, cbId, "TickLabels", "TickLabelsMode",
        "Ticks", "TicksMode", cbLim, cbAxisPt, cbHoriz, cbFi, res);

    keel::String cbTickDir(res);
    if (scene.hasProperty(cbId, "TickDirection")) {
        cbTickDir = scene.getProperty(cbId, "TickDirection", res).toString();
        cbTickDir.to_ascii_lower_in_place();
    }
    const keel::f64 outwardExtra = layout::colorBarOutwardTickExtraPx(cbTickDir);

    keel::f64 cbLblExtra = 0.0;
    const NodeId cbLblId = scene.decorationId(cbId, DecorationSlot::XLabel);
    if (hasNonEmptyTextNode(scene, cbLblId, res)) {
        const bool customLblFs = scene.isFontSizeManual(cbLblId);
        const keel::f64 lblPt = customLblFs ? scene.fontSizeInPoints(cbLblId, res) : cbFi.pt;
        cbLblExtra = layout::kColorBarLabelGapPx + lblPt * layout::kPtToPx;
    }

    out.active = true;
    out.loc = keel::move(cbLoc);
    out.eastGapPx = layout::kColorBarGapPx + rightXOverhangPx;
    out.bodyWidthPx = layout::kColorBarThickPx + layout::kColorBarTickTextGapPx
                      + outwardExtra + cbTickW + cbLblExtra + layout::kColorBarOuterPadPx;
    out.outerHeightPx = layout::kColorBarGapPx + layout::kColorBarThickPx
                        + layout::kColorBarTickTextGapPx + outwardExtra
                        + cbFi.px * 0.85 + cbLblExtra + layout::kColorBarOuterPadPx * 0.5;
    return out;
}

OutsideLegendMeasurement measureOutsideLegend(const GraphicsScene &scene,
                                              NodeId axId,
                                              keel::Allocator *res)
{
    OutsideLegendMeasurement out;
    const NodeId lgId = scene.decorationId(axId, DecorationSlot::Legend);
    if (lgId == kInvalidNodeId)
        return out;
    if (asciiEqualNoCase(scene.getProperty(lgId, "Visible", res).toString(), "off"))
        return out;

    keel::String lgLoc = scene.getProperty(lgId, "Location", res).toString();
    lgLoc.to_ascii_lower_in_place();
    if (lgLoc.size() <= 7 || lgLoc.substr(lgLoc.size() - 7) != "outside")
        return out;

    const NodeFontInfo lgFi = readNodeFontInfo(scene, lgId, res);
    keel::usize nLab = 0;
    keel::f64 maxTw = 0.0;
    auto addEntry = [&](keel::StringRef raw) {
        const keel::String dec = numkit::figrender::detail::decodeTexToUtf8(raw);
        maxTw = keel::max(maxTw, numkit::figrender::detail::measureTextWidthPx(
                                     dec, lgFi.px, lgFi.bold, lgFi.italic, lgFi.family));
        ++nLab;
    };
    const Value strV = scene.getProperty(lgId, "String", res);
    if (strV.isCell() && strV.numel() > 0) {
        for (keel::usize k = 0; k < strV.numel(); ++k)
            addEntry(cells::at(strV, k).toString());
    } else if (strV.isText()) {
        const keel::String s = strV.toString();
        if (!s.empty())
            addEntry(s);
    }
    if (nLab == 0) {
        nLab = 1;
        maxTw = numkit::figrender::detail::measureTextWidthPx("data1", lgFi.px, lgFi.bold, lgFi.italic, lgFi.family);
    }

    const keel::f64 capH = numkit::figrender::detail::fontCapHeightPx(
        lgFi.px, lgFi.bold, lgFi.italic, lgFi.family);
    const keel::f64 rowH = keel::max(capH * 1.65, 14.0);
    // Matches renderLegend geometry: padX(8) + swatch(28) + gap(7) + maxTw + padX(8) + margin(8).
    out.active = true;
    out.loc = keel::move(lgLoc);
    out.widthPx = 59.0 + maxTw;
    out.heightPx = 12.0 + keel::as<keel::f64>(nLab) * rowH + 12.0;
    return out;
}

layout::AxesDecorationMetrics measureAxesDecorations(const GraphicsScene &scene,
                                                     NodeId axId,
                                                     keel::f64 estW,
                                                     keel::f64 estH,
                                                     keel::Allocator *res)
{
    layout::AxesDecorationMetrics m;
    const ClassId axCls = scene.classOf(axId);
    if (axCls != ClassId::Axes && axCls != ClassId::PolarAxes)
        return m;

    const NodeFontInfo fi = readNodeFontInfo(scene, axId, res);
    keel::f64 rightXOverhangPx = 0.0;
    const NodeId titleId = scene.decorationId(axId, DecorationSlot::Title);
    const NodeId subtitleId = scene.decorationId(axId, DecorationSlot::Subtitle);
    const NodeId xLabelId = scene.decorationId(axId, DecorationSlot::XLabel);
    const NodeId yLabelId = scene.decorationId(axId, DecorationSlot::YLabel);
    const NodeId yLabelRightId = scene.decorationId(axId, DecorationSlot::YLabelRight);
    const NodeId yAxisRightId = scene.rulerId(axId, 'Y');

    if (axCls == ClassId::Axes) {
        const Value yLim = scene.hasProperty(axId, "YLim") ? scene.getProperty(axId, "YLim", res) : Value();
        const keel::f64 yTickW = measureTickLabelsMaxWidthPx(
            scene, axId, "YTickLabel", "YTickLabelMode",
            "YTick", "YTickMode", yLim, estH, false, fi, res);
        m.tightInsetPx.left = keel::max(18.0, layout::kAxisTickGapPx + yTickW);
        if (hasNonEmptyTextNode(scene, yLabelId, res))
            m.tightInsetPx.left += 5.5 + scene.fontSizeInPoints(yLabelId, res) * layout::kPtToPx * 1.03;

        m.tightInsetPx.bottom = 6.7 + fi.px;
        if (scene.hasProperty(axId, "XTickLabelRotation")) {
            const keel::f64 rot = keel::abs(scene.getProperty(axId, "XTickLabelRotation", res).toScalar());
            if (keel::is_finite(rot) && rot > 1.0) {
                const Value xLim = scene.hasProperty(axId, "XLim") ? scene.getProperty(axId, "XLim", res) : Value();
                const keel::f64 xTickW = measureTickLabelsMaxWidthPx(
                    scene, axId, "XTickLabel", "XTickLabelMode",
                    "XTick", "XTickMode", xLim, estW, true, fi, res);
                const keel::f64 rad = keel::min(rot, 90.0) * (keel::kPi / 180.0);
                m.tightInsetPx.bottom = keel::max(
                    m.tightInsetPx.bottom, 6.7 + xTickW * keel::sin(rad) + fi.px * 0.65);
            }
        }
        if (hasNonEmptyTextNode(scene, xLabelId, res))
            m.tightInsetPx.bottom += 5.0 + scene.fontSizeInPoints(xLabelId, res) * layout::kPtToPx * 1.01;

        m.tightInsetPx.top = fi.px * 0.5;
        if (hasNonEmptyTextNode(scene, titleId, res)) {
            const keel::String tStr = scene.getProperty(titleId, "String", res).toString();
            const bool hasTexScript = (tStr.find('^') != keel::kInvalidIndex
                                       || tStr.find('_') != keel::kInvalidIndex);
            m.tightInsetPx.top = keel::max(
                m.tightInsetPx.top,
                4.7 + scene.fontSizeInPoints(titleId, res) * layout::kPtToPx
                    + (hasTexScript ? 3.5 : 0.0));
        }
        if (hasNonEmptyTextNode(scene, subtitleId, res))
            m.tightInsetPx.top += 6.0 + scene.fontSizeInPoints(subtitleId, res) * layout::kPtToPx * 0.85;

        rightXOverhangPx = measureRightXTickOverhangPx(scene, axId, estW, fi, res);
        m.tightInsetPx.right = rightXOverhangPx;

        if (yAxisRightId != kInvalidNodeId) {
            const Value y2Lim = scene.hasProperty(yAxisRightId, "Limits")
                                    ? scene.getProperty(yAxisRightId, "Limits", res)
                                    : Value();
            const keel::f64 y2TickW = measureTickLabelsMaxWidthPx(
                scene, yAxisRightId, "TickLabels", "TickLabelsMode",
                "TickValues", "TickValuesMode", y2Lim, estH, false, fi, res);
            m.tightInsetPx.right += keel::max(18.0, layout::kAxisTickGapPx + y2TickW);
            if (hasNonEmptyTextNode(scene, yLabelRightId, res))
                m.tightInsetPx.right += 5.5 + scene.fontSizeInPoints(yLabelRightId, res) * layout::kPtToPx * 1.03;
        }
    } else {
        m.tightInsetPx.left = 24.0;
        m.tightInsetPx.right = 24.0;
        m.tightInsetPx.bottom = 20.0;
        m.tightInsetPx.top = 20.0;
        if (hasNonEmptyTextNode(scene, titleId, res))
            m.tightInsetPx.top = keel::max(
                m.tightInsetPx.top, 24.0 + scene.fontSizeInPoints(titleId, res) * layout::kPtToPx * 0.85);
    }

    m.totalInsetPx = m.tightInsetPx;

    const OutsideColorBarMeasurement cb = measureOutsideColorBar(scene, axId, estW, estH, rightXOverhangPx, res);
    if (cb.active) {
        if (cb.loc == "eastoutside") {
            m.eastColorBarGapPx = cb.eastGapPx;
            m.totalInsetPx.right = keel::max(m.totalInsetPx.right, cb.eastGapPx + cb.bodyWidthPx);
        } else if (cb.loc == "westoutside") {
            m.totalInsetPx.left += layout::kColorBarGapPx + cb.bodyWidthPx;
        } else if (cb.loc == "southoutside") {
            m.totalInsetPx.bottom += cb.outerHeightPx;
        } else if (cb.loc == "northoutside") {
            m.totalInsetPx.top += cb.outerHeightPx;
        }
    }

    const OutsideLegendMeasurement lg = measureOutsideLegend(scene, axId, res);
    if (lg.active) {
        if (lg.loc == "northoutside")                             m.totalInsetPx.top += lg.heightPx;
        else if (lg.loc == "southoutside")                        m.totalInsetPx.bottom += lg.heightPx;
        else if (lg.loc.find("west") != keel::kInvalidIndex)      m.totalInsetPx.left += lg.widthPx;
        else                                                      m.totalInsetPx.right += lg.widthPx;
    }

    return m;
}

void syncColorBarPosition(GraphicsScene &scene,
                          NodeId axId,
                          keel::f64 x, keel::f64 y, keel::f64 w, keel::f64 h,
                          keel::f64 eastCbGapPx,
                          keel::f64 figW, keel::f64 figH,
                          keel::Allocator *res, keel::Allocator *mr)
{
    const NodeId cbId = scene.decorationId(axId, DecorationSlot::ColorBar);
    if (cbId == kInvalidNodeId)
        return;
    keel::String cbLoc = scene.getProperty(cbId, "Location", res).toString();
    cbLoc.to_ascii_lower_in_place();
    if (cbLoc.empty())
        cbLoc = keel::String::from("eastoutside", res);
    const keel::f64 cbGapN = ((cbLoc == "eastoutside") ? eastCbGapPx : layout::kColorBarGapPx) / figW;
    const keel::f64 cbWN = layout::kColorBarThickPx / figW;
    const keel::f64 cbGapYN = layout::kColorBarGapPx / figH;
    const keel::f64 cbHN = layout::kColorBarThickPx / figH;
    Value cbPos;
    if (cbLoc == "westoutside")
        cbPos = makeVec4Local(keel::max(0.0, x - cbGapN - cbWN), y, cbWN, h, mr);
    else if (cbLoc == "southoutside")
        cbPos = makeVec4Local(x, keel::max(0.0, y - cbGapYN - cbHN), w, cbHN, mr);
    else if (cbLoc == "northoutside")
        cbPos = makeVec4Local(x, keel::min(1.0 - cbHN, y + h + cbGapYN), w, cbHN, mr);
    else
        cbPos = makeVec4Local(keel::min(1.0 - cbWN, x + w + cbGapN), y, cbWN, h, mr);
    scene.seedProperty(cbId, "Position", keel::move(cbPos), mr);
}


TiledGridGeometry solveTiledGridGeometry(keel::f64 figW, keel::f64 figH,
                                         keel::i32 rows, keel::i32 cols,
                                         keel::StringRef padStr, keel::StringRef spcStr,
                                         const layout::InsetsPx &outer,
                                         keel::f64 maxColGapInset,
                                         keel::f64 maxRowGapInset) noexcept
{
    keel::f64 padExtra = layout::kLoosePadExtraPx;
    keel::f64 minL = keel::min(0.13 * figW, 133.3);
    keel::f64 minR = keel::min(0.095 * figW, 133.3);
    keel::f64 minB = keel::min(0.11 * figH, 96.8);
    keel::f64 minT = keel::min(0.075 * figH, 66.0);
    if (asciiEqualNoCase(padStr, "compact")) {
        padExtra = layout::kCompactPadExtraPx;
        minL = keel::min(0.065 * figW, 80.0);
        minR = keel::min(0.055 * figW, 80.0);
        minB = keel::min(0.0533 * figH, 43.3);
        minT = keel::min(0.0375 * figH, 33.0);
    } else if (asciiEqualNoCase(padStr, "tight") || asciiEqualNoCase(padStr, "none")) {
        padExtra = 0.0;
        minL = 0.0; minR = 0.0; minB = 0.0; minT = 0.0;
    }

    const keel::f64 marginL = keel::max(minL, outer.left + padExtra);
    const keel::f64 marginR = keel::max(minR, outer.right + padExtra);
    const keel::f64 marginB = keel::max(minB, outer.bottom + padExtra);
    const keel::f64 marginT = keel::max(minT, outer.top + padExtra);

    keel::f64 gapXPx = 0.0;
    keel::f64 gapYPx = 0.0;
    if (cols > 1) {
        if (asciiEqualNoCase(spcStr, "none"))
            gapXPx = 0.0;
        else if (asciiEqualNoCase(spcStr, "tight"))
            gapXPx = maxColGapInset;
        else if (asciiEqualNoCase(spcStr, "compact"))
            gapXPx = keel::max(keel::min(0.07 * figW, 53.2), maxColGapInset + layout::kCompactPadExtraPx);
        else
            gapXPx = keel::max(keel::min(0.14 * figW, 106.4), maxColGapInset + layout::kLoosePadExtraPx);
    }
    if (rows > 1) {
        if (asciiEqualNoCase(spcStr, "none"))
            gapYPx = 0.0;
        else if (asciiEqualNoCase(spcStr, "tight"))
            gapYPx = maxRowGapInset;
        else if (asciiEqualNoCase(spcStr, "compact"))
            gapYPx = keel::max(keel::min(0.07 * figH, 32.7), maxRowGapInset + layout::kCompactPadExtraPx);
        else
            gapYPx = keel::max(keel::min(0.14 * figH, 61.6), maxRowGapInset + layout::kLoosePadExtraPx);
    }

    TiledGridGeometry g;
    g.left = keel::clamp(marginL / figW, 0.0, 0.45);
    const keel::f64 right = keel::clamp(1.0 - marginR / figW, g.left + 0.1, 1.0);
    g.bottom = keel::clamp(marginB / figH, 0.0, 0.45);
    g.top = keel::clamp(1.0 - marginT / figH, g.bottom + 0.1, 1.0);
    g.totalW = keel::max(0.1, right - g.left);
    g.totalH = keel::max(0.1, g.top - g.bottom);
    g.gapX = gapXPx / figW;
    g.gapY = gapYPx / figH;
    if (cols > 1)
        g.gapX = keel::min(g.gapX, g.totalW * 0.65 / keel::as<keel::f64>(cols - 1));
    if (rows > 1)
        g.gapY = keel::min(g.gapY, g.totalH * 0.65 / keel::as<keel::f64>(rows - 1));
    g.tileW = (g.totalW - keel::as<keel::f64>(cols - 1) * g.gapX) / keel::as<keel::f64>(cols);
    g.tileH = (g.totalH - keel::as<keel::f64>(rows - 1) * g.gapY) / keel::as<keel::f64>(rows);
    return g;
}

} // namespace numkit::gfx::detail
