// src/graphics/scene_charts_data.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_internal.hpp"
#include <numkit/math.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx {

bool GraphicsScene::isChartClass(ClassId cls) noexcept
{
    switch (cls) {
    case ClassId::Line:
    case ClassId::Scatter:
    case ClassId::Bar:
    case ClassId::Surface:
    case ClassId::Patch:
    case ClassId::Quiver:
    case ClassId::Contour:
    case ClassId::Stem:
    case ClassId::ErrorBar:
    case ClassId::Histogram:
    case ClassId::Area:
    case ClassId::Image:
    case ClassId::Stair:
    case ClassId::AnimatedLine:
    case ClassId::BoxChart:
    case ClassId::Histogram2:
    case ClassId::Rectangle:
    case ClassId::Group:
    case ClassId::FunctionLine:
    case ClassId::ParameterizedFunctionLine:
        return true;
    default:
        return false;
    }
}

NodeId GraphicsScene::prepareAxesForPlot(NodeId axId, bool resetIfReplace, bool is3D)
{
    const NodeId target = (axId != kInvalidNodeId && impl_->findNode(axId) != nullptr)
                              ? axId : ensureCurrentAxes();
    if (resetIfReplace && !isHoldOn(target)) {
        const GraphicsNode *axCur = impl_->findNode(target);
        if (axCur && axCur->classId == ClassId::Axes && axCur->yAxisRightId != kInvalidNodeId) {
            // Dual-Y axes: only clear children on the active side so the opposite side persists.
            const char activeSide = axCur->yyRightActive ? 'Y' : '\0';
            keel::Array<NodeId> kids = axCur->children.clone(impl_->mr_);
            for (NodeId cid : kids) {
                if (const GraphicsNode *cn = impl_->findNode(cid); cn && cn->rulerAxis == activeSide)
                    deleteNode(cid, true);
            }
        } else {
            clearAxes(target, false);
            if (GraphicsNode *ax = impl_->findNode(target)) {
                ax->props.remove("XLim");
                ax->props.remove("YLim");
                ax->props.remove("ZLim");
                ax->props.remove("CLim");
                ax->props.put(keel::String::from("XLimMode", impl_->mr_), Value::fromString("auto", impl_->mr_));
                ax->props.put(keel::String::from("YLimMode", impl_->mr_), Value::fromString("auto", impl_->mr_));
                ax->props.put(keel::String::from("ZLimMode", impl_->mr_), Value::fromString("auto", impl_->mr_));
                ax->props.put(keel::String::from("CLimMode", impl_->mr_), Value::fromString("auto", impl_->mr_));
                ax->props.put(keel::String::from("XTickMode", impl_->mr_), Value::fromString("auto", impl_->mr_));
                ax->props.put(keel::String::from("YTickMode", impl_->mr_), Value::fromString("auto", impl_->mr_));
                ax->props.put(keel::String::from("ZTickMode", impl_->mr_), Value::fromString("auto", impl_->mr_));
                if (ax->classId == ClassId::Axes) {
                    ax->props.put(keel::String::from("Box", impl_->mr_),
                                  Value::fromString(is3D ? "off" : "on", impl_->mr_));
                }
            }
        }
    }
    return target;
}

Value GraphicsScene::nextSeriesColor(NodeId axId, keel::i32 &seriesIdxOut, keel::Allocator *mr)
{
    auto *res = mr ? mr : impl_->mr_;
    GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes)) {
        seriesIdxOut = 1;
        Value rgb = Value::matrix(1, 3, ValueType::DOUBLE, res);
        rgb.dataMut<keel::f64>()[0] = 0.066;
        rgb.dataMut<keel::f64>()[1] = 0.443;
        rgb.dataMut<keel::f64>()[2] = 0.745;
        return rgb;
    }
    const Value co = getProperty(axId, "ColorOrder", res);
    const Value idxV = getProperty(axId, "ColorOrderIndex", res);
    const Value nsiV = getProperty(axId, "NextSeriesIndex", res);
    const keel::i32 idx = keel::max<keel::i32>(1, keel::as<keel::i32>(idxV.toScalar()));
    const keel::i32 nsi = keel::max<keel::i32>(1, keel::as<keel::i32>(nsiV.toScalar()));
    seriesIdxOut = nsi;

    const keel::usize nRows = (co.isNumeric() && co.dims().cols() == 3 && co.dims().rows() > 0)
                                  ? co.dims().rows() : 0;
    Value rgb = Value::matrix(1, 3, ValueType::DOUBLE, res);
    if (nRows > 0) {
        const keel::usize row = keel::as<keel::usize>(idx - 1) % nRows;
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> cov = coerce::viewDouble(co, scratch);
        rgb.dataMut<keel::f64>()[0] = cov[row];
        rgb.dataMut<keel::f64>()[1] = cov[row + nRows];
        rgb.dataMut<keel::f64>()[2] = cov[row + 2 * nRows];
        const keel::i32 nextIdx = keel::as<keel::i32>(keel::as<keel::usize>(idx) % nRows) + 1;
        ax->props.put(keel::String::from("ColorOrderIndex", impl_->mr_), Value::scalar(keel::as<keel::f64>(nextIdx), impl_->mr_));
    } else {
        rgb.dataMut<keel::f64>()[0] = 0.066;
        rgb.dataMut<keel::f64>()[1] = 0.443;
        rgb.dataMut<keel::f64>()[2] = 0.745;
    }
    ax->props.put(keel::String::from("NextSeriesIndex", impl_->mr_), Value::scalar(keel::as<keel::f64>(nsi + 1), impl_->mr_));
    return rgb;
}

NodeId GraphicsScene::createChartNode(ClassId cls, NodeId parentId, bool consumeSeriesColor)
{
    NodeId actualParent = parentId;
    if (cls == ClassId::TextBox || cls == ClassId::HeatmapChart) {
        if (actualParent == kInvalidNodeId)
            actualParent = ensureCurrentFigure();
    } else {
        if (actualParent == kInvalidNodeId)
            actualParent = ensureCurrentAxes();
    }

    const NodeId id = impl_->allocateNode(cls, actualParent);
    if (const GraphicsNode *pn = impl_->findNode(actualParent);
        pn && pn->classId == ClassId::Axes && pn->yyRightActive) {
        if (GraphicsNode *n = impl_->findNode(id))
            n->rulerAxis = 'Y';
    }
    if (consumeSeriesColor && cls != ClassId::TextBox && cls != ClassId::Image
        && cls != ClassId::Surface && cls != ClassId::Contour && cls != ClassId::Patch
        && cls != ClassId::Light && cls != ClassId::HeatmapChart) {
        keel::i32 sIdx = 1;
        Value rgb = nextSeriesColor(actualParent, sIdx, impl_->mr_);
        if (GraphicsNode *n = impl_->findNode(id)) {
            if (schemaFor(cls).findExact("SeriesIndex") != nullptr)
                n->props.put(keel::String::from("SeriesIndex", impl_->mr_), Value::scalar(keel::as<keel::f64>(sIdx), impl_->mr_));
            if (cls == ClassId::Bar || cls == ClassId::Area || cls == ClassId::Histogram) {
                if (!n->props.contains("FaceColor"))
                    n->props.put(keel::String::from("FaceColor", impl_->mr_), rgb);
            } else if (cls == ClassId::BoxChart) {
                if (!n->props.contains("BoxFaceColor"))       n->props.put(keel::String::from("BoxFaceColor", impl_->mr_), rgb);
                if (!n->props.contains("BoxEdgeColor"))       n->props.put(keel::String::from("BoxEdgeColor", impl_->mr_), rgb);
                if (!n->props.contains("BoxMedianLineColor")) n->props.put(keel::String::from("BoxMedianLineColor", impl_->mr_), rgb);
                if (!n->props.contains("MarkerColor"))        n->props.put(keel::String::from("MarkerColor", impl_->mr_), rgb);
            } else if (cls == ClassId::Scatter) {
                if (!n->props.contains("CData"))
                    n->props.put(keel::String::from("CData", impl_->mr_), rgb);
            } else if (schemaFor(cls).findExact("Color") != nullptr) {
                if (!n->props.contains("Color"))
                    n->props.put(keel::String::from("Color", impl_->mr_), rgb);
            }
        }
    }
    return id;
}


void GraphicsScene::recomputeBarEndPoints(NodeId axId, keel::Allocator *mr)
{
    auto *res = mr ? mr : impl_->mr_;
    const GraphicsNode *ax = impl_->findNode(axId);
    if (!ax || ax->classId != ClassId::Axes)
        return;

    // Collect Bar children in creation order (ax->children is stored oldest-first).
    keel::Array<NodeId> bars(res);
    for (keel::usize i = 0; i < ax->children.size(); ++i) {
        const NodeId cid = ax->children[i];
        if (const GraphicsNode *cn = impl_->findNode(cid); cn && cn->classId == ClassId::Bar)
            bars.push_back(cid);
    }
    if (bars.empty())
        return;

    const keel::usize M = bars.size();
    const keel::f64 groupWidth = (M == 1) ? 0.0
                                          : keel::min(0.8, keel::as<keel::f64>(M) / (keel::as<keel::f64>(M) + 1.5));

    keel::Array<keel::f64> posStack(res), negStack(res);
    for (keel::usize k = 0; k < M; ++k) {
        GraphicsNode *bn = impl_->findNode(bars[k]);
        if (!bn) continue;
        const Value *xd = bn->props.get("XData");
        const Value *yd = bn->props.get("YData");
        if (!xd || !yd || xd->isEmpty()) continue;

        const keel::usize n = xd->numel();
        if (posStack.size() < n) posStack.resize(n, 0.0);
        if (negStack.size() < n) negStack.resize(n, 0.0);
        const keel::String layout = getProperty(bars[k], "BarLayout", res).toString();
        const bool isGrouped = (M > 1) && asciiEqualNoCase(layout, "grouped");
        const bool isStacked = (M > 1) && asciiEqualNoCase(layout, "stacked");

        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> xdv = coerce::viewDouble(*xd, scratch);
        const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*yd, scratch);

        // Compute typical x spacing for grouped offset.
        keel::f64 dx = 1.0;
        if (n >= 2) {
            keel::f64 minStep = 1e300;
            for (keel::usize j = 1; j < n; ++j) {
                const keel::f64 d = keel::abs(xdv[j] - xdv[j - 1]);
                if (d > 0.0 && d < minStep) minStep = d;
            }
            if (minStep < 1e299) dx = minStep;
        }
        const keel::f64 offset = isGrouped
            ? ((-groupWidth * 0.5 + (keel::as<keel::f64>(k) + 0.5) * (groupWidth / keel::as<keel::f64>(M))) * dx)
            : 0.0;

        Value xep = Value::matrix(1, n, ValueType::DOUBLE, res);
        Value yep = Value::matrix(1, n, ValueType::DOUBLE, res);
        for (keel::usize j = 0; j < n; ++j) {
            xep.dataMut<keel::f64>()[j] = xdv[j] + offset;
            const keel::f64 yv = (j < ydv.size()) ? ydv[j] : 0.0;
            if (isStacked && keel::is_finite(yv)) {
                if (yv >= 0.0) {
                    posStack[j] += yv;
                    yep.dataMut<keel::f64>()[j] = posStack[j];
                } else {
                    negStack[j] += yv;
                    yep.dataMut<keel::f64>()[j] = negStack[j];
                }
            } else {
                yep.dataMut<keel::f64>()[j] = yv;
            }
        }
        bn->props.put(keel::String::from("XEndPoints", impl_->mr_), keel::move(xep));
        bn->props.put(keel::String::from("YEndPoints", impl_->mr_), keel::move(yep));
    }
}

void GraphicsScene::recomputeHistogramBins(NodeId histId, keel::Allocator *mr)
{
    auto *res = mr ? mr : impl_->mr_;
    GraphicsNode *hn = impl_->findNode(histId);
    if (!hn || hn->classId != ClassId::Histogram)
        return;

    const Value *dataV = hn->props.get("Data");
    if (!dataV || !dataV->isNumeric() || dataV->isEmpty()) {
        Value eV = Value::matrix(1, 2, ValueType::DOUBLE, res);
        eV.dataMut<keel::f64>()[0] = 0.0; eV.dataMut<keel::f64>()[1] = 1.0;
        Value vV = Value::matrix(1, 1, ValueType::DOUBLE, res);
        vV.dataMut<keel::f64>()[0] = 0.0;
        hn->props.put(keel::String::from("BinEdges", impl_->mr_), eV);
        hn->props.put(keel::String::from("Values", impl_->mr_), vV);
        hn->props.put(keel::String::from("NumBins", impl_->mr_), Value::scalar(1.0, impl_->mr_));
        hn->props.put(keel::String::from("BinWidth", impl_->mr_), Value::scalar(1.0, impl_->mr_));
        hn->props.put(keel::String::from("BinLimits", impl_->mr_), eV);
        hn->version = impl_->generation_ + 1;
        return;
    }

    // Build HistBinSpec from current Histogram properties (single source of truth with histcounts).
    numkit::math::HistBinSpec spec;
    const keel::String bm = getProperty(histId, "BinMethod", res).toString();
    if (asciiEqualNoCase(bm, "scott"))         spec.method = numkit::math::HistBinMethod::Scott;
    else if (asciiEqualNoCase(bm, "fd"))       spec.method = numkit::math::HistBinMethod::Fd;
    else if (asciiEqualNoCase(bm, "integers")) spec.method = numkit::math::HistBinMethod::Integers;
    else if (asciiEqualNoCase(bm, "sturges"))  spec.method = numkit::math::HistBinMethod::Sturges;
    else if (asciiEqualNoCase(bm, "sqrt"))     spec.method = numkit::math::HistBinMethod::Sqrt;
    else                                       spec.method = numkit::math::HistBinMethod::Auto;

    if (const Value *nbV = hn->props.get("NumBins"); nbV && nbV->isNumeric() && nbV->toScalar() >= 1.0
        && hn->props.contains("_NumBinsExplicit")) {
        spec.hasNumBins = true;
        spec.numBins = keel::floor(nbV->toScalar());
    }
    if (const Value *bwV = hn->props.get("BinWidth"); bwV && bwV->isNumeric() && bwV->toScalar() > 0.0
        && hn->props.contains("_BinWidthExplicit")) {
        spec.hasBinWidth = true;
        spec.binWidth = bwV->toScalar();
        spec.hasNumBins = false;
    }
    if (const Value *blV = hn->props.get("BinLimits"); blV && blV->isNumeric() && blV->numel() >= 2
        && asciiEqualNoCase(getProperty(histId, "BinLimitsMode", res).toString(), "manual")) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> blv = coerce::viewDouble(*blV, scratch);
        spec.hasBinLimits = true;
        spec.limLo = blv[0];
        spec.limHi = blv[1];
    }

    Value edgesVal;
    const Value *explicitEdges = hn->props.get("BinEdges");
    if (explicitEdges && explicitEdges->isNumeric() && explicitEdges->numel() >= 2
        && hn->props.contains("_EdgesExplicit")) {
        edgesVal = *explicitEdges;
    } else {
        edgesVal = numkit::math::histcountsAutoEdges(*dataV, spec, res);
    }

    const keel::String normStr = getProperty(histId, "Normalization", res).toString();
    numkit::math::HistNorm norm = numkit::math::HistNorm::Count;
    bool isPercentage = false;
    if (asciiEqualNoCase(normStr, "probability"))        norm = numkit::math::HistNorm::Probability;
    else if (asciiEqualNoCase(normStr, "percentage"))  { norm = numkit::math::HistNorm::Probability; isPercentage = true; }
    else if (asciiEqualNoCase(normStr, "countdensity"))  norm = numkit::math::HistNorm::CountDensity;
    else if (asciiEqualNoCase(normStr, "pdf"))           norm = numkit::math::HistNorm::Pdf;
    else if (asciiEqualNoCase(normStr, "cumcount"))      norm = numkit::math::HistNorm::CumCount;
    else if (asciiEqualNoCase(normStr, "cdf"))           norm = numkit::math::HistNorm::Cdf;

    Value valsVal = numkit::math::histcounts(*dataV, edgesVal, norm, res);
    if (isPercentage && valsVal.isNumeric()) {
        Value pct = Value::matrix(valsVal.dims().rows(), valsVal.dims().cols(), ValueType::DOUBLE, res);
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> vv = coerce::viewDouble(valsVal, scratch);
        for (keel::usize i = 0; i < vv.size(); ++i)
            pct.dataMut<keel::f64>()[i] = vv[i] * 100.0;
        valsVal = keel::move(pct);
    }

    const keel::usize ne = edgesVal.numel();
    const keel::usize nb = (ne >= 2) ? (ne - 1) : 0;
    keel::ArenaTemp scratch = keel::get_scratch(res);
    const keel::ArrayRef<keel::f64> ev = (ne >= 1) ? coerce::viewDouble(edgesVal, scratch) : keel::ArrayRef<keel::f64>{};
    Value blV = Value::matrix(1, 2, ValueType::DOUBLE, res);
    blV.dataMut<keel::f64>()[0] = (ne >= 1) ? ev[0] : 0.0;
    blV.dataMut<keel::f64>()[1] = (ne >= 1) ? ev[ne - 1] : 1.0;

    hn->props.put(keel::String::from("BinEdges", impl_->mr_), edgesVal);
    hn->props.put(keel::String::from("Values", impl_->mr_), valsVal);
    hn->props.put(keel::String::from("NumBins", impl_->mr_), Value::scalar(keel::as<keel::f64>(nb), impl_->mr_));
    hn->props.put(keel::String::from("BinWidth", impl_->mr_),
                  Value::scalar((ne >= 2) ? (ev[1] - ev[0]) : 1.0, impl_->mr_));
    hn->props.put(keel::String::from("BinLimits", impl_->mr_), keel::move(blV));
    hn->version = impl_->generation_ + 1;
}

void GraphicsScene::syncPatchVerticesAndData(NodeId patchId, keel::StringRef changedProp, keel::Allocator *mr)
{
    if (impl_->inSyncGuard_) return;
    auto *res = mr ? mr : impl_->mr_;
    GraphicsNode *pn = impl_->findNode(patchId);
    if (!pn || pn->classId != ClassId::Patch)
        return;

    impl_->inSyncGuard_ = true;
    if (changedProp == "XData" || changedProp == "YData" || changedProp == "ZData") {
        const Value *xd = pn->props.get("XData");
        const Value *yd = pn->props.get("YData");
        const Value *zd = pn->props.get("ZData");
        if (xd && yd && xd->isNumeric() && yd->isNumeric() && xd->numel() == yd->numel() && xd->numel() > 0) {
            const keel::usize n = xd->numel();
            const bool hasZ = zd && zd->isNumeric() && zd->numel() == n;
            const keel::usize cols = hasZ ? 3 : 2;
            Value verts = Value::matrix(n, cols, ValueType::DOUBLE, res);
            coerce::copyAsDouble(*xd, verts.dataMut<keel::f64>());
            coerce::copyAsDouble(*yd, verts.dataMut<keel::f64>() + n);
            if (hasZ) coerce::copyAsDouble(*zd, verts.dataMut<keel::f64>() + 2 * n);
            const keel::usize nFaces = xd->dims().cols();
            const keel::usize nPerFace = xd->dims().rows();
            const keel::usize fRows = (nPerFace == 1) ? 1 : nFaces;
            const keel::usize fCols = (nPerFace == 1) ? nFaces : nPerFace;
            Value faces = Value::matrix(fRows, fCols, ValueType::DOUBLE, res);
            for (keel::usize r = 0; r < fRows; ++r) {
                for (keel::usize c = 0; c < fCols; ++c)
                    faces.dataMut<keel::f64>()[r + c * fRows] = keel::as<keel::f64>(r * fCols + c + 1);
            }
            pn->props.put(keel::String::from("Vertices", impl_->mr_), keel::move(verts));
            pn->props.put(keel::String::from("Faces", impl_->mr_), keel::move(faces));
        }
    } else if (changedProp == "Vertices" || changedProp == "Faces") {
        const Value *verts = pn->props.get("Vertices");
        const Value *faces = pn->props.get("Faces");
        if (verts && faces && verts->isNumeric() && faces->isNumeric()
            && verts->dims().rows() > 0 && verts->dims().cols() >= 2 && !faces->isEmpty()) {
            const keel::usize vr = verts->dims().rows();
            const keel::usize vc = verts->dims().cols();
            const keel::usize fr = faces->dims().rows();
            const keel::usize fc = faces->dims().cols();
            Value xd = Value::matrix(fc, fr, ValueType::DOUBLE, res);
            Value yd = Value::matrix(fc, fr, ValueType::DOUBLE, res);
            Value zd = (vc >= 3) ? Value::matrix(fc, fr, ValueType::DOUBLE, res)
                                 : Value::matrix(0, 0, ValueType::DOUBLE, res);
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> vv = coerce::viewDouble(*verts, scratch);
            const keel::ArrayRef<keel::f64> fv = coerce::viewDouble(*faces, scratch);
            for (keel::usize f = 0; f < fr; ++f) {
                for (keel::usize k = 0; k < fc; ++k) {
                    const keel::f64 rawIdx = fv[f + k * fr];
                    keel::f64 xv = keel::kNaN, yv = keel::kNaN, zv = keel::kNaN;
                    if (keel::is_finite(rawIdx) && rawIdx >= 1.0 && rawIdx <= keel::as<keel::f64>(vr)) {
                        const keel::usize vi = keel::as<keel::usize>(rawIdx) - 1;
                        xv = vv[vi];
                        yv = vv[vi + vr];
                        if (vc >= 3) zv = vv[vi + 2 * vr];
                    }
                    xd.dataMut<keel::f64>()[k + f * fc] = xv;
                    yd.dataMut<keel::f64>()[k + f * fc] = yv;
                    if (vc >= 3) zd.dataMut<keel::f64>()[k + f * fc] = zv;
                }
            }
            pn->props.put(keel::String::from("XData", impl_->mr_), keel::move(xd));
            pn->props.put(keel::String::from("YData", impl_->mr_), keel::move(yd));
            if (vc >= 3)
                pn->props.put(keel::String::from("ZData", impl_->mr_), keel::move(zd));
        }
    }
    impl_->inSyncGuard_ = false;
}

void GraphicsScene::animatedLineAddPoints(NodeId alId, const Value &x, const Value &y,
                                          const Value *z, keel::Allocator *mr)
{
    auto *res = mr ? mr : impl_->mr_;
    GraphicsNode *al = impl_->findNode(alId);
    if (!al || al->classId != ClassId::AnimatedLine)
        throw Error("addpoints: first argument must be an AnimatedLine handle.",
                    0, 0, "addpoints", "", "numkit:graphics:InvalidHandle");
    const keel::usize n = keel::min(x.numel(), y.numel());
    const bool hasZ = (z != nullptr && z->isNumeric() && z->numel() >= n);
    if (hasZ) al->animHasZ = true;
    {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> xv = coerce::viewDouble(x, scratch);
        const keel::ArrayRef<keel::f64> yv = coerce::viewDouble(y, scratch);
        const keel::ArrayRef<keel::f64> zv = hasZ ? coerce::viewDouble(*z, scratch) : keel::ArrayRef<keel::f64>{};
        for (keel::usize i = 0; i < n; ++i) {
            al->animX.push_back(xv[i]);
            al->animY.push_back(yv[i]);
            al->animZ.push_back(hasZ ? zv[i] : 0.0);
        }
    }
    // Enforce MaximumNumPoints (if finite).
    const Value maxP = getProperty(alId, "MaximumNumPoints", res);
    if (maxP.isNumeric() && keel::is_finite(maxP.toScalar()) && maxP.toScalar() >= 1.0) {
        const keel::usize cap = keel::as<keel::usize>(maxP.toScalar());
        if (al->animX.size() > cap) {
            const keel::usize drop = al->animX.size() - cap;
            keel::Array<keel::f64> nx(impl_->mr_), ny(impl_->mr_), nz(impl_->mr_);
            nx.reserve(cap); ny.reserve(cap); nz.reserve(cap);
            for (keel::usize i = drop; i < al->animX.size(); ++i) {
                nx.push_back(al->animX[i]);
                ny.push_back(al->animY[i]);
                nz.push_back(al->animZ[i]);
            }
            al->animX = keel::move(nx);
            al->animY = keel::move(ny);
            al->animZ = keel::move(nz);
        }
    }
    al->version = impl_->generation_ + 1;
    impl_->emitEvent(SceneEventKind::PropertyChanged, alId, kInvalidNodeId, "Points");
    if (GraphicsNode *par = impl_->findNode(al->parentId)) {
        par->boundsValid = false;
        par->boundsCValid = false;
        par->boundsScannedCount = 0;
    }
    recomputeAxesAutoLimits(al->parentId, res);
}

void GraphicsScene::animatedLineClearPoints(NodeId alId)
{
    GraphicsNode *al = impl_->findNode(alId);
    if (!al || al->classId != ClassId::AnimatedLine)
        throw Error("clearpoints: argument must be an AnimatedLine handle.",
                    0, 0, "clearpoints", "", "numkit:graphics:InvalidHandle");
    al->animX.clear();
    al->animY.clear();
    al->animZ.clear();
    al->animHasZ = false;
    al->version = impl_->generation_ + 1;
    impl_->emitEvent(SceneEventKind::PropertyChanged, alId, kInvalidNodeId, "Points");
    if (GraphicsNode *par = impl_->findNode(al->parentId)) {
        par->boundsValid = false;
        par->boundsCValid = false;
        par->boundsScannedCount = 0;
    }
    recomputeAxesAutoLimits(al->parentId, impl_->mr_);
}

void GraphicsScene::animatedLineGetPoints(NodeId alId, Value &xOut, Value &yOut, Value &zOut,
                                          bool wantZ, keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    const GraphicsNode *al = impl_->findNode(alId);
    if (!al || al->classId != ClassId::AnimatedLine)
        throw Error("getpoints: argument must be an AnimatedLine handle.",
                    0, 0, "getpoints", "", "numkit:graphics:InvalidHandle");
    const keel::usize n = al->animX.size();
    xOut = Value::matrix(1, n, ValueType::DOUBLE, res);
    yOut = Value::matrix(1, n, ValueType::DOUBLE, res);
    for (keel::usize i = 0; i < n; ++i) {
        xOut.dataMut<keel::f64>()[i] = al->animX[i];
        yOut.dataMut<keel::f64>()[i] = al->animY[i];
    }
    if (wantZ) {
        zOut = Value::matrix(1, n, ValueType::DOUBLE, res);
        for (keel::usize i = 0; i < n; ++i)
            zOut.dataMut<keel::f64>()[i] = al->animZ[i];
    }
}

} // namespace numkit::gfx
