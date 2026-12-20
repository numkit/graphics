// src/graphics/scene_render_datasets.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include "bridge/bridge_internal.hpp"
#include "common/layout_metrics.hpp"
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx::detail {

void projectDatasetStyle(const GraphicsScene &scene, NodeId cid,
                         RenderDataset &ds, keel::Allocator *mr)
{
    RenderRgb col;
    if (scene.hasProperty(cid, "Color") && extractRgb(scene.getProperty(cid, "Color", mr), col)) {
        ds.color = col;
        ds.hasColor = true;
    } else if (scene.hasProperty(cid, "FaceColor") && extractRgb(scene.getProperty(cid, "FaceColor", mr), col)) {
        ds.color = col;
        ds.hasColor = true;
    } else if (scene.hasProperty(cid, "CData")) {
        const Value cd = scene.getProperty(cid, "CData", mr);
        if (cd.isNumeric() && cd.numel() == 3 && extractRgb(cd, col)) {
            ds.color = col;
            ds.hasColor = true;
        } else if (scene.hasProperty(cid, "MarkerEdgeColor")
                   && extractRgb(scene.getProperty(cid, "MarkerEdgeColor", mr), col)) {
            ds.color = col;
            ds.hasColor = true;
        }
    }

    if (scene.hasProperty(cid, "LineStyle")) {
        const keel::String ls = scene.getProperty(cid, "LineStyle", mr).toString();
        if (!ls.empty())
            ds.lineStyle = parseLineStyleStr(ls);
    }

    if (scene.hasProperty(cid, "Marker")) {
        const keel::String mk = scene.getProperty(cid, "Marker", mr).toString();
        if (!mk.empty() && !asciiEqualNoCase(mk, "none"))
            ds.marker = mk.clone();
    }

    if (scene.hasProperty(cid, "MarkerFaceColor")) {
        const Value mfc = scene.getProperty(cid, "MarkerFaceColor", mr);
        if (extractRgb(mfc, col)) {
            ds.markerFaceColor = col;
            ds.hasMarkerFaceColor = true;
        } else if (mfc.isText()) {
            const keel::String s = mfc.toString();
            if (asciiEqualNoCase(s, "auto"))
                ds.markerFaceAuto = true;
            else if (asciiEqualNoCase(s, "flat"))
                ds.markerFaceFlat = true;
        }
    }

    if (scene.hasProperty(cid, "MarkerEdgeColor")) {
        const Value mec = scene.getProperty(cid, "MarkerEdgeColor", mr);
        if (extractRgb(mec, col)) {
            ds.markerEdgeColor = col;
            ds.hasMarkerEdgeColor = true;
        } else if (mec.isText()) {
            const keel::String s = mec.toString();
            if (asciiEqualNoCase(s, "none"))
                ds.markerEdgeNone = true;
            else if (asciiEqualNoCase(s, "flat"))
                ds.markerEdgeFlat = true;
        }
    }

    if (scene.hasProperty(cid, "FaceColor")) {
        const Value fc = scene.getProperty(cid, "FaceColor", mr);
        if (extractRgb(fc, col)) {
            ds.faceColor = col;
            ds.hasFaceColor = true;
        } else if (fc.isText()) {
            const keel::String s = fc.toString();
            if (asciiEqualNoCase(s, "none"))
                ds.faceNone = true;
            else if (asciiEqualNoCase(s, "flat"))
                ds.faceFlat = true;
            else if (asciiEqualNoCase(s, "interp"))
                ds.faceInterp = true;
        }
    }
    if (scene.hasProperty(cid, "EdgeColor")) {
        const Value ec = scene.getProperty(cid, "EdgeColor", mr);
        if (extractRgb(ec, col)) {
            ds.edgeColor = col;
            ds.hasEdgeColor = true;
        } else if (ec.isText()) {
            const keel::String s = ec.toString();
            if (asciiEqualNoCase(s, "none"))
                ds.edgeNone = true;
            else if (asciiEqualNoCase(s, "flat") || asciiEqualNoCase(s, "interp"))
                ds.edgeFlat = true;
        }
    }
    if (scene.hasProperty(cid, "FaceAlpha")) {
        const Value fa = scene.getProperty(cid, "FaceAlpha", mr);
        if (fa.isScalar())
            ds.faceAlpha = fa.toScalar();
    }
    if (scene.hasProperty(cid, "BinWidth")) {
        const Value bw = scene.getProperty(cid, "BinWidth", mr);
        if (bw.isScalar())
            ds.binWidth = bw.toScalar();
    }
}


void projectDatasetList(const GraphicsScene &scene, NodeId axId,
                        keel::f64 axHeightPt, RenderAxes &dst,
                        keel::Allocator *mr)
{
    const keel::ArrayRef<NodeId> kids = scene.childIds(axId);
    for (keel::usize i = 0; i < kids.size(); ++i) {
        const NodeId cid = kids[i];
        if (!scene.hasNode(cid)) continue;

        RenderDataset ds;
        ds.visible = !asciiEqualNoCase(scene.getProperty(cid, "Visible", mr).toString(), "off");
        if (scene.hasProperty(cid, "HandleVisibility"))
            ds.handleVisible = !asciiEqualNoCase(scene.getProperty(cid, "HandleVisibility", mr).toString(), "off");
        if (scene.hasProperty(cid, "DisplayName"))
            ds.label = scene.getProperty(cid, "DisplayName", mr).toString();
        if (scene.hasProperty(cid, "LineWidth"))
            ds.lineWidth = scene.getProperty(cid, "LineWidth", mr).toScalar();
        if (scene.hasProperty(cid, "MarkerSize"))
            ds.markerSize = scene.getProperty(cid, "MarkerSize", mr).toScalar();
        if (scene.rulerAxisOf(cid) == 'Y')
            ds.rightYAxis = true;
        projectDatasetStyle(scene, cid, ds, mr);

        switch (scene.classOf(cid)) {
        case ClassId::Line:
        case ClassId::FunctionLine:
        case ClassId::ParameterizedFunctionLine: {
            ds.kind = RenderChartKind::Line;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            const Value zd = scene.hasProperty(cid, "ZData") ? scene.getProperty(cid, "ZData", mr) : Value();
            if (!zd.isEmpty()) {
                ds.kind = RenderChartKind::Plot3;
                ds.z = extractVec1D(zd);
            }
            break;
        }
        case ClassId::ConstantLine: {
            ds.kind = RenderChartKind::Line;
            ds.isConstantLine = true;
            const keel::f64 val = scene.hasProperty(cid, "Value")
                                      ? scene.getProperty(cid, "Value", mr).toScalar()
                                      : 0.0;
            const keel::String ia = scene.hasProperty(cid, "InterceptAxis")
                                        ? scene.getProperty(cid, "InterceptAxis", mr).toString()
                                        : keel::String::from("x");
            ds.constantLineY = asciiEqualNoCase(ia, "y");
            if (ds.constantLineY) {
                ds.x.push_back(dst.hasXLim ? dst.xLo : 0.0);
                ds.x.push_back(dst.hasXLim ? dst.xHi : 1.0);
                ds.y.push_back(val);
                ds.y.push_back(val);
            } else {
                ds.x.push_back(val);
                ds.x.push_back(val);
                ds.y.push_back(dst.hasYLim ? dst.yLo : 0.0);
                ds.y.push_back(dst.hasYLim ? dst.yHi : 1.0);
            }
            if (scene.hasProperty(cid, "Label"))
                ds.constantLineLabel = extractMultilineText(scene.getProperty(cid, "Label", mr));
            ds.halign = RenderHAlign::Right;
            if (scene.hasProperty(cid, "LabelHorizontalAlignment")) {
                const keel::String ha = scene.getProperty(cid, "LabelHorizontalAlignment", mr).toString();
                if (asciiEqualNoCase(ha, "left")) ds.halign = RenderHAlign::Left;
                else if (asciiEqualNoCase(ha, "center")) ds.halign = RenderHAlign::Center;
                else ds.halign = RenderHAlign::Right;
            }
            ds.valign = RenderVAlign::Top;
            if (scene.hasProperty(cid, "LabelVerticalAlignment")) {
                const keel::String va = scene.getProperty(cid, "LabelVerticalAlignment", mr).toString();
                if (asciiEqualNoCase(va, "middle")) ds.valign = RenderVAlign::Middle;
                else if (asciiEqualNoCase(va, "bottom")) ds.valign = RenderVAlign::Bottom;
                else ds.valign = RenderVAlign::Top;
            }
            ds.fontSize = bridgeFontSizeInPoints(scene, cid, axHeightPt, mr);
            if (scene.hasProperty(cid, "FontName"))
                ds.fontName = scene.getProperty(cid, "FontName", mr).toString();
            if (scene.hasProperty(cid, "FontWeight"))
                ds.fontBold = asciiEqualNoCase(scene.getProperty(cid, "FontWeight", mr).toString(), "bold");
            if (scene.hasProperty(cid, "FontAngle"))
                ds.fontItalic = asciiEqualNoCase(scene.getProperty(cid, "FontAngle", mr).toString(), "italic");
            if (scene.hasProperty(cid, "LabelColorMode")
                && asciiEqualNoCase(scene.getProperty(cid, "LabelColorMode", mr).toString(), "manual")
                && scene.hasProperty(cid, "LabelColor")) {
                RenderRgb lcol;
                if (extractRgb(scene.getProperty(cid, "LabelColor", mr), lcol)) {
                    ds.labelColor = lcol;
                    ds.hasLabelColor = true;
                }
            }
            break;
        }
        case ClassId::Scatter: {
            ds.kind = RenderChartKind::Scatter;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            if (scene.hasProperty(cid, "SizeData"))
                ds.sizes = extractVec1D(scene.getProperty(cid, "SizeData", mr));
            if (scene.hasProperty(cid, "CData")) {
                const Value cd = scene.getProperty(cid, "CData", mr);
                const keel::usize nPts = keel::min(ds.x.size(), ds.y.size());
                if (cd.isNumeric() && !cd.isEmpty() && nPts > 0) {
                    if (cd.dims().rows() == nPts && cd.dims().cols() == 3 && nPts > 1) {
                        ds.cdataCols = 3;
                        ds.cdata.resize(nPts * 3);
                        keel::ArenaTemp scratch = keel::get_scratch(mr);
                        const keel::ArrayRef<keel::f64> cdv = coerce::viewDouble(cd, scratch);
                        for (keel::usize r = 0; r < nPts; ++r) {
                            ds.cdata[r * 3 + 0] = cdv[r + 0 * nPts];
                            ds.cdata[r * 3 + 1] = cdv[r + 1 * nPts];
                            ds.cdata[r * 3 + 2] = cdv[r + 2 * nPts];
                        }
                    } else if (cd.numel() == nPts
                               && !(cd.dims().rows() == 1 && cd.dims().cols() == 3 && nPts == 3)) {
                        ds.cdataCols = 1;
                        ds.cdata = extractVec1D(cd);
                    }
                }
            }
            break;
        }
        case ClassId::Bar: {
            ds.kind = RenderChartKind::Bar;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            if (scene.hasProperty(cid, "BarWidth")) {
                const keel::f64 bw = scene.getProperty(cid, "BarWidth", mr).toScalar();
                if (keel::is_finite(bw) && bw > 0.0)
                    ds.barWidth = bw;
            }
            if (scene.hasProperty(cid, "BarLayout"))
                ds.barStacked = asciiEqualNoCase(scene.getProperty(cid, "BarLayout", mr).toString(), "stacked");
            if (scene.hasProperty(cid, "Horizontal"))
                ds.barHorizontal = asciiEqualNoCase(scene.getProperty(cid, "Horizontal", mr).toString(), "on");
            if (scene.hasProperty(cid, "BaseValue")) {
                const keel::f64 bv = scene.getProperty(cid, "BaseValue", mr).toScalar();
                if (keel::is_finite(bv))
                    ds.baseValue = bv;
            }
            break;
        }
        case ClassId::Surface: {
            ds.kind = RenderChartKind::Surface;
            const Value xv = scene.getProperty(cid, "XData", mr);
            const Value yv = scene.getProperty(cid, "YData", mr);
            if (xv.isNumeric() && xv.dims().rows() > 1 && xv.dims().cols() > 1)
                extractMat2DRowMajor(xv, ds.x, ds.xRows, ds.xCols);
            else
                ds.x = extractVec1D(xv);
            if (yv.isNumeric() && yv.dims().rows() > 1 && yv.dims().cols() > 1)
                extractMat2DRowMajor(yv, ds.y, ds.yRows, ds.yCols);
            else
                ds.y = extractVec1D(yv);
            extractMat2DRowMajor(scene.getProperty(cid, "ZData", mr), ds.z, ds.zRows, ds.zCols);
            if (scene.hasProperty(cid, "CData")) {
                const Value cv = scene.getProperty(cid, "CData", mr);
                if (cv.isNumeric() && !cv.isEmpty()
                    && cv.dims().rows() == ds.zRows && cv.dims().cols() == ds.zCols) {
                    keel::usize cRows = 0, cCols = 0;
                    extractMat2DRowMajor(cv, ds.cdata, cRows, cCols);
                    ds.cdataCols = 1;
                    keel::f64 clo = +keel::kInf, chi = -keel::kInf;
                    for (keel::f64 v : ds.cdata) {
                        if (keel::is_finite(v)) {
                            clo = keel::min(clo, v);
                            chi = keel::max(chi, v);
                        }
                    }
                    if (keel::is_finite(clo) && keel::is_finite(chi)) {
                        ds.cmin = clo;
                        ds.cmax = (chi > clo) ? chi : (clo + 1.0);
                    }
                }
            }
            break;
        }
        case ClassId::Patch: {
            ds.kind = RenderChartKind::Polygon;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            break;
        }
        case ClassId::Quiver: {
            ds.kind = RenderChartKind::Quiver;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            ds.u = extractVec1D(scene.getProperty(cid, "UData", mr));
            ds.v = extractVec1D(scene.getProperty(cid, "VData", mr));
            if (scene.hasProperty(cid, "AutoScale"))
                ds.quiverAutoScale = !asciiEqualNoCase(scene.getProperty(cid, "AutoScale", mr).toString(), "off");
            if (scene.hasProperty(cid, "AutoScaleFactor")) {
                const keel::f64 af = scene.getProperty(cid, "AutoScaleFactor", mr).toScalar();
                if (keel::is_finite(af) && af > 0.0)
                    ds.quiverAutoScaleFactor = af;
            }
            break;
        }
        case ClassId::Contour: {
            ds.kind = RenderChartKind::Contour;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            extractMat2DRowMajor(scene.getProperty(cid, "ZData", mr), ds.z, ds.zRows, ds.zCols);
            if (scene.hasProperty(cid, "LevelList"))
                ds.levels = extractVec1D(scene.getProperty(cid, "LevelList", mr));
            if (scene.hasProperty(cid, "FaceColor")) {
                const Value fc = scene.getProperty(cid, "FaceColor", mr);
                if (fc.isNumeric() || (fc.isText() && !asciiEqualNoCase(fc.toString(), "none")))
                    ds.contourFilled = true;
            }
            break;
        }
        case ClassId::Stem: {
            ds.kind = RenderChartKind::Stem;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            break;
        }
        case ClassId::ErrorBar: {
            ds.kind = RenderChartKind::ErrorBar;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            ds.eNeg = extractVec1D(scene.getProperty(cid, "YNegativeDelta", mr));
            ds.ePos = extractVec1D(scene.getProperty(cid, "YPositiveDelta", mr));
            break;
        }
        case ClassId::Histogram: {
            ds.kind = RenderChartKind::Histogram;
            const Value edges = scene.getProperty(cid, "BinEdges", mr);
            const Value vals = scene.getProperty(cid, "Values", mr);
            const keel::usize nb = vals.numel();
            ds.x.resize(nb);
            {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> ev = coerce::viewDouble(edges, scratch);
                for (keel::usize k = 0; k < nb && k + 1 < ev.size(); ++k)
                    ds.x[k] = 0.5 * (ev[k] + ev[k + 1]);
                if (!(ds.binWidth > 0.0) && ev.size() >= 2)
                    ds.binWidth = keel::abs(ev[1] - ev[0]);
            }
            ds.y = extractVec1D(vals);
            break;
        }
        case ClassId::Area: {
            ds.kind = RenderChartKind::Area;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            if (scene.hasProperty(cid, "BaseValue")) {
                const keel::f64 bv = scene.getProperty(cid, "BaseValue", mr).toScalar();
                if (keel::is_finite(bv))
                    ds.baseValue = bv;
            }
            break;
        }
        case ClassId::Image: {
            const Value cd = scene.getProperty(cid, "CData", mr);
            const keel::usize rows = cd.dims().rows();
            const keel::usize cols = cd.dims().cols();
            ds.imageRows = rows;
            ds.imageCols = cols;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            if (cd.dims().ndim() >= 3 && cd.dims().dim(2) == 3 && rows > 0 && cols > 0) {
                ds.kind = RenderChartKind::ImageRgb;
                const keel::usize plane = rows * cols;
                const bool isU8 = (cd.type() == ValueType::UINT8);
                auto scratch = keel::get_scratch(mr);
                const auto cdv = coerce::viewDouble(cd, scratch);
                ds.imagePixels.resize(plane * 4u, 255u);
                for (keel::usize r = 0; r < rows; ++r) {
                    for (keel::usize c = 0; c < cols; ++c) {
                        const keel::usize srcBase = r + c * rows;
                        const keel::usize dstBase = (r * cols + c) * 4u;
                        for (keel::usize chIdx = 0; chIdx < 3; ++chIdx) {
                            keel::f64 v = cdv[srcBase + chIdx * plane];
                            if (!isU8) v *= 255.0;
                            if (!keel::is_finite(v) || v < 0.0) v = 0.0;
                            if (v > 255.0) v = 255.0;
                            ds.imagePixels[dstBase + chIdx] = keel::as<keel::u8>(keel::round_i64(v));
                        }
                        ds.imagePixels[dstBase + 3u] = 255u;
                    }
                }
            } else {
                ds.kind = RenderChartKind::ImageIndexed;
                const keel::usize n = rows * cols;
                auto scratch = keel::get_scratch(mr);
                const auto cdv = coerce::viewDouble(cd, scratch);
                keel::f64 lo = keel::Limits<keel::f64>::infinity();
                keel::f64 hi = -keel::Limits<keel::f64>::infinity();
                for (keel::usize k = 0; k < n; ++k) {
                    const keel::f64 v = cdv[k];
                    if (keel::is_finite(v)) {
                        if (v < lo) lo = v;
                        if (v > hi) hi = v;
                    }
                }
                if (!keel::is_finite(lo) || !keel::is_finite(hi)) {
                    lo = 0.0;
                    hi = 1.0;
                }
                ds.cmin = lo;
                ds.cmax = hi;
                const keel::f64 span = (hi > lo) ? (hi - lo) : 1.0;
                ds.imagePixels.resize(n, 255u);
                for (keel::usize k = 0; k < n; ++k) {
                    const keel::f64 v = cdv[k];
                    if (!keel::is_finite(v)) {
                        ds.imagePixels[k] = 255u;
                    } else {
                        keel::f64 t = (v - lo) / span;
                        if (t < 0.0) t = 0.0;
                        if (t > 1.0) t = 1.0;
                        ds.imagePixels[k] = keel::as<keel::u8>(keel::round_i64(t * 254.0));
                    }
                }
            }
            break;
        }
        case ClassId::Stair: {
            ds.kind = RenderChartKind::Stairs;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            break;
        }
        case ClassId::AnimatedLine: {
            ds.kind = RenderChartKind::Line;
            const AnimatedLineView av = scene.animatedLinePointsView(cid);
            ds.x.reserve(av.x.size());
            for (keel::f64 v : av.x) ds.x.push_back(v);
            ds.y.reserve(av.y.size());
            for (keel::f64 v : av.y) ds.y.push_back(v);
            break;
        }
        case ClassId::Text: {
            ds.kind = RenderChartKind::Text;
            const Value pos = scene.getProperty(cid, "Position", mr);
            if (pos.numel() >= 2) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> pv = coerce::viewDouble(pos, scratch);
                ds.x.push_back(pv[0]);
                ds.y.push_back(pv[1]);
                if (pv.size() >= 3)
                    ds.z.push_back(pv[2]);
            }
            ds.label = extractMultilineText(scene.getProperty(cid, "String", mr));
            if (scene.hasProperty(cid, "Interpreter"))
                ds.texInterpreter = !asciiEqualNoCase(scene.getProperty(cid, "Interpreter", mr).toString(), "none");
            ds.fontSize = bridgeFontSizeInPoints(scene, cid, axHeightPt, mr);
            if (scene.hasProperty(cid, "FontName"))
                ds.fontName = scene.getProperty(cid, "FontName", mr).toString();
            if (scene.hasProperty(cid, "FontWeight"))
                ds.fontBold = asciiEqualNoCase(scene.getProperty(cid, "FontWeight", mr).toString(), "bold");
            if (scene.hasProperty(cid, "FontAngle"))
                ds.fontItalic = asciiEqualNoCase(scene.getProperty(cid, "FontAngle", mr).toString(), "italic");
            if (scene.hasProperty(cid, "HorizontalAlignment")) {
                const keel::String ha = scene.getProperty(cid, "HorizontalAlignment", mr).toString();
                if (asciiEqualNoCase(ha, "center")) ds.halign = RenderHAlign::Center;
                else if (asciiEqualNoCase(ha, "right")) ds.halign = RenderHAlign::Right;
                else ds.halign = RenderHAlign::Left;
            }
            if (scene.hasProperty(cid, "VerticalAlignment")) {
                const keel::String va = scene.getProperty(cid, "VerticalAlignment", mr).toString();
                if (asciiEqualNoCase(va, "top")) ds.valign = RenderVAlign::Top;
                else if (asciiEqualNoCase(va, "cap")) ds.valign = RenderVAlign::Cap;
                else if (asciiEqualNoCase(va, "baseline")) ds.valign = RenderVAlign::Baseline;
                else if (asciiEqualNoCase(va, "bottom")) ds.valign = RenderVAlign::Bottom;
                else ds.valign = RenderVAlign::Middle;
            }
            if (scene.hasProperty(cid, "BackgroundColor")) {
                const Value bg = scene.getProperty(cid, "BackgroundColor", mr);
                RenderRgb bgCol;
                if (extractRgb(bg, bgCol)) {
                    ds.faceColor = bgCol;
                    ds.hasFaceColor = true;
                    ds.faceNone = false;
                } else {
                    ds.faceNone = true;
                }
            }
            if (scene.hasProperty(cid, "Margin")) {
                const Value mg = scene.getProperty(cid, "Margin", mr);
                if (mg.isScalar()) {
                    const keel::f64 mv = mg.toScalar();
                    if (keel::is_finite(mv) && mv >= 0.0)
                        ds.textMargin = mv;
                }
            }
            if (scene.hasProperty(cid, "Rotation")) {
                const Value rot = scene.getProperty(cid, "Rotation", mr);
                if (rot.isScalar()) {
                    const keel::f64 rv = rot.toScalar();
                    if (keel::is_finite(rv))
                        ds.textRotation = rv;
                }
            }
            if (scene.hasProperty(cid, "Clipping"))
                ds.textClip = asciiEqualNoCase(scene.getProperty(cid, "Clipping", mr).toString(), "on");
            if (!ds.hasColor)
                ds.color = RenderRgb(0, 0, 0);
            break;
        }
        default:
            continue;
        }
        dst.datasets.push_back(keel::move(ds));
    }
}

} // namespace numkit::gfx::detail
