// src/graphics/scene_render_bridge.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include "bridge/bridge_internal.hpp"
#include "common/layout_metrics.hpp"
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/string_ops.hpp>

namespace numkit::gfx {

namespace {

void projectColormap(const GraphicsScene &scene, NodeId ownerId,
                     RenderAxes &dst, keel::Allocator *mr)
{
    if (!scene.hasProperty(ownerId, "Colormap"))
        return;
    const Value cm = scene.getProperty(ownerId, "Colormap", mr);
    if (cm.isNumeric() && cm.dims().cols() == 3 && cm.dims().rows() >= 2) {
        const keel::usize rows = cm.dims().rows();
        dst.customColormap.clear();
        dst.customColormap.reserve(rows);
        auto c255 = [](keel::f64 d) -> keel::u8 {
            if (!keel::is_finite(d) || d <= 0.0) return 0u;
            if (d >= 1.0) return 255u;
            return keel::as<keel::u8>(keel::round_i64(d * 255.0));
        };
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> cmv = coerce::viewDouble(cm, scratch);
        for (keel::usize r = 0; r < rows; ++r) {
            dst.customColormap.push_back(RenderRgb(
                c255(cmv[r + 0 * rows]),
                c255(cmv[r + 1 * rows]),
                c255(cmv[r + 2 * rows])));
        }
    }
}

void projectOneAxes(const GraphicsScene &scene, NodeId axId, keel::f64 figHeightPx,
                    RenderAxes &dst, keel::Allocator *mr)
{
    if (!scene.hasNode(axId))
        return;

    dst.polar = (scene.classOf(axId) == ClassId::PolarAxes);

    if (scene.hasProperty(axId, "Position")) {
        const Value pos = scene.getProperty(axId, "Position", mr);
        if (pos.isNumeric() && pos.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> pv = coerce::viewDouble(pos, scratch);
            const keel::f64 l = pv[0];
            const keel::f64 b = pv[1];
            const keel::f64 w = pv[2];
            const keel::f64 h = pv[3];
            if (w > 0.0 && h > 0.0 && w <= 1.5 && h <= 1.5 && l >= -0.2 && b >= -0.2) {
                dst.hasPosition = true;
                dst.posLeft = l;
                dst.posBottom = b;
                dst.posWidth = w;
                dst.posHeight = h;
            }
        }
    }

    const keel::f64 posH = dst.hasPosition ? dst.posHeight : 0.815;
    const keel::f64 axHeightPt = keel::max(1.0, figHeightPx * posH) * (72.0 / 96.0);

    const NodeId titleId = scene.decorationId(axId, DecorationSlot::Title);
    if (titleId != kInvalidNodeId && !asciiEqualNoCase(scene.getProperty(titleId, "Visible", mr).toString(), "off")) {
        dst.title = detail::extractMultilineText(scene.getProperty(titleId, "String", mr));
        detail::projectFontStyle(scene, titleId, axHeightPt, dst.titleFont, mr);
    }
    const NodeId subtitleId = scene.decorationId(axId, DecorationSlot::Subtitle);
    if (subtitleId != kInvalidNodeId && !asciiEqualNoCase(scene.getProperty(subtitleId, "Visible", mr).toString(), "off")) {
        dst.subtitle = detail::extractMultilineText(scene.getProperty(subtitleId, "String", mr));
        detail::projectFontStyle(scene, subtitleId, axHeightPt, dst.subtitleFont, mr);
    }

    dst.axisVisible = !asciiEqualNoCase(scene.getProperty(axId, "Visible", mr).toString(), "off");
    dst.fontSize = detail::bridgeFontSizeInPoints(scene, axId, axHeightPt, mr);
    dst.fontBold = asciiEqualNoCase(scene.getProperty(axId, "FontWeight", mr).toString(), "bold");
    dst.fontItalic = scene.hasProperty(axId, "FontAngle")
                     && asciiEqualNoCase(scene.getProperty(axId, "FontAngle", mr).toString(), "italic");
    dst.fontName = scene.getProperty(axId, "FontName", mr).toString();
    if (scene.hasProperty(axId, "TitleFontSizeMultiplier")) {
        const keel::f64 m = scene.getProperty(axId, "TitleFontSizeMultiplier", mr).toScalar();
        if (keel::is_finite(m) && m > 0.0)
            dst.titleFontSizeMultiplier = m;
    }
    if (scene.hasProperty(axId, "LabelFontSizeMultiplier")) {
        const keel::f64 m = scene.getProperty(axId, "LabelFontSizeMultiplier", mr).toScalar();
        if (keel::is_finite(m) && m > 0.0)
            dst.labelFontSizeMultiplier = m;
    }
    if (scene.hasProperty(axId, "TitleFontWeight"))
        dst.titleFontBold = asciiEqualNoCase(scene.getProperty(axId, "TitleFontWeight", mr).toString(), "bold");
    if (scene.hasProperty(axId, "SubtitleFontWeight"))
        dst.subtitleFontBold = asciiEqualNoCase(scene.getProperty(axId, "SubtitleFontWeight", mr).toString(), "bold");
    dst.lineWidth = scene.getProperty(axId, "LineWidth", mr).toScalar();

    if (dst.polar) {
        detail::extractLimitPair(scene, axId, "RLim", mr, dst.hasRLim, dst.rLo, dst.rHi);
        if (scene.hasProperty(axId, "RTickMode")
            && asciiEqualNoCase(scene.getProperty(axId, "RTickMode", mr).toString(), "manual")) {
            dst.rTicks = detail::extractVec1D(scene.getProperty(axId, "RTick", mr));
        }
        if (scene.hasProperty(axId, "ThetaTickMode")
            && asciiEqualNoCase(scene.getProperty(axId, "ThetaTickMode", mr).toString(), "manual")) {
            dst.thetaTicks = detail::extractVec1D(scene.getProperty(axId, "ThetaTick", mr));
        }
        if (scene.hasProperty(axId, "ThetaTickLabelMode")
            && asciiEqualNoCase(scene.getProperty(axId, "ThetaTickLabelMode", mr).toString(), "manual")) {
            dst.thetaTickLabels = detail::extractStringList(scene.getProperty(axId, "ThetaTickLabel", mr));
        }
        if (scene.hasProperty(axId, "ThetaDir"))
            dst.thetaClockwise = asciiEqualNoCase(scene.getProperty(axId, "ThetaDir", mr).toString(), "clockwise");
        if (scene.hasProperty(axId, "ThetaZeroLocation")) {
            dst.thetaZeroLocation = scene.getProperty(axId, "ThetaZeroLocation", mr).toString();
            dst.thetaZeroLocation.to_ascii_lower_in_place();
        }
        if (scene.hasProperty(axId, "RAxisLocationMode")
            && asciiEqualNoCase(scene.getProperty(axId, "RAxisLocationMode", mr).toString(), "manual")
            && scene.hasProperty(axId, "RAxisLocation")) {
            const keel::f64 rl = scene.getProperty(axId, "RAxisLocation", mr).toScalar();
            if (keel::is_finite(rl)) {
                dst.hasRAxisLocation = true;
                dst.rAxisLocationDeg = rl;
            }
        }
        dst.thetaGrid = !scene.hasProperty(axId, "ThetaGrid")
                        || !asciiEqualNoCase(scene.getProperty(axId, "ThetaGrid", mr).toString(), "off");
        dst.rGrid = !scene.hasProperty(axId, "RGrid")
                    || !asciiEqualNoCase(scene.getProperty(axId, "RGrid", mr).toString(), "off");
        dst.rReverse = scene.hasProperty(axId, "RDir")
                       && asciiEqualNoCase(scene.getProperty(axId, "RDir", mr).toString(), "reverse");
        dst.xGrid = dst.thetaGrid;
        dst.yGrid = dst.rGrid;
        dst.gridMajor = dst.thetaGrid || dst.rGrid;
        dst.xMinorGrid = scene.hasProperty(axId, "ThetaMinorGrid")
                           && asciiEqualNoCase(scene.getProperty(axId, "ThetaMinorGrid", mr).toString(), "on");
        dst.yMinorGrid = scene.hasProperty(axId, "RMinorGrid")
                           && asciiEqualNoCase(scene.getProperty(axId, "RMinorGrid", mr).toString(), "on");
        dst.gridMinor = dst.xMinorGrid || dst.yMinorGrid;
        if (scene.hasProperty(axId, "GridLineStyle")) {
            dst.gridLineStyle = detail::parseLineStyleStr(scene.getProperty(axId, "GridLineStyle", mr).toString());
        }
        if (scene.hasProperty(axId, "MinorGridLineStyle")) {
            dst.minorGridLineStyle = detail::parseLineStyleStr(scene.getProperty(axId, "MinorGridLineStyle", mr).toString());
        }
        if (scene.hasProperty(axId, "GridAlpha")) {
            const keel::f64 ga = scene.getProperty(axId, "GridAlpha", mr).toScalar();
            if (keel::is_finite(ga)) dst.gridAlpha = keel::clamp(ga, 0.0, 1.0);
        }
        dst.hasCustomGridStyle =
            (scene.peekExplicitProperty(axId, "GridAlpha") != nullptr) ||
            (scene.peekExplicitProperty(axId, "GridLineStyle") != nullptr) ||
            (scene.peekExplicitProperty(axId, "MinorGridLineStyle") != nullptr);
    } else {
        const NodeId xLabelId = scene.decorationId(axId, DecorationSlot::XLabel);
        const NodeId yLabelId = scene.decorationId(axId, DecorationSlot::YLabel);
        const NodeId yLabelRightId = scene.decorationId(axId, DecorationSlot::YLabelRight);
        const NodeId zLabelId = scene.decorationId(axId, DecorationSlot::ZLabel);
        const NodeId xAxisId = scene.rulerId(axId, 'x');
        const NodeId yAxisId = scene.rulerId(axId, 'y');
        const NodeId yAxisRightId = scene.rulerId(axId, 'Y');
        const AxesBoundsFlags bFlags = scene.axesBoundsFlags(axId);

        if (xLabelId != kInvalidNodeId && !asciiEqualNoCase(scene.getProperty(xLabelId, "Visible", mr).toString(), "off")) {
            dst.xlabel = detail::extractMultilineText(scene.getProperty(xLabelId, "String", mr));
            detail::projectFontStyle(scene, xLabelId, axHeightPt, dst.xlabelFont, mr);
        }
        if (yLabelId != kInvalidNodeId && !asciiEqualNoCase(scene.getProperty(yLabelId, "Visible", mr).toString(), "off")) {
            dst.ylabel = detail::extractMultilineText(scene.getProperty(yLabelId, "String", mr));
            detail::projectFontStyle(scene, yLabelId, axHeightPt, dst.ylabelFont, mr);
        }
        if (yLabelRightId != kInvalidNodeId) {
            if (!asciiEqualNoCase(scene.getProperty(yLabelRightId, "Visible", mr).toString(), "off")) {
                dst.ylabel2 = detail::extractMultilineText(scene.getProperty(yLabelRightId, "String", mr));
                detail::projectFontStyle(scene, yLabelRightId, axHeightPt, dst.ylabel2Font, mr);
            }
            dst.yyEnabled = true;
        }
        if (yAxisRightId != kInvalidNodeId) {
            dst.yyEnabled = true;
            detail::extractLimitPair(scene, yAxisRightId, "Limits", mr, dst.hasY2Lim, dst.y2Lo, dst.y2Hi);
            if (scene.hasProperty(yAxisRightId, "Scale"))
                dst.y2Log = asciiEqualNoCase(scene.getProperty(yAxisRightId, "Scale", mr).toString(), "log");
            if (detail::extractRgb(scene.getProperty(yAxisRightId, "Color", mr), dst.yRightColor))
                dst.hasYRightColor = true;
            if (yAxisId != kInvalidNodeId
                && detail::extractRgb(scene.getProperty(yAxisId, "Color", mr), dst.yLeftColor)) {
                dst.hasYLeftColor = true;
            }
        }
        if (zLabelId != kInvalidNodeId && !asciiEqualNoCase(scene.getProperty(zLabelId, "Visible", mr).toString(), "off")) {
            dst.zlabel = detail::extractMultilineText(scene.getProperty(zLabelId, "String", mr));
            detail::projectFontStyle(scene, zLabelId, axHeightPt, dst.zlabelFont, mr);
        }

        dst.xLog = asciiEqualNoCase(scene.getProperty(axId, "XScale", mr).toString(), "log");
        dst.yLog = (dst.yyEnabled && yAxisId != kInvalidNodeId)
                       ? asciiEqualNoCase(scene.getProperty(yAxisId, "Scale", mr).toString(), "log")
                       : asciiEqualNoCase(scene.getProperty(axId, "YScale", mr).toString(), "log");
        dst.xReverse = asciiEqualNoCase(scene.getProperty(axId, "XDir", mr).toString(), "reverse");
        dst.yReverse = asciiEqualNoCase(scene.getProperty(axId, "YDir", mr).toString(), "reverse");
        dst.boxOn = !asciiEqualNoCase(scene.getProperty(axId, "Box", mr).toString(), "off");
        dst.xGrid = asciiEqualNoCase(scene.getProperty(axId, "XGrid", mr).toString(), "on");
        dst.yGrid = asciiEqualNoCase(scene.getProperty(axId, "YGrid", mr).toString(), "on");
        dst.zGrid = asciiEqualNoCase(scene.getProperty(axId, "ZGrid", mr).toString(), "on");
        dst.gridMajor = dst.xGrid || dst.yGrid;
        dst.xMinorGrid = asciiEqualNoCase(scene.getProperty(axId, "XMinorGrid", mr).toString(), "on");
        dst.yMinorGrid = asciiEqualNoCase(scene.getProperty(axId, "YMinorGrid", mr).toString(), "on");
        dst.zMinorGrid = asciiEqualNoCase(scene.getProperty(axId, "ZMinorGrid", mr).toString(), "on");
        dst.gridMinor = dst.xMinorGrid || dst.yMinorGrid || dst.zMinorGrid;
        if (scene.hasProperty(axId, "GridLineStyle")) {
            dst.gridLineStyle = detail::parseLineStyleStr(scene.getProperty(axId, "GridLineStyle", mr).toString());
        }
        if (scene.hasProperty(axId, "MinorGridLineStyle")) {
            dst.minorGridLineStyle = detail::parseLineStyleStr(scene.getProperty(axId, "MinorGridLineStyle", mr).toString());
        }
        if (scene.hasProperty(axId, "GridAlpha")) {
            const keel::f64 ga = scene.getProperty(axId, "GridAlpha", mr).toScalar();
            if (keel::is_finite(ga)) dst.gridAlpha = keel::clamp(ga, 0.0, 1.0);
        }
        dst.hasCustomGridStyle =
            (scene.peekExplicitProperty(axId, "GridAlpha") != nullptr) ||
            (scene.peekExplicitProperty(axId, "GridLineStyle") != nullptr) ||
            (scene.peekExplicitProperty(axId, "MinorGridLineStyle") != nullptr);

        if (asciiEqualNoCase(scene.getProperty(axId, "DataAspectRatioMode", mr).toString(), "manual")) {
            const Value dar = scene.getProperty(axId, "DataAspectRatio", mr);
            if (dar.isNumeric() && dar.numel() >= 2) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> darv = coerce::viewDouble(dar, scratch);
                if (darv[0] > 0.0 && darv[1] > 0.0) {
                    dst.hasDataAspectRatio = true;
                    dst.dataAspectX = darv[0];
                    dst.dataAspectY = darv[1];
                    if (darv.size() >= 3 && darv[2] > 0.0)
                        dst.dataAspectZ = darv[2];
                    const bool limAuto = asciiEqualNoCase(scene.getProperty(axId, "XLimMode", mr).toString(), "auto")
                        && asciiEqualNoCase(scene.getProperty(axId, "YLimMode", mr).toString(), "auto")
                        && !asciiEqualNoCase(scene.getProperty(axId, "XLimitMethod", mr).toString(), "tight")
                        && !asciiEqualNoCase(scene.getProperty(axId, "YLimitMethod", mr).toString(), "tight");
                    const bool imageOnly = bFlags.hasImage && !bFlags.hasNonImage;
                    dst.dataAspectExpandLimits = limAuto && !imageOnly;
                }
            }
        }
        if (asciiEqualNoCase(scene.getProperty(axId, "PlotBoxAspectRatioMode", mr).toString(), "manual")) {
            const Value pbar = scene.getProperty(axId, "PlotBoxAspectRatio", mr);
            if (pbar.isNumeric() && pbar.numel() >= 2) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> pbv = coerce::viewDouble(pbar, scratch);
                if (pbv[0] > 0.0 && pbv[1] > 0.0) {
                    dst.hasPlotBoxAspectRatio = true;
                    dst.plotBoxAspectX = pbv[0];
                    dst.plotBoxAspectY = pbv[1];
                }
            }
        }

        detail::extractLimitPair(scene, axId, "XLim", mr, dst.hasXLim, dst.xLo, dst.xHi);
        if (dst.yyEnabled && yAxisId != kInvalidNodeId)
            detail::extractLimitPair(scene, yAxisId, "Limits", mr, dst.hasYLim, dst.yLo, dst.yHi);
        else
            detail::extractLimitPair(scene, axId, "YLim", mr, dst.hasYLim, dst.yLo, dst.yHi);
        const bool manualZLim = asciiEqualNoCase(scene.getProperty(axId, "ZLimMode", mr).toString(), "manual");
        if (manualZLim || bFlags.anyZ)
            detail::extractLimitPair(scene, axId, "ZLim", mr, dst.hasZLim, dst.zLo, dst.zHi);
        const bool manualCLim = scene.hasProperty(axId, "CLimMode")
            && asciiEqualNoCase(scene.getProperty(axId, "CLimMode", mr).toString(), "manual");
        if (manualCLim || bFlags.anyC)
            detail::extractLimitPair(scene, axId, "CLim", mr, dst.hasCLim, dst.cLo, dst.cHi);

        if (asciiEqualNoCase(scene.getProperty(axId, "XTickMode", mr).toString(), "manual"))
            dst.xTicks = detail::extractVec1D(scene.getProperty(axId, "XTick", mr));
        if (dst.yyEnabled && yAxisId != kInvalidNodeId) {
            if (asciiEqualNoCase(scene.getProperty(yAxisId, "TickValuesMode", mr).toString(), "manual"))
                dst.yTicks = detail::extractVec1D(scene.getProperty(yAxisId, "TickValues", mr));
        } else if (asciiEqualNoCase(scene.getProperty(axId, "YTickMode", mr).toString(), "manual")) {
            dst.yTicks = detail::extractVec1D(scene.getProperty(axId, "YTick", mr));
        }
        if (asciiEqualNoCase(scene.getProperty(axId, "ZTickMode", mr).toString(), "manual"))
            dst.zTicks = detail::extractVec1D(scene.getProperty(axId, "ZTick", mr));
        if (asciiEqualNoCase(scene.getProperty(axId, "XTickLabelMode", mr).toString(), "manual"))
            dst.xTickLabels = detail::extractStringList(scene.getProperty(axId, "XTickLabel", mr));
        if (asciiEqualNoCase(scene.getProperty(axId, "YTickLabelMode", mr).toString(), "manual"))
            dst.yTickLabels = detail::extractStringList(scene.getProperty(axId, "YTickLabel", mr));
        if (asciiEqualNoCase(scene.getProperty(axId, "ZTickLabelMode", mr).toString(), "manual"))
            dst.zTickLabels = detail::extractStringList(scene.getProperty(axId, "ZTickLabel", mr));

        if (xAxisId != kInvalidNodeId && scene.hasProperty(xAxisId, "TickLabelFormat")) {
            const keel::String fmt = scene.getProperty(xAxisId, "TickLabelFormat", mr).toString();
            if (!fmt.empty() && fmt != "%g")
                dst.xTickFormat = fmt.clone();
        }
        if (yAxisId != kInvalidNodeId && scene.hasProperty(yAxisId, "TickLabelFormat")) {
            const keel::String fmt = scene.getProperty(yAxisId, "TickLabelFormat", mr).toString();
            if (!fmt.empty() && fmt != "%g")
                dst.yTickFormat = fmt.clone();
        }
        if (scene.hasProperty(axId, "XTickLabelRotation")) {
            const keel::f64 ang = scene.getProperty(axId, "XTickLabelRotation", mr).toScalar();
            if (keel::is_finite(ang)) dst.xTickRotation = ang;
        }
        if (scene.hasProperty(axId, "YTickLabelRotation")) {
            const keel::f64 ang = scene.getProperty(axId, "YTickLabelRotation", mr).toScalar();
            if (keel::is_finite(ang)) dst.yTickRotation = ang;
        }

        if (scene.hasProperty(axId, "Clipping"))
            dst.clippingOn = !asciiEqualNoCase(scene.getProperty(axId, "Clipping", mr).toString(), "off");
        if (scene.hasProperty(axId, "Projection"))
            dst.perspective = asciiEqualNoCase(scene.getProperty(axId, "Projection", mr).toString(), "perspective");
        if (scene.hasProperty(axId, "CameraViewAngle")) {
            const keel::f64 va = scene.getProperty(axId, "CameraViewAngle", mr).toScalar();
            if (keel::is_finite(va) && va > 0.0 && va < 180.0)
                dst.camViewAngle = va;
        }

        if (scene.hasProperty(axId, "View")) {
            const Value vv = scene.getProperty(axId, "View", mr);
            if (vv.isNumeric() && vv.numel() >= 2) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> vvv = coerce::viewDouble(vv, scratch);
                dst.viewAz = vvv[0];
                dst.viewEl = vvv[1];
            }
        }
        const bool manualCamPos = scene.hasProperty(axId, "CameraPositionMode")
                                  && asciiEqualNoCase(scene.getProperty(axId, "CameraPositionMode", mr).toString(), "manual");
        const bool manualCamTgt = scene.hasProperty(axId, "CameraTargetMode")
                                  && asciiEqualNoCase(scene.getProperty(axId, "CameraTargetMode", mr).toString(), "manual");
        const bool manualCamUp = scene.hasProperty(axId, "CameraUpVectorMode")
                                 && asciiEqualNoCase(scene.getProperty(axId, "CameraUpVectorMode", mr).toString(), "manual");
        if (manualCamPos || manualCamTgt || manualCamUp) {
            dst.hasExplicitCamera = true;
            auto readVec3 = [&](keel::StringRef prop, keel::f64 outV[3]) {
                if (!scene.hasProperty(axId, prop)) return;
                const Value v = scene.getProperty(axId, prop, mr);
                if (v.isNumeric() && v.numel() >= 3) {
                    keel::ArenaTemp scratch = keel::get_scratch(mr);
                    const auto dv = coerce::viewDouble(v, scratch);
                    outV[0] = dv[0]; outV[1] = dv[1]; outV[2] = dv[2];
                }
            };
            readVec3("CameraPosition", dst.camPos);
            readVec3("CameraTarget", dst.camTarget);
            readVec3("CameraUpVector", dst.camUp);
        }
        projectColormap(scene, axId, dst, mr);
    }

    // Project ColorBar (if attached to this axes)
    const NodeId cbId = scene.decorationId(axId, DecorationSlot::ColorBar);
    if (cbId != kInvalidNodeId) {
        const bool cbVis = !asciiEqualNoCase(scene.getProperty(cbId, "Visible", mr).toString(), "off");
        if (cbVis) {
            dst.colorbarLocation = scene.getProperty(cbId, "Location", mr).toString();
            dst.colorbarLocation.to_ascii_lower_in_place();
            if (dst.colorbarLocation.empty())
                dst.colorbarLocation = keel::String::from("eastoutside");
            detail::projectFontStyle(scene, cbId, axHeightPt, dst.colorbarFont, mr);
            if (scene.hasProperty(cbId, "TicksMode")
                && asciiEqualNoCase(scene.getProperty(cbId, "TicksMode", mr).toString(), "manual")
                && scene.hasProperty(cbId, "Ticks")) {
                dst.colorbarTicks = detail::extractVec1D(scene.getProperty(cbId, "Ticks", mr));
            }
            if (scene.hasProperty(cbId, "TickLabelsMode")
                && asciiEqualNoCase(scene.getProperty(cbId, "TickLabelsMode", mr).toString(), "manual")
                && scene.hasProperty(cbId, "TickLabels")) {
                dst.colorbarTickLabels = detail::extractStringList(scene.getProperty(cbId, "TickLabels", mr));
            }
            if (scene.hasProperty(cbId, "TickDirection")) {
                dst.colorbarTickDirection = scene.getProperty(cbId, "TickDirection", mr).toString();
                dst.colorbarTickDirection.to_ascii_lower_in_place();
            }
            const NodeId cbLblId = scene.decorationId(cbId, DecorationSlot::XLabel);
            if (cbLblId != kInvalidNodeId) {
                dst.colorbarLabel = detail::extractMultilineText(scene.getProperty(cbLblId, "String", mr));
                if (!dst.colorbarLabel.empty()) {
                    detail::projectFontStyle(scene, cbLblId, axHeightPt, dst.colorbarLabelFont, mr);
                    if (const Value *rv = scene.peekExplicitProperty(cbLblId, "Rotation");
                        rv && rv->isNumeric() && rv->numel() >= 1) {
                        keel::ArenaTemp scratch = keel::get_scratch(mr);
                        const keel::f64 rot = coerce::viewDouble(*rv, scratch)[0];
                        if (keel::is_finite(rot)) {
                            dst.colorbarLabelRotation = rot;
                            dst.hasColorbarLabelRotation = true;
                        }
                    }
                }
            }
        }
    }


    detail::projectDatasetList(scene, axId, axHeightPt, dst, mr);

    // Project Legend (if attached to this axes).
    const NodeId lgId = scene.decorationId(axId, DecorationSlot::Legend);
    if (lgId != kInvalidNodeId) {
        dst.legendVisible = !asciiEqualNoCase(scene.getProperty(lgId, "Visible", mr).toString(), "off");
        dst.legendBoxOn = !asciiEqualNoCase(scene.getProperty(lgId, "Box", mr).toString(), "off");
        dst.legendLocation = scene.getProperty(lgId, "Location", mr).toString();
        dst.legendLocation.to_ascii_lower_in_place();
        detail::projectFontStyle(scene, lgId, axHeightPt, dst.legendFont, mr);

        keel::Array<keel::String> explicitLabels = detail::extractStringList(scene.getProperty(lgId, "String", mr));
        for (keel::usize k = 0; k < explicitLabels.size(); ++k) {
            if (!explicitLabels[k].empty())
                dst.legendLabels.push_back(keel::move(explicitLabels[k]));
        }
        // Auto-collect DisplayName from visible, handle-visible chart children.
        if (dst.legendLabels.empty()) {
            for (keel::usize d = 0; d < dst.datasets.size(); ++d) {
                const RenderDataset &ds = dst.datasets[d];
                if (!ds.visible || !ds.handleVisible || ds.kind == RenderChartKind::Text
                    || ds.kind == RenderChartKind::ImageIndexed || ds.kind == RenderChartKind::ImageRgb)
                    continue;
                if (!ds.label.empty())
                    dst.legendLabels.push_back(ds.label.clone());
            }
        }
    }
}

void projectFigureAnnotation(const GraphicsScene &scene, NodeId cid,
                             keel::f64 figHeightPt, FigureState &out, keel::Allocator *mr)
{
    if (scene.classOf(cid) != ClassId::TextBox)
        return;
    if (asciiEqualNoCase(scene.getProperty(cid, "Visible", mr).toString(), "off"))
        return;
    const Value pos = scene.getProperty(cid, "Position", mr);
    if (!pos.isNumeric() || pos.numel() < 4)
        return;
    RenderAnnotation an;
    an.type = keel::String::from("textbox");
    if (scene.hasProperty(cid, "Tag")) {
        const Value tv = scene.getProperty(cid, "Tag", mr);
        if (tv.isText()) {
            keel::String tag = tv.toString();
            tag.to_ascii_lower_in_place();
            if (tag == "textbox" || tag == "rectangle" || tag == "ellipse" ||
                tag == "line" || tag == "arrow" || tag == "textarrow") {
                an.type = keel::move(tag);
            }
        }
    }
    {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> pv = coerce::viewDouble(pos, scratch);
        an.x1 = pv[0];
        an.y1 = pv[1];
        an.x2 = an.x1 + pv[2];
        an.y2 = an.y1 + pv[3];
    }
    if (scene.hasProperty(cid, "String"))
        an.text = detail::extractMultilineText(scene.getProperty(cid, "String", mr));
    an.fontSize = detail::bridgeFontSizeInPoints(scene, cid, figHeightPt, mr);
    if (scene.hasProperty(cid, "FontName")) {
        const Value fn = scene.getProperty(cid, "FontName", mr);
        if (fn.isText()) an.fontName = fn.toString();
    }
    if (scene.hasProperty(cid, "FontWeight")) {
        const Value fw = scene.getProperty(cid, "FontWeight", mr);
        an.fontBold = fw.isText() && asciiEqualNoCase(fw.toString(), "bold");
    }
    if (scene.hasProperty(cid, "FontAngle")) {
        const Value fa = scene.getProperty(cid, "FontAngle", mr);
        an.fontItalic = fa.isText() && asciiEqualNoCase(fa.toString(), "italic");
    }
    if (scene.hasProperty(cid, "LineWidth")) {
        const keel::f64 lw = scene.getProperty(cid, "LineWidth", mr).toScalar();
        if (keel::is_finite(lw) && lw > 0.0)
            an.lineWidth = lw;
    }
    if (scene.hasProperty(cid, "EdgeColor")) {
        const Value ec = scene.getProperty(cid, "EdgeColor", mr);
        if (ec.isText() && asciiEqualNoCase(ec.toString(), "none"))
            an.hasEdge = false;
        else
            an.hasEdge = detail::extractRgb(ec, an.color);
    }
    if ((an.type == "line" || an.type == "arrow" || an.type == "textarrow")
        && scene.hasProperty(cid, "Color")) {
        RenderRgb lcol;
        if (detail::extractRgb(scene.getProperty(cid, "Color", mr), lcol))
            an.color = lcol;
    }
    if (scene.hasProperty(cid, "BackgroundColor"))
        an.hasFaceColor = detail::extractRgb(scene.getProperty(cid, "BackgroundColor", mr), an.faceColor);
    if (scene.hasProperty(cid, "HorizontalAlignment")) {
        const Value hv = scene.getProperty(cid, "HorizontalAlignment", mr);
        if (hv.isText()) {
            const keel::String ha = hv.toString();
            if (asciiEqualNoCase(ha, "center")) an.halign = RenderHAlign::Center;
            else if (asciiEqualNoCase(ha, "right")) an.halign = RenderHAlign::Right;
            else an.halign = RenderHAlign::Left;
        }
    }
    if (scene.hasProperty(cid, "VerticalAlignment")) {
        const Value vv = scene.getProperty(cid, "VerticalAlignment", mr);
        if (vv.isText()) {
            const keel::String va = vv.toString();
            if (asciiEqualNoCase(va, "top")) an.valign = RenderVAlign::Top;
            else if (asciiEqualNoCase(va, "bottom")) an.valign = RenderVAlign::Bottom;
            else an.valign = RenderVAlign::Middle;
        }
    }
    out.annotations.push_back(keel::move(an));
}

void projectHeatmapChart(const GraphicsScene &scene, NodeId hmId, NodeId figId,
                         keel::f64 figHeight, RenderAxes &dst, keel::Allocator *mr)
{
    keel::unused(figHeight);
    dst.boxOn = true;
    dst.yReverse = true;
    dst.hasPosition = true;
    dst.posLeft = 0.14; dst.posBottom = 0.14; dst.posWidth = 0.70; dst.posHeight = 0.74;
    if (scene.hasProperty(hmId, "Position")) {
        const Value pos = scene.getProperty(hmId, "Position", mr);
        if (pos.isNumeric() && pos.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto pv = coerce::viewDouble(pos, scratch);
            dst.posLeft = pv[0]; dst.posBottom = pv[1]; dst.posWidth = pv[2]; dst.posHeight = pv[3];
        }
    }
    if (scene.hasProperty(hmId, "Title")) dst.title = detail::extractMultilineText(scene.getProperty(hmId, "Title", mr));
    if (scene.hasProperty(hmId, "XLabel")) dst.xlabel = detail::extractMultilineText(scene.getProperty(hmId, "XLabel", mr));
    if (scene.hasProperty(hmId, "YLabel")) dst.ylabel = detail::extractMultilineText(scene.getProperty(hmId, "YLabel", mr));
    const Value cbv = scene.hasProperty(hmId, "ColorbarVisible") ? scene.getProperty(hmId, "ColorbarVisible", mr) : Value();
    const bool cbVis = !cbv.isText() || !asciiEqualNoCase(cbv.toString(), "off");
    if (cbVis) dst.colorbarLocation = keel::String::from("eastoutside");
    projectColormap(scene, hmId, dst, mr);
    if (dst.customColormap.empty() && dst.colormapName.empty())
        projectColormap(scene, figId, dst, mr);

    const Value cd = scene.hasProperty(hmId, "ColorData") ? scene.getProperty(hmId, "ColorData", mr) : Value();
    const keel::usize rows = cd.dims().rows();
    const keel::usize cols = cd.dims().cols();
    if (rows == 0 || cols == 0) return;

    dst.hasXLim = true; dst.xLo = 0.5; dst.xHi = keel::as<keel::f64>(cols) + 0.5;
    dst.hasYLim = true; dst.yLo = 0.5; dst.yHi = keel::as<keel::f64>(rows) + 0.5;
    if (cols <= 48) {
        for (keel::usize c = 0; c < cols; ++c) dst.xTicks.push_back(keel::as<keel::f64>(c + 1));
        if (scene.hasProperty(hmId, "XDisplayLabels"))
            dst.xTickLabels = detail::extractStringList(scene.getProperty(hmId, "XDisplayLabels", mr));
    }
    if (rows <= 48) {
        for (keel::usize r = 0; r < rows; ++r) dst.yTicks.push_back(keel::as<keel::f64>(r + 1));
        if (scene.hasProperty(hmId, "YDisplayLabels"))
            dst.yTickLabels = detail::extractStringList(scene.getProperty(hmId, "YDisplayLabels", mr));
    }

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const auto cdv = coerce::viewDouble(cd, scratch);
    keel::f64 lo = keel::Limits<keel::f64>::infinity();
    keel::f64 hi = -keel::Limits<keel::f64>::infinity();
    if (scene.hasProperty(hmId, "ColorLimits")) {
        const Value cl = scene.getProperty(hmId, "ColorLimits", mr);
        if (cl.isNumeric() && cl.numel() >= 2) {
            const auto clv = coerce::viewDouble(cl, scratch);
            if (keel::is_finite(clv[0]) && keel::is_finite(clv[1]) && clv[1] > clv[0]) {
                lo = clv[0]; hi = clv[1];
            }
        }
    }
    if (!keel::is_finite(lo) || !keel::is_finite(hi) || !(hi > lo)) {
        lo = keel::Limits<keel::f64>::infinity();
        hi = -keel::Limits<keel::f64>::infinity();
        for (keel::usize k = 0; k < rows * cols; ++k) {
            if (keel::is_finite(cdv[k])) { lo = keel::min(lo, cdv[k]); hi = keel::max(hi, cdv[k]); }
        }
        if (!keel::is_finite(lo) || !keel::is_finite(hi)) { lo = 0.0; hi = 1.0; }
        if (!(hi > lo)) hi = lo + 1.0;
    }
    dst.hasCLim = true; dst.cLo = lo; dst.cHi = hi;

    RenderDataset ds;
    ds.kind = RenderChartKind::ImageIndexed;
    ds.imageRows = rows;
    ds.imageCols = cols;
    ds.cmin = lo;
    ds.cmax = hi;
    ds.imagePixels.resize(rows * cols, 255u);
    const keel::f64 span = hi - lo;
    for (keel::usize r = 0; r < rows; ++r) {
        for (keel::usize c = 0; c < cols; ++c) {
            const keel::f64 v = cdv[r + c * rows];
            ds.imagePixels[c * rows + r] = !keel::is_finite(v)
                ? 255u
                : keel::as<keel::u8>(keel::clamp(keel::round_i64(((v - lo) / span) * 254.0), keel::i64(0), keel::i64(254)));
        }
    }
    dst.datasets.push_back(keel::move(ds));

    const bool cellLblVis = !scene.hasProperty(hmId, "CellLabelVisible") ||
        !asciiEqualNoCase(scene.getProperty(hmId, "CellLabelVisible", mr).toString(), "off");
    if (cellLblVis && rows <= 24 && cols <= 24) {
        for (keel::usize r = 0; r < rows; ++r) {
            for (keel::usize c = 0; c < cols; ++c) {
                const keel::f64 v = cdv[r + c * rows];
                if (!keel::is_finite(v)) continue;
                RenderDataset txt;
                txt.kind = RenderChartKind::Text;
                txt.handleVisible = false;
                txt.x.push_back(keel::as<keel::f64>(c + 1));
                txt.y.push_back(keel::as<keel::f64>(r + 1));
                char buf[32];
                txt.label = keel::String::from(keel::format_f64_general_to(v, 3, buf));
                txt.fontSize = (rows > 12 || cols > 12) ? 7.5 : 9.0;
                txt.halign = RenderHAlign::Center;
                txt.valign = RenderVAlign::Middle;
                const keel::f64 t = keel::clamp((v - lo) / span, 0.0, 1.0);
                txt.color = (t < 0.45) ? RenderRgb(245, 248, 252) : RenderRgb(20, 24, 30);
                txt.hasColor = true;
                dst.datasets.push_back(keel::move(txt));
            }
        }
    }
}

} // anonymous namespace

bool projectSceneFigureToRenderState(const GraphicsScene &scene, NodeId figId,
                                     FigureState &out, keel::Allocator *mr)
{
    if (scene.classOf(figId) != ClassId::Figure)
        return false;

    auto *res = mr ? mr : scene.allocator();
    out = FigureState{};
    const keel::i32 figNum = scene.figureNumber(figId);
    out.id = figNum > 0 ? figNum : 1;

    if (scene.hasProperty(figId, "Position")) {
        const Value fpos = scene.getProperty(figId, "Position", res);
        if (fpos.isNumeric() && fpos.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> fpv = coerce::viewDouble(fpos, scratch);
            const keel::f64 fw = fpv[2];
            const keel::f64 fh = fpv[3];
            if (fw > 0.0 && fh > 0.0) {
                out.figWidth = fw;
                out.figHeight = fh;
            }
        }
    }
    const keel::f64 figHeightPt = keel::max(1.0, out.figHeight) * (72.0 / 96.0);
    if (scene.hasProperty(figId, "Color"))
        detail::extractRgb(scene.getProperty(figId, "Color", res), out.bgColor);
    const NodeId figTitleId = scene.decorationId(figId, DecorationSlot::Title);
    if (figTitleId != kInvalidNodeId && !asciiEqualNoCase(scene.getProperty(figTitleId, "Visible", res).toString(), "off")) {
        out.superTitle = detail::extractMultilineText(scene.getProperty(figTitleId, "String", res));
        const keel::f64 fs = detail::bridgeFontSizeInPoints(scene, figTitleId, figHeightPt, res);
        out.superTitleFontSize = (fs > 0.0 && keel::is_finite(fs)) ? fs : 14.0;
        out.superTitleBold = asciiEqualNoCase(scene.getProperty(figTitleId, "FontWeight", res).toString(), "bold");
        out.superTitleItalic = scene.hasProperty(figTitleId, "FontAngle")
                               && asciiEqualNoCase(scene.getProperty(figTitleId, "FontAngle", res).toString(), "italic");
        if (scene.hasProperty(figTitleId, "FontName"))
            out.superTitleFontName = scene.getProperty(figTitleId, "FontName", res).toString();
        out.superTitleFromTiled = false;
    }

    keel::Array<NodeId> axList(res);
    const keel::ArrayRef<NodeId> figKids = scene.childIds(figId);
    for (keel::usize i = 0; i < figKids.size(); ++i) {
        const NodeId cid = figKids[i];
        if (!scene.hasNode(cid)) continue;
        const ClassId childCls = scene.classOf(cid);
        if (childCls == ClassId::Axes || childCls == ClassId::PolarAxes || childCls == ClassId::HeatmapChart) {
            axList.push_back(cid);
        } else if (childCls == ClassId::TiledChartLayout) {
            const NodeId tlTitleId = scene.decorationId(cid, DecorationSlot::Title);
            if (out.superTitle.empty() && tlTitleId != kInvalidNodeId &&
                !asciiEqualNoCase(scene.getProperty(tlTitleId, "Visible", res).toString(), "off")) {
                out.superTitle = detail::extractMultilineText(scene.getProperty(tlTitleId, "String", res));
                if (!out.superTitle.empty()) {
                    const bool hasCustomFs = scene.peekExplicitProperty(tlTitleId, "FontSize") != nullptr;
                    const keel::f64 fs = hasCustomFs ? detail::bridgeFontSizeInPoints(scene, tlTitleId, figHeightPt, res)
                                                     : layout::kTiledTitleDefaultPt;
                    out.superTitleFontSize = (fs > 0.0 && keel::is_finite(fs)) ? fs : layout::kTiledTitleDefaultPt;
                    out.superTitleBold = asciiEqualNoCase(scene.getProperty(tlTitleId, "FontWeight", res).toString(), "bold");
                    out.superTitleItalic = scene.hasProperty(tlTitleId, "FontAngle")
                                           && asciiEqualNoCase(scene.getProperty(tlTitleId, "FontAngle", res).toString(), "italic");
                    if (scene.hasProperty(tlTitleId, "FontName"))
                        out.superTitleFontName = scene.getProperty(tlTitleId, "FontName", res).toString();
                    out.superTitleFromTiled = true;
                }
            }
            const keel::ArrayRef<NodeId> tlKids = scene.childIds(cid);
            for (keel::usize j = 0; j < tlKids.size(); ++j) {
                const NodeId tcid = tlKids[j];
                const ClassId tcCls = scene.classOf(tcid);
                if (tcCls == ClassId::Axes || tcCls == ClassId::PolarAxes || tcCls == ClassId::HeatmapChart) {
                    axList.push_back(tcid);
                }
            }
        } else if (childCls == ClassId::TextBox) {
            projectFigureAnnotation(scene, cid, figHeightPt, out, res);
        }
    }

    if (axList.empty()) {
        out.axes.push_back(RenderAxes{});
        return true;
    }

    for (keel::usize k = 0; k < axList.size(); ++k) {
        RenderAxes st;
        if (scene.classOf(axList[k]) == ClassId::HeatmapChart) {
            projectHeatmapChart(scene, axList[k], figId, out.figHeight, st, res);
        } else {
            projectOneAxes(scene, axList[k], out.figHeight, st, res);
        }
        if (st.customColormap.empty())
            projectColormap(scene, figId, st, res);
        out.axes.push_back(keel::move(st));
    }
    return true;
}

} // namespace numkit::gfx
