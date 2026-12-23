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
            if (scene.hasProperty(cid, "ZData")) {
                const Value zv = scene.getProperty(cid, "ZData", mr);
                if (zv.isNumeric() && !zv.isEmpty()) ds.z = extractVec1D(zv);
            }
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
            const Value faces = scene.hasProperty(cid, "Faces") ? scene.getProperty(cid, "Faces", mr) : Value();
            const Value verts = scene.hasProperty(cid, "Vertices") ? scene.getProperty(cid, "Vertices", mr) : Value();
            const Value fvcd = scene.hasProperty(cid, "FaceVertexCData") ? scene.getProperty(cid, "FaceVertexCData", mr) : Value();
            const Value tagV = scene.hasProperty(cid, "Tag") ? scene.getProperty(cid, "Tag", mr) : Value();
            const bool isWaterfall = tagV.isText() && asciiEqualNoCase(tagV.toString(), "waterfall");

            if (faces.isNumeric() && !faces.isEmpty() && verts.isNumeric() && verts.dims().rows() > 0 && verts.dims().cols() >= 2) {
                const keel::usize nf = faces.dims().rows();
                const keel::usize vpf = faces.dims().cols();
                const keel::usize nv = verts.dims().rows();
                const bool hasZ = verts.dims().cols() >= 3;
                const bool hasFvcd = fvcd.isNumeric() && fvcd.dims().rows() == nv && fvcd.dims().cols() == 1;
                ds.kind = isWaterfall ? RenderChartKind::Waterfall : RenderChartKind::Polygon;
                ds.xRows = nf;
                ds.xCols = vpf;
                ds.x.reserve(nf * vpf);
                ds.y.reserve(nf * vpf);
                if (hasZ) ds.z.reserve(nf * vpf);
                if (hasFvcd) { ds.cdataCols = 1; ds.cdata.reserve(nf * vpf); }
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const auto fv = coerce::viewDouble(faces, scratch);
                const auto vtv = coerce::viewDouble(verts, scratch);
                const auto fvv = hasFvcd ? coerce::viewDouble(fvcd, scratch) : keel::ArrayRef<keel::f64>{};
                for (keel::usize f = 0; f < nf; ++f) {
                    for (keel::usize k = 0; k < vpf; ++k) {
                        const keel::f64 rawIdx = fv[f + k * nf];
                        if (!keel::is_finite(rawIdx) || rawIdx < 1.0) {
                            ds.x.push_back(keel::Limits<keel::f64>::quiet_nan());
                            ds.y.push_back(keel::Limits<keel::f64>::quiet_nan());
                            if (hasZ) ds.z.push_back(keel::Limits<keel::f64>::quiet_nan());
                            if (hasFvcd) ds.cdata.push_back(keel::Limits<keel::f64>::quiet_nan());
                        } else {
                            const keel::usize vi = keel::min(nv - 1, keel::as<keel::usize>(rawIdx - 1.0));
                            ds.x.push_back(vtv[vi + 0 * nv]);
                            ds.y.push_back(vtv[vi + 1 * nv]);
                            if (hasZ) ds.z.push_back(vtv[vi + 2 * nv]);
                            if (hasFvcd) ds.cdata.push_back(fvv[vi]);
                        }
                    }
                }
            } else {
                ds.kind = RenderChartKind::Polygon;
                ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
                ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
                if (scene.hasProperty(cid, "ZData")) {
                    const Value zv = scene.getProperty(cid, "ZData", mr);
                    if (zv.isNumeric() && !zv.isEmpty()) ds.z = extractVec1D(zv);
                }
                if (scene.hasProperty(cid, "CData")) {
                    const Value cv = scene.getProperty(cid, "CData", mr);
                    if (cv.isNumeric() && !cv.isEmpty()) {
                        ds.cdataCols = 1;
                        ds.cdata = extractVec1D(cv);
                    }
                }
            }
            break;
        }
        case ClassId::Quiver: {
            ds.kind = RenderChartKind::Quiver;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            ds.u = extractVec1D(scene.getProperty(cid, "UData", mr));
            ds.v = extractVec1D(scene.getProperty(cid, "VData", mr));
            if (scene.hasProperty(cid, "ZData") && scene.hasProperty(cid, "WData")) {
                const Value zv = scene.getProperty(cid, "ZData", mr);
                const Value wv = scene.getProperty(cid, "WData", mr);
                if (zv.isNumeric() && !zv.isEmpty() && wv.isNumeric() && !wv.isEmpty()) {
                    ds.z = extractVec1D(zv);
                    ds.w = extractVec1D(wv);
                }
            }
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
            const Value xv = scene.getProperty(cid, "XData", mr);
            const Value yv = scene.getProperty(cid, "YData", mr);
            extractMat2DRowMajor(scene.getProperty(cid, "ZData", mr), ds.z, ds.zRows, ds.zCols);
            if (xv.isNumeric() && xv.dims().rows() > 1 && xv.dims().cols() > 1) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const auto xvv = coerce::viewDouble(xv, scratch);
                const keel::usize xr = xv.dims().rows(), xc = xv.dims().cols();
                ds.x.reserve(xc);
                for (keel::usize c = 0; c < xc; ++c) ds.x.push_back(xvv[0 + c * xr]);
            } else {
                ds.x = extractVec1D(xv);
            }
            if (yv.isNumeric() && yv.dims().rows() > 1 && yv.dims().cols() > 1) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const auto yvv = coerce::viewDouble(yv, scratch);
                const keel::usize yr = yv.dims().rows();
                ds.y.reserve(yr);
                for (keel::usize r = 0; r < yr; ++r) ds.y.push_back(yvv[r]);
            } else {
                ds.y = extractVec1D(yv);
            }
            if (scene.hasProperty(cid, "LevelList"))
                ds.levels = extractVec1D(scene.getProperty(cid, "LevelList", mr));
            if (scene.hasProperty(cid, "Fill")) {
                const Value fv = scene.getProperty(cid, "Fill", mr);
                ds.contourFilled = fv.isText() && asciiEqualNoCase(fv.toString(), "on");
            } else if (scene.hasProperty(cid, "FaceColor")) {
                const Value fc = scene.getProperty(cid, "FaceColor", mr);
                if (fc.isNumeric() || (fc.isText() && !asciiEqualNoCase(fc.toString(), "none")))
                    ds.contourFilled = true;
            }
            if (scene.hasProperty(cid, "ZLocation")) {
                const Value zl = scene.getProperty(cid, "ZLocation", mr);
                ds.contourAtZMin = zl.isText() && asciiEqualNoCase(zl.toString(), "zmin");
            }
            break;
        }
        case ClassId::Stem: {
            ds.kind = RenderChartKind::Stem;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            if (scene.hasProperty(cid, "ZData")) {
                const Value zv = scene.getProperty(cid, "ZData", mr);
                if (zv.isNumeric() && !zv.isEmpty()) ds.z = extractVec1D(zv);
            }
            if (scene.hasProperty(cid, "BaseValue")) {
                const keel::f64 bv = scene.getProperty(cid, "BaseValue", mr).toScalar();
                if (keel::is_finite(bv))
                    ds.baseValue = bv;
            }
            break;
        }
        case ClassId::Rectangle: {
            const Value pos = scene.hasProperty(cid, "Position") ? scene.getProperty(cid, "Position", mr) : Value();
            if (!pos.isNumeric() || pos.numel() < 4) continue;
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto pv = coerce::viewDouble(pos, scratch);
            const keel::f64 rx = pv[0], ry = pv[1], rw = pv[2], rh = pv[3];
            keel::f64 cx = 0.0, cy = 0.0;
            if (scene.hasProperty(cid, "Curvature")) {
                const Value cv = scene.getProperty(cid, "Curvature", mr);
                if (cv.isNumeric() && cv.numel() >= 1) {
                    const auto cvv = coerce::viewDouble(cv, scratch);
                    cx = keel::clamp(cvv[0], 0.0, 1.0);
                    cy = keel::clamp(cvv.size() >= 2 ? cvv[1] : cvv[0], 0.0, 1.0);
                }
            }
            const keel::f64 radX = 0.5 * rw * cx;
            const keel::f64 radY = 0.5 * rh * cy;
            ds.kind = RenderChartKind::Polygon;
            if (radX <= 1e-6 || radY <= 1e-6) {
                ds.x.push_back(rx); ds.y.push_back(ry);
                ds.x.push_back(rx + rw); ds.y.push_back(ry);
                ds.x.push_back(rx + rw); ds.y.push_back(ry + rh);
                ds.x.push_back(rx); ds.y.push_back(ry + rh);
            } else {
                const keel::f64 ccx[4] = {rx + rw - radX, rx + radX, rx + radX, rx + rw - radX};
                const keel::f64 ccy[4] = {ry + radY, ry + radY, ry + rh - radY, ry + rh - radY};
                const keel::f64 a0[4] = {-0.5 * keel::kPi, keel::kPi, 0.5 * keel::kPi, 0.0};
                const keel::f64 startA[4] = {1.5 * keel::kPi, keel::kPi, 0.5 * keel::kPi, 0.0};
                keel::unused(a0);
                // Corners: bottom-right, top-right, top-left, bottom-left (CCW)
                const keel::f64 bx[4] = {rx + rw - radX, rx + rw - radX, rx + radX, rx + radX};
                const keel::f64 by[4] = {ry + radY, ry + rh - radY, ry + rh - radY, ry + radY};
                const keel::f64 sa[4] = {-0.5 * keel::kPi, 0.0, 0.5 * keel::kPi, keel::kPi};
                keel::unused(ccx); keel::unused(ccy); keel::unused(startA);
                constexpr keel::i32 kArc = 8;
                ds.x.reserve(4 * (kArc + 1));
                ds.y.reserve(4 * (kArc + 1));
                for (keel::i32 corner = 0; corner < 4; ++corner) {
                    for (keel::i32 s = 0; s <= kArc; ++s) {
                        const keel::f64 ang = sa[corner] + (0.5 * keel::kPi * keel::as<keel::f64>(s)) / keel::as<keel::f64>(kArc);
                        ds.x.push_back(bx[corner] + radX * keel::cos(ang));
                        ds.y.push_back(by[corner] + radY * keel::sin(ang));
                    }
                }
            }
            if (ds.faceAlpha < 1.0 && ds.hasFaceColor) {
                const keel::f64 a = keel::clamp(ds.faceAlpha, 0.0, 1.0);
                ds.faceColor = RenderRgb(
                    keel::as<keel::u8>(keel::round_i64(a * ds.faceColor.r + (1.0 - a) * 255.0)),
                    keel::as<keel::u8>(keel::round_i64(a * ds.faceColor.g + (1.0 - a) * 255.0)),
                    keel::as<keel::u8>(keel::round_i64(a * ds.faceColor.b + (1.0 - a) * 255.0))
                );
            }
            break;
        }
        case ClassId::Histogram2: {
            const Value xe = scene.getProperty(cid, "XBinEdges", mr);
            const Value ye = scene.getProperty(cid, "YBinEdges", mr);
            const Value vals = scene.getProperty(cid, "Values", mr);
            const keel::usize nbx = vals.dims().rows();
            const keel::usize nby = vals.dims().cols();
            if (nbx == 0 || nby == 0) continue;
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto vv = coerce::viewDouble(vals, scratch);
            keel::f64 vmax = 0.0;
            for (keel::usize k = 0; k < nbx * nby; ++k) {
                if (keel::is_finite(vv[k])) vmax = keel::max(vmax, vv[k]);
            }
            if (!(vmax > 0.0)) vmax = 1.0;
            ds.kind = RenderChartKind::ImageIndexed;
            ds.imageRows = nby;
            ds.imageCols = nbx;
            ds.cmin = 0.0;
            ds.cmax = vmax;
            ds.imagePixels.resize(nbx * nby, 0u);
            for (keel::usize ix = 0; ix < nbx; ++ix) {
                for (keel::usize iy = 0; iy < nby; ++iy) {
                    const keel::f64 v = vv[ix + iy * nbx];
                    const keel::u8 q = !keel::is_finite(v)
                        ? 255u
                        : keel::as<keel::u8>(keel::clamp(keel::round_i64((v / vmax) * 254.0), keel::i64(0), keel::i64(254)));
                    ds.imagePixels[ix * nby + iy] = q;
                }
            }
            const auto xev = coerce::viewDouble(xe, scratch);
            const auto yev = coerce::viewDouble(ye, scratch);
            if (xev.size() >= 2) {
                ds.x.push_back(0.5 * (xev[0] + xev[1]));
                ds.x.push_back(xev.size() > 2 ? 0.5 * (xev[xev.size() - 2] + xev[xev.size() - 1])
                                              : 0.5 * (xev[0] + xev[1]));
            }
            if (yev.size() >= 2) {
                ds.y.push_back(0.5 * (yev[0] + yev[1]));
                ds.y.push_back(yev.size() > 2 ? 0.5 * (yev[yev.size() - 2] + yev[yev.size() - 1])
                                              : 0.5 * (yev[0] + yev[1]));
            }
            break;
        }
        case ClassId::BoxChart: {
            const Value xv = scene.hasProperty(cid, "XData") ? scene.getProperty(cid, "XData", mr) : Value();
            const Value yv = scene.hasProperty(cid, "YData") ? scene.getProperty(cid, "YData", mr) : Value();
            if (!yv.isNumeric() || yv.isEmpty()) continue;
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto yvv = coerce::viewDouble(yv, scratch);
            const bool hasX = xv.isNumeric() && !xv.isEmpty() && xv.numel() == yv.numel();
            const auto xvv = hasX ? coerce::viewDouble(xv, scratch) : keel::ArrayRef<keel::f64>{};

            keel::Array<keel::f64> groups;
            if (hasX) {
                for (keel::usize k = 0; k < xvv.size(); ++k) {
                    const keel::f64 g = xvv[k];
                    if (!keel::is_finite(g)) continue;
                    bool found = false;
                    for (keel::f64 ex : groups) { if (ex == g) { found = true; break; } }
                    if (!found) groups.push_back(g);
                }
                keel::sort(groups.begin(), groups.end());
            } else {
                const keel::usize nCols = (yv.dims().rows() > 1 && yv.dims().cols() > 1) ? yv.dims().cols() : 1;
                for (keel::usize c = 0; c < nCols; ++c) groups.push_back(keel::as<keel::f64>(c + 1));
            }
            if (groups.empty()) continue;
            keel::f64 minGap = 1.0;
            for (keel::usize k = 1; k < groups.size(); ++k) {
                minGap = keel::min(minGap, keel::max(0.1, groups[k] - groups[k - 1]));
            }
            const keel::f64 hw = minGap * 0.25;
            const keel::f64 capW = hw * 0.45;
            const RenderRgb boxFill = ds.hasFaceColor ? ds.faceColor : RenderRgb(153, 198, 232);
            const RenderRgb boxEdge = RenderRgb(0, 114, 189);

            RenderDataset outliers;
            outliers.kind = RenderChartKind::Scatter;
            outliers.marker = keel::String::from("o");
            outliers.markerSize = 4.5;
            outliers.color = RenderRgb(217, 83, 25);
            outliers.hasColor = true;
            outliers.handleVisible = false;

            for (keel::usize gi = 0; gi < groups.size(); ++gi) {
                const keel::f64 gx = groups[gi];
                keel::Array<keel::f64> sample;
                if (hasX) {
                    for (keel::usize k = 0; k < yvv.size(); ++k) {
                        if (xvv[k] == gx && keel::is_finite(yvv[k])) sample.push_back(yvv[k]);
                    }
                } else if (yv.dims().rows() > 1 && yv.dims().cols() > 1) {
                    const keel::usize rr = yv.dims().rows();
                    for (keel::usize r = 0; r < rr; ++r) {
                        const keel::f64 v = yvv[r + gi * rr];
                        if (keel::is_finite(v)) sample.push_back(v);
                    }
                } else {
                    for (keel::usize k = 0; k < yvv.size(); ++k) {
                        if (keel::is_finite(yvv[k])) sample.push_back(yvv[k]);
                    }
                }
                if (sample.empty()) continue;
                keel::sort(sample.begin(), sample.end());
                auto quant = [&](keel::f64 p) -> keel::f64 {
                    if (sample.size() == 1) return sample[0];
                    const keel::f64 idx = p * keel::as<keel::f64>(sample.size() - 1);
                    const keel::usize i0 = keel::as<keel::usize>(keel::floor(idx));
                    const keel::usize i1 = keel::min(i0 + 1, sample.size() - 1);
                    const keel::f64 f = idx - keel::as<keel::f64>(i0);
                    return sample[i0] * (1.0 - f) + sample[i1] * f;
                };
                const keel::f64 q1 = quant(0.25), med = quant(0.50), q3 = quant(0.75);
                const keel::f64 iqr = q3 - q1;
                const keel::f64 fLo = q1 - 1.5 * iqr, fHi = q3 + 1.5 * iqr;
                keel::f64 wLo = q1, wHi = q3;
                bool gotLo = false;
                for (keel::f64 v : sample) {
                    if (v < fLo || v > fHi) {
                        outliers.x.push_back(gx);
                        outliers.y.push_back(v);
                    } else {
                        if (!gotLo) { wLo = v; gotLo = true; }
                        wHi = v;
                    }
                }
                auto pushSeg = [&](keel::f64 x0, keel::f64 y0, keel::f64 x1, keel::f64 y1, RenderRgb col, keel::f64 lw) {
                    RenderDataset ln;
                    ln.kind = RenderChartKind::Line;
                    ln.handleVisible = false;
                    ln.color = col; ln.hasColor = true;
                    ln.lineWidth = lw;
                    ln.x.push_back(x0); ln.x.push_back(x1);
                    ln.y.push_back(y0); ln.y.push_back(y1);
                    dst.datasets.push_back(keel::move(ln));
                };
                // Lower & upper whiskers
                pushSeg(gx, wLo, gx, q1, boxEdge, 1.0);
                pushSeg(gx - capW, wLo, gx + capW, wLo, boxEdge, 1.0);
                pushSeg(gx, q3, gx, wHi, boxEdge, 1.0);
                pushSeg(gx - capW, wHi, gx + capW, wHi, boxEdge, 1.0);
                // Box polygon
                RenderDataset box;
                box.kind = RenderChartKind::Polygon;
                box.handleVisible = (gi == 0);
                box.label = (gi == 0) ? ds.label.clone() : keel::String{};
                box.faceColor = boxFill; box.hasFaceColor = true;
                box.edgeColor = boxEdge; box.hasEdgeColor = true;
                box.lineWidth = 1.1;
                box.x.push_back(gx - hw); box.y.push_back(q1);
                box.x.push_back(gx + hw); box.y.push_back(q1);
                box.x.push_back(gx + hw); box.y.push_back(q3);
                box.x.push_back(gx - hw); box.y.push_back(q3);
                dst.datasets.push_back(keel::move(box));
                // Median line
                pushSeg(gx - hw, med, gx + hw, med, RenderRgb(20, 60, 110), 1.6);
            }
            if (!outliers.x.empty()) {
                dst.datasets.push_back(keel::move(outliers));
            }
            continue;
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
