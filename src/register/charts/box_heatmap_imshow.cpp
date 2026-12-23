// src/register/charts_box_heatmap_imshow.cpp
#include "register/charts/charts_common.hpp"

#include <keel/arena.h>
#include <keel/array.h>
#include <keel/math.h>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx::detail {

namespace {

void scene_boxchart(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, false);

    Value xData, yData;
    bool hasX = false;
    if (idx + 1 < args.size() && !args[idx].isStruct()
        && isPlottableCoord(args[idx + 1])) {
        xData = args[idx++];
        yData = ensure2DDouble(args[idx++], mr);
        hasX = true;
    } else if (idx < args.size() && isPlottableCoord(args[idx])) {
        yData = ensure2DDouble(args[idx++], mr);
    }

    const NodeId bid = scene.createChartNode(ClassId::BoxChart, axId, true);
    if (scene.hasNode(bid)) {
        if (hasX) {
            scene.seedProperty(bid, "XData", xData, mr);
            scene.seedProperty(bid, "XDataMode", Value::fromString("manual", mr), mr);
        }
        if (!yData.isEmpty())
            scene.seedProperty(bid, "YData", yData, mr);
    }
    if (idx < args.size())
        applyNameValuePairs(scene, bid, args, idx, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(bid, mr) : Value();
}

// ── histogram2 ──────────────────────────────────────────────────────────

void scene_histogram2(keel::ArrayRef<Value> args, keel::usize nargout,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, true);

    Value xVec, yVec;
    if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
        xVec = flattenToRowVec(args[idx++], mr);
        yVec = flattenToRowVec(args[idx++], mr);
    }

    keel::usize nbx = 0, nby = 0;
    Value xEdges, yEdges;
    if (idx < args.size() && args[idx].isNumeric()) {
        if (idx + 1 < args.size() && args[idx + 1].isNumeric()) {
            xEdges = flattenToRowVec(args[idx++], mr);
            yEdges = flattenToRowVec(args[idx++], mr);
        } else if (args[idx].numel() == 1) {
            nbx = nby = keel::max<keel::usize>(1, keel::as<keel::usize>(args[idx++].toScalar()));
        } else if (args[idx].numel() == 2) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> nbv = numkit::coerce::viewDouble(args[idx], scratch);
            nbx = keel::max<keel::usize>(1, keel::as<keel::usize>(nbv[0]));
            nby = keel::max<keel::usize>(1, keel::as<keel::usize>(nbv[1]));
            ++idx;
        }
    }

    const NodeId hid = scene.createChartNode(ClassId::Histogram2, axId, true);
    if (idx < args.size())
        applyNameValuePairs(scene, hid, args, idx, mr);

    const keel::usize n = keel::min(xVec.numel(), yVec.numel());
    const keel::f64 *xvp = n > 0 ? xVec.data<keel::f64>() : nullptr;
    const keel::f64 *yvp = n > 0 ? yVec.data<keel::f64>() : nullptr;
    keel::f64 xlo = keel::Limits<keel::f64>::infinity(), xhi = -keel::Limits<keel::f64>::infinity();
    keel::f64 ylo = keel::Limits<keel::f64>::infinity(), yhi = -keel::Limits<keel::f64>::infinity();
    for (keel::usize i = 0; i < n; ++i) {
        const keel::f64 xv = xvp[i], yv = yvp[i];
        if (keel::is_finite(xv) && keel::is_finite(yv)) {
            xlo = keel::min(xlo, xv); xhi = keel::max(xhi, xv);
            ylo = keel::min(ylo, yv); yhi = keel::max(yhi, yv);
        }
    }
    if (!keel::is_finite(xlo) || !keel::is_finite(xhi)) { xlo = 0.0; xhi = 1.0; }
    if (!keel::is_finite(ylo) || !keel::is_finite(yhi)) { ylo = 0.0; yhi = 1.0; }
    if (xhi <= xlo) { xlo -= 0.5; xhi += 0.5; }
    if (yhi <= ylo) { ylo -= 0.5; yhi += 0.5; }

    auto makeUniformEdges = [&](keel::f64 lo, keel::f64 hi, keel::usize nb) -> Value {
        Value e = Value::matrix(1, nb + 1, ValueType::DOUBLE, mr);
        const keel::f64 dx = (hi - lo) / keel::as<keel::f64>(nb);
        for (keel::usize k = 0; k <= nb; ++k)
            e.dataMut<keel::f64>()[k] = (k == nb) ? hi : (lo + dx * keel::as<keel::f64>(k));
        return e;
    };

    if (xEdges.isEmpty()) {
        if (nbx == 0) nbx = keel::max<keel::usize>(1, keel::min<keel::usize>(20, keel::as<keel::usize>(keel::ceil(keel::sqrt(keel::as<keel::f64>(keel::max<keel::usize>(1, n)))))));
        xEdges = makeUniformEdges(xlo, xhi, nbx);
    } else {
        nbx = (xEdges.numel() >= 2) ? (xEdges.numel() - 1) : 1;
    }
    if (yEdges.isEmpty()) {
        if (nby == 0) nby = keel::max<keel::usize>(1, keel::min<keel::usize>(20, keel::as<keel::usize>(keel::ceil(keel::sqrt(keel::as<keel::f64>(keel::max<keel::usize>(1, n)))))));
        yEdges = makeUniformEdges(ylo, yhi, nby);
    } else {
        nby = (yEdges.numel() >= 2) ? (yEdges.numel() - 1) : 1;
    }

    // Bin counts (nbx x nby) — reference-engine Histogram2.Values is length(XBinEdges)-1 by length(YBinEdges)-1
    Value counts = Value::matrix(nbx, nby, ValueType::DOUBLE, mr);
    keel::f64 *countsPtr = counts.dataMut<keel::f64>();
    for (keel::usize k = 0; k < nbx * nby; ++k) countsPtr[k] = 0.0;
    keel::f64 totalCount = 0.0;
    const keel::f64 *xep = xEdges.data<keel::f64>();
    const keel::f64 *yep = yEdges.data<keel::f64>();
    auto isMonotonicEdges = [](const keel::f64 *ep, keel::usize nb) noexcept -> bool {
        if (nb == 0) return false;
        for (keel::usize b = 0; b < nb; ++b) {
            if (!keel::is_finite(ep[b]) || !keel::is_finite(ep[b + 1]) || ep[b + 1] < ep[b])
                return false;
        }
        return true;
    };
    const bool xMono = isMonotonicEdges(xep, nbx);
    const bool yMono = isMonotonicEdges(yep, nby);
    auto findBin = [](const keel::f64 *ep, keel::usize nb, bool isMono, keel::f64 v) noexcept -> keel::i64 {
        if (!isMono) {
            for (keel::usize b = 0; b < nb; ++b) {
                const keel::f64 e0 = ep[b], e1 = ep[b + 1];
                if (b + 1 == nb ? (v >= e0 && v <= e1) : (v >= e0 && v < e1))
                    return keel::as<keel::i64>(b);
            }
            return -1;
        }
        if (!(v >= ep[0]) || !(v <= ep[nb]))
            return -1;
        if (v == ep[nb])
            return keel::as<keel::i64>(nb - 1);
        keel::usize lo = 0, hi = nb;
        while (lo < hi) {
            const keel::usize mid = lo + (hi - lo) / 2;
            if (ep[mid] <= v)
                lo = mid + 1;
            else
                hi = mid;
        }
        if (lo == 0) return -1;
        const keel::usize b = lo - 1;
        return (v >= ep[b] && v < ep[b + 1]) ? keel::as<keel::i64>(b) : -1;
    };
    for (keel::usize i = 0; i < n; ++i) {
        const keel::f64 xv = xvp[i], yv = yvp[i];
        if (!keel::is_finite(xv) || !keel::is_finite(yv)) continue;
        const keel::i64 bx = findBin(xep, nbx, xMono, xv);
        const keel::i64 by = findBin(yep, nby, yMono, yv);
        if (bx >= 0 && by >= 0) {
            countsPtr[keel::as<keel::usize>(bx) + keel::as<keel::usize>(by) * nbx] += 1.0;
            totalCount += 1.0;
        }
    }

    // Apply Normalization ('count'|'probability'|'pdf'|'countdensity'|'cumcount'|'cdf')
    const keel::String norm = scene.getProperty(hid, "Normalization", mr).toString();
    Value vals = Value::matrix(nbx, nby, ValueType::DOUBLE, mr);
    for (keel::usize by = 0; by < nby; ++by) {
        const keel::f64 dy = yep[by + 1] - yep[by];
        for (keel::usize bx = 0; bx < nbx; ++bx) {
            const keel::f64 dx = xep[bx + 1] - xep[bx];
            const keel::usize idx2 = bx + by * nbx;
            const keel::f64 c = counts.data<keel::f64>()[idx2];
            if (asciiEqualNoCase(norm, "pdf")) {
                const keel::f64 area = dx * dy;
                vals.dataMut<keel::f64>()[idx2] = (totalCount > 0.0 && area > 0.0) ? c / (totalCount * area) : 0.0;
            } else if (asciiEqualNoCase(norm, "probability")) {
                vals.dataMut<keel::f64>()[idx2] = (totalCount > 0.0) ? c / totalCount : 0.0;
            } else if (asciiEqualNoCase(norm, "countdensity")) {
                const keel::f64 area = dx * dy;
                vals.dataMut<keel::f64>()[idx2] = (area > 0.0) ? c / area : 0.0;
            } else {
                vals.dataMut<keel::f64>()[idx2] = c;
            }
        }
    }

    Value dataMat = Value::matrix(n, 2, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < n; ++i) {
        dataMat.dataMut<keel::f64>()[i] = xvp[i];
        dataMat.dataMut<keel::f64>()[i + n] = yvp[i];
    }
    Value numBinsV = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    numBinsV.dataMut<keel::f64>()[0] = keel::as<keel::f64>(nbx);
    numBinsV.dataMut<keel::f64>()[1] = keel::as<keel::f64>(nby);
    Value binW = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    binW.dataMut<keel::f64>()[0] = xep[1] - xep[0];
    binW.dataMut<keel::f64>()[1] = yep[1] - yep[0];
    Value xLim = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    xLim.dataMut<keel::f64>()[0] = xep[0];
    xLim.dataMut<keel::f64>()[1] = xep[nbx];
    Value yLim = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    yLim.dataMut<keel::f64>()[0] = yep[0];
    yLim.dataMut<keel::f64>()[1] = yep[nby];

    if (scene.hasNode(hid)) {
        scene.seedProperty(hid, "Data", keel::move(dataMat), mr);
        scene.seedProperty(hid, "XBinEdges", keel::move(xEdges), mr);
        scene.seedProperty(hid, "YBinEdges", keel::move(yEdges), mr);
        scene.seedProperty(hid, "BinCounts", keel::move(counts), mr);
        scene.seedProperty(hid, "Values", keel::move(vals), mr);
        scene.seedProperty(hid, "NumBins", keel::move(numBinsV), mr);
        scene.seedProperty(hid, "BinWidth", keel::move(binW), mr);
        scene.seedProperty(hid, "XBinLimits", keel::move(xLim), mr);
        scene.seedProperty(hid, "YBinLimits", keel::move(yLim), mr);
    }

    const keel::String ds = scene.getProperty(hid, "DisplayStyle", mr).toString();
    if (asciiEqualNoCase(ds, "tile")) {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = 0.0; vw.dataMut<keel::f64>()[1] = 90.0;
        scene.setProperty(axId, "View", vw, mr);
        scene.setProperty(axId, "Box", Value::fromString("on", mr), mr);
    } else {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
        scene.setProperty(axId, "View", vw, mr);
        if (!scene.isHoldOn(axId)) {
            scene.setProperty(axId, "XGrid", Value::fromString("on", mr), mr);
            scene.setProperty(axId, "YGrid", Value::fromString("on", mr), mr);
            scene.setProperty(axId, "ZGrid", Value::fromString("on", mr), mr);
        }
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(hid, mr) : Value();
}

// ── heatmap ─────────────────────────────────────────────────────────────

void scene_heatmap(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;

    NodeId parentId = kInvalidNodeId;
    Value savedPos;
    SubplotSlot spSlot;

    if (!args.empty()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h)) {
            if (scene.classOf(h) == ClassId::Figure || scene.classOf(h) == ClassId::TiledChartLayout) {
                parentId = h;
                idx = 1;
            }
        }
    }
    if (parentId == kInvalidNodeId) {
        const NodeId curAx = scene.currentAxesId();
        if (scene.classOf(curAx) == ClassId::Axes && scene.childIds(curAx).empty()) {
            // Replace an empty Cartesian Axes (e.g. subplot(3,2,4)) with HeatmapChart in place.
            parentId = scene.parentOf(curAx);
            savedPos = scene.getProperty(curAx, "Position", mr);
            spSlot = scene.subplotSlotOf(curAx);
            scene.deleteNode(curAx);
        } else {
            parentId = scene.ensureCurrentFigure();
        }
    }

    Value xData, yData, cData;
    if (idx + 2 < args.size() && !args[idx].isStruct() && args[idx + 2].isNumeric()) {
        xData = args[idx++];
        yData = args[idx++];
        cData = ensure2DDouble(args[idx++], mr);
    } else if (idx < args.size() && args[idx].isNumeric()) {
        cData = ensure2DDouble(args[idx++], mr);
    }

    const NodeId hmid = scene.createChartNode(ClassId::HeatmapChart, parentId, false);
    if (scene.hasNode(hmid)) {
        scene.setSubplotSlot(hmid, spSlot);
        if (savedPos.numel() == 4)
            scene.seedProperty(hmid, "Position", savedPos, mr);
        if (!xData.isEmpty()) {
            scene.seedProperty(hmid, "XData", xData, mr);
            scene.seedProperty(hmid, "XDisplayData", xData, mr);
            if (xData.isCell() || xData.isText())
                scene.seedProperty(hmid, "XDisplayLabels", xData, mr);
        }
        if (!yData.isEmpty()) {
            scene.seedProperty(hmid, "YData", yData, mr);
            scene.seedProperty(hmid, "YDisplayData", yData, mr);
            if (yData.isCell() || yData.isText())
                scene.seedProperty(hmid, "YDisplayLabels", yData, mr);
        }
        if (!cData.isEmpty()) {
            scene.seedProperty(hmid, "ColorData", cData, mr);
            scene.seedProperty(hmid, "ColorDisplayData", cData, mr);
            keel::f64 clo = keel::Limits<keel::f64>::infinity(), chi = -keel::Limits<keel::f64>::infinity();
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> cdv = numkit::coerce::viewDouble(cData, scratch);
            for (keel::usize i = 0; i < cdv.size(); ++i) {
                const keel::f64 v = cdv[i];
                if (keel::is_finite(v)) { clo = keel::min(clo, v); chi = keel::max(chi, v); }
            }
            if (keel::is_finite(clo) && keel::is_finite(chi) && chi > clo) {
                Value cl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
                cl.dataMut<keel::f64>()[0] = clo; cl.dataMut<keel::f64>()[1] = chi;
                scene.seedProperty(hmid, "ColorLimits", keel::move(cl), mr);
            }
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, hmid, args, idx, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(hmid, mr) : Value();
}

// ── imshow / hist / waterfall / ribbon / comet / comet3 / ezplot3 / fplot3 / gscatter / boxplot / probplot / rectangle ──

void scene_imshow(keel::ArrayRef<Value> args, keel::usize nargout,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty()) {
        outs[0] = Value();
        return;
    }

    keel::usize idx = 0;
    NodeId parentAx = kInvalidNodeId;
    Value imgArg = args[idx++];
    if (imgArg.isText()) {
        // imshow(filename, ...) — load via imread if available
        if (const ExternalFunc *ir = ctx.engine->findExternal("imread", ctx.env)) {
            Value outV[1];
            (*ir)(keel::ArrayRef<Value>(&imgArg, 1), 1, keel::MutArrayRef<Value>(outV, 1), ctx);
            imgArg = keel::move(outV[0]);
        }
    }

    bool autoScale = false;
    Value climArg;
    Value cmapArg;
    if (idx < args.size()) {
        if (args[idx].isEmpty() && args[idx].isNumeric()) {
            autoScale = true;
            ++idx;
        } else if (args[idx].isNumeric() && args[idx].numel() == 2) {
            climArg = args[idx++];
        } else if (args[idx].isNumeric() && args[idx].dims().cols() == 3 && args[idx].dims().rows() > 1) {
            cmapArg = args[idx++];
        }
    }
    // Scan optional NV pairs for Parent / DisplayRange / Colormap
    keel::Array<keel::usize> imgNVIdx(mr);
    for (keel::usize i = idx; i + 1 < args.size(); i += 2) {
        if (!args[i].isText())
            break;
        const keel::String nm = args[i].toString();
        if (asciiEqualNoCase(nm, "Parent")) {
            NodeId h = kInvalidNodeId;
            if (extractSceneHandle(args[i + 1], h) && isAxesLike(scene, h))
                parentAx = h;
        } else if (asciiEqualNoCase(nm, "DisplayRange")) {
            if (args[i + 1].isEmpty()) autoScale = true;
            else if (args[i + 1].isNumeric() && args[i + 1].numel() == 2) climArg = args[i + 1];
        } else if (asciiEqualNoCase(nm, "Colormap")) {
            cmapArg = args[i + 1];
        } else if (asciiEqualNoCase(nm, "InitialMagnification") || asciiEqualNoCase(nm, "Border")
                   || asciiEqualNoCase(nm, "Interpolation") || asciiEqualNoCase(nm, "Reduce")) {
            // Accepted display options (no-op in scene DOM).
        } else if (schemaFor(ClassId::Image).findExactNoCase(nm) != nullptr) {
            imgNVIdx.push_back(i);
        }
    }

    const NodeId axId = scene.prepareAxesForPlot(parentAx, true);
    const NodeId iid = scene.createChartNode(ClassId::Image, axId, false);
    if (scene.hasNode(iid)) {
        if (!imgArg.isEmpty()) {
            scene.seedProperty(iid, "CData", imgArg, mr);
            Value defX = Value::matrix(1, 2, ValueType::DOUBLE, mr);
            defX.dataMut<keel::f64>()[0] = 1.0;
            defX.dataMut<keel::f64>()[1] = keel::as<keel::f64>(keel::max<keel::usize>(1, imgArg.dims().cols()));
            Value defY = Value::matrix(1, 2, ValueType::DOUBLE, mr);
            defY.dataMut<keel::f64>()[0] = 1.0;
            defY.dataMut<keel::f64>()[1] = keel::as<keel::f64>(keel::max<keel::usize>(1, imgArg.dims().rows()));
            scene.seedProperty(iid, "XData", keel::move(defX), mr);
            scene.seedProperty(iid, "YData", keel::move(defY), mr);
        }
        scene.seedProperty(iid, "CDataMapping",
                      Value::fromString(cmapArg.isEmpty() ? "scaled" : "direct", mr), mr);
    }
    for (keel::usize i : imgNVIdx)
        scene.setProperty(iid, args[i].toString(), args[i + 1], mr);

    scene.setProperty(axId, "YDir", Value::fromString("reverse", mr), mr);
    scene.setProperty(axId, "Visible", Value::fromString("off", mr), mr);
    scene.setProperty(axId, "XLimitMethod", Value::fromString("tight", mr), mr);
    scene.setProperty(axId, "YLimitMethod", Value::fromString("tight", mr), mr);
    Value dar = Value::matrix(1, 3, ValueType::DOUBLE, mr);
    dar.dataMut<keel::f64>()[0] = 1.0; dar.dataMut<keel::f64>()[1] = 1.0; dar.dataMut<keel::f64>()[2] = 1.0;
    scene.setProperty(axId, "DataAspectRatio", keel::move(dar), mr);
    if (!imgArg.isEmpty() && scene.hasNode(iid)) {
        const keel::usize imgCols = keel::max<keel::usize>(1, imgArg.dims().cols());
        const keel::usize imgRows = keel::max<keel::usize>(1, imgArg.dims().rows());
        keel::f64 x0 = 1.0, x1 = keel::as<keel::f64>(imgCols);
        keel::f64 y0 = 1.0, y1 = keel::as<keel::f64>(imgRows);
        {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const Value xd = scene.getProperty(iid, "XData", mr);
            if (xd.isNumeric() && !xd.isEmpty()) {
                const keel::ArrayRef<keel::f64> xdv = numkit::coerce::viewDouble(xd, scratch);
                x0 = xdv[0];
                x1 = xdv[xdv.size() - 1];
                if (x1 < x0) keel::swap(x0, x1);
            }
            const Value yd = scene.getProperty(iid, "YData", mr);
            if (yd.isNumeric() && !yd.isEmpty()) {
                const keel::ArrayRef<keel::f64> ydv = numkit::coerce::viewDouble(yd, scratch);
                y0 = ydv[0];
                y1 = ydv[ydv.size() - 1];
                if (y1 < y0) keel::swap(y0, y1);
            }
        }
        const keel::f64 hx = (imgCols > 1) ? (0.5 * (x1 - x0) / keel::as<keel::f64>(imgCols - 1)) : 0.5;
        const keel::f64 hy = (imgRows > 1) ? (0.5 * (y1 - y0) / keel::as<keel::f64>(imgRows - 1)) : 0.5;
        Value xl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        xl.dataMut<keel::f64>()[0] = x0 - hx;
        xl.dataMut<keel::f64>()[1] = x1 + hx;
        scene.setProperty(axId, "XLim", keel::move(xl), mr);
        Value yl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        yl.dataMut<keel::f64>()[0] = y0 - hy;
        yl.dataMut<keel::f64>()[1] = y1 + hy;
        scene.setProperty(axId, "YLim", keel::move(yl), mr);
    }
    if (parentAx == kInvalidNodeId && !imgArg.isEmpty()) {
        const NodeId figId = scene.containingFigure(axId);
        bool singleStandaloneAxes = (scene.hasNode(figId) && scene.hasNode(axId)
                                     && scene.subplotSlotOf(axId).rows == 0
                                     && scene.parentOf(axId) == figId);
        if (singleStandaloneAxes) {
            keel::usize axesCount = 0;
            for (NodeId cid : scene.childIds(figId)) {
                const ClassId chCls = scene.classOf(cid);
                if (chCls == ClassId::Axes || chCls == ClassId::PolarAxes) {
                    ++axesCount;
                }
            }
            singleStandaloneAxes = (axesCount == 1);
        }
        if (singleStandaloneAxes) {
            const keel::f64 imgW = keel::as<keel::f64>(keel::max<keel::usize>(1, imgArg.dims().cols()));
            const keel::f64 imgH = keel::as<keel::f64>(keel::max<keel::usize>(1, imgArg.dims().rows()));
            const keel::f64 figW = keel::clamp(imgW + 168.0, 328.0, 1200.0);
            const keel::f64 figH = keel::clamp(imgH + 82.0, 202.0, 900.0);
            keel::f64 dispW = imgW, dispH = imgH;
            const keel::f64 maxW = figW - 60.0, maxH = figH - 60.0;
            if (dispW > maxW || dispH > maxH) {
                const keel::f64 sc = keel::min(maxW / dispW, maxH / dispH);
                dispW *= sc; dispH *= sc;
            }
            const Value curFp = scene.getProperty(figId, "Position", mr);
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> fpv = (!curFp.isEmpty() && curFp.isNumeric())
                ? numkit::coerce::viewDouble(curFp, scratch) : keel::ArrayRef<keel::f64>{};
            Value newFp = Value::matrix(1, 4, ValueType::DOUBLE, mr);
            newFp.dataMut<keel::f64>()[0] = (fpv.size() >= 1) ? fpv[0] : 50.0;
            newFp.dataMut<keel::f64>()[1] = (fpv.size() >= 2) ? fpv[1] : 50.0;
            newFp.dataMut<keel::f64>()[2] = figW;
            newFp.dataMut<keel::f64>()[3] = figH;
            scene.setProperty(figId, "Position", keel::move(newFp), mr);
            Value axPos = Value::matrix(1, 4, ValueType::DOUBLE, mr);
            axPos.dataMut<keel::f64>()[0] = (figW - dispW) / (2.0 * figW);
            axPos.dataMut<keel::f64>()[1] = (figH - dispH + 32.0) / (2.0 * figH);
            axPos.dataMut<keel::f64>()[2] = dispW / figW;
            axPos.dataMut<keel::f64>()[3] = dispH / figH;
            scene.seedProperty(axId, "Position", keel::move(axPos), mr);
        }
    }
    if (!cmapArg.isEmpty()) {
        scene.setProperty(axId, "Colormap", cmapArg, mr);
    } else if (!imgArg.isEmpty() && imgArg.dims().ndim() <= 2) {
        Value grayCmap = Value::matrix(256, 3, ValueType::DOUBLE, mr);
        keel::f64 *gp = grayCmap.dataMut<keel::f64>();
        for (keel::usize k = 0; k < 256; ++k) {
            const keel::f64 g = keel::as<keel::f64>(k) / 255.0;
            gp[k] = g;
            gp[k + 256] = g;
            gp[k + 512] = g;
        }
        scene.setProperty(axId, "Colormap", keel::move(grayCmap), mr);
    }

    if (!climArg.isEmpty()) {
        scene.setProperty(axId, "CLim", climArg, mr);
    } else if (autoScale && !imgArg.isEmpty()) {
        keel::f64 lo = keel::Limits<keel::f64>::infinity();
        keel::f64 hi = -keel::Limits<keel::f64>::infinity();
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> imgv = numkit::coerce::viewDouble(imgArg, scratch);
        for (keel::usize k = 0; k < imgv.size(); ++k) {
            const keel::f64 v = imgv[k];
            if (keel::is_finite(v)) { lo = keel::min(lo, v); hi = keel::max(hi, v); }
        }
        if (keel::is_finite(lo) && keel::is_finite(hi)) {
            if (hi <= lo) { lo -= 0.5; hi += 0.5; }
            Value cl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
            cl.dataMut<keel::f64>()[0] = lo; cl.dataMut<keel::f64>()[1] = hi;
            scene.setProperty(axId, "CLim", keel::move(cl), mr);
        }
    } else if (cmapArg.isEmpty() && !imgArg.isEmpty() && imgArg.dims().ndim() <= 2) {
        Value cl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        if (imgArg.type() == ValueType::UINT8) { cl.dataMut<keel::f64>()[0] = 0.0; cl.dataMut<keel::f64>()[1] = 255.0; }
        else if (imgArg.type() == ValueType::UINT16) { cl.dataMut<keel::f64>()[0] = 0.0; cl.dataMut<keel::f64>()[1] = 65535.0; }
        else if (imgArg.type() == ValueType::INT8) { cl.dataMut<keel::f64>()[0] = -128.0; cl.dataMut<keel::f64>()[1] = 127.0; }
        else if (imgArg.type() == ValueType::INT16) { cl.dataMut<keel::f64>()[0] = -32768.0; cl.dataMut<keel::f64>()[1] = 32767.0; }
        else { cl.dataMut<keel::f64>()[0] = 0.0; cl.dataMut<keel::f64>()[1] = 1.0; }
        scene.setProperty(axId, "CLim", keel::move(cl), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(iid, mr) : Value();
}

void scene_hist(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.empty()) {
        outs[0] = Value();
        return;
    }

    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    if (idx >= args.size()) {
        outs[0] = Value();
        return;
    }
    const Value &data = args[idx++];
    Value centers;
    Value counts;
    keel::f64 bw = 1.0;

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(data, scratch);
    if (idx < args.size() && args[idx].isNumeric() && args[idx].numel() > 1) {
        const keel::usize bins = args[idx].numel();
        centers = Value::matrix(1, bins, ValueType::DOUBLE, mr);
        counts = Value::matrix(1, bins, ValueType::DOUBLE, mr);
        numkit::coerce::copyAsDouble(args[idx], centers.dataMut<keel::f64>());
        const keel::f64 *cd = centers.data<keel::f64>();
        bw = (bins >= 2) ? keel::abs(cd[1] - cd[0]) : 1.0;
        if (!(bw > 0.0) || !keel::is_finite(bw)) bw = 1.0;
        for (keel::usize i = 0; i < dv.size(); ++i) {
            const keel::f64 v = dv[i];
            if (keel::is_nan(v)) continue;
            keel::usize b = 0;
            while (b + 1 < bins && v > 0.5 * (cd[b] + cd[b + 1]))
                ++b;
            counts.dataMut<keel::f64>()[b] += 1.0;
        }
    } else {
        const keel::i32 bins = (idx < args.size() && args[idx].isNumeric() && !args[idx].isEmpty())
            ? keel::max<keel::i32>(1, keel::as<keel::i32>(args[idx].toScalar()))
            : 10;
        keel::f64 mn = keel::Limits<keel::f64>::infinity();
        keel::f64 mx = -keel::Limits<keel::f64>::infinity();
        for (keel::usize i = 0; i < dv.size(); ++i) {
            const keel::f64 v = dv[i];
            if (keel::is_finite(v)) { mn = keel::min(mn, v); mx = keel::max(mx, v); }
        }
        if (!keel::is_finite(mn)) { mn = 0.0; mx = 1.0; }
        bw = (mx - mn) / keel::as<keel::f64>(bins);
        if (!(bw > 0.0) || !keel::is_finite(bw)) bw = 1.0;
        centers = Value::matrix(1, keel::as<keel::usize>(bins), ValueType::DOUBLE, mr);
        counts = Value::matrix(1, keel::as<keel::usize>(bins), ValueType::DOUBLE, mr);
        for (keel::i32 b = 0; b < bins; ++b)
            centers.dataMut<keel::f64>()[keel::as<keel::usize>(b)] = mn + bw * (keel::as<keel::f64>(b) + 0.5);
        for (keel::usize i = 0; i < dv.size(); ++i) {
            const keel::f64 v = dv[i];
            if (!keel::is_finite(v)) continue;
            keel::i32 b = keel::as<keel::i32>(keel::floor((v - mn) / bw));
            if (b >= bins) b = bins - 1;
            if (b < 0) b = 0;
            counts.dataMut<keel::f64>()[keel::as<keel::usize>(b)] += 1.0;
        }
    }

    if (nargout >= 1) {
        outs[0] = keel::move(counts);
        if (nargout >= 2 && outs.size() >= 2)
            outs[1] = keel::move(centers);
        return;
    }

    // nargout == 0: render as Patch bar histogram (matches reference `hist` scene object type).
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true);
    const NodeId pid = scene.createChartNode(ClassId::Patch, axId, true);
    const keel::usize M = centers.numel();
    if (M > 0) {
        const keel::usize nVerts = 5 * M + 1;
        Value verts = Value::matrix(nVerts, 2, ValueType::DOUBLE, mr);
        Value faces = Value::matrix(M, 4, ValueType::DOUBLE, mr);
        keel::f64 *vd = verts.dataMut<keel::f64>();
        keel::f64 *fd = faces.dataMut<keel::f64>();
        const keel::f64 *cd = centers.data<keel::f64>();
        const keel::f64 *yd = counts.data<keel::f64>();
        const keel::f64 halfW = 0.5 * bw;
        for (keel::usize k = 0; k < M; ++k) {
            const keel::f64 xL = cd[k] - halfW;
            const keel::f64 xR = cd[k] + halfW;
            const keel::f64 h = yd[k];
            const keel::usize base = 5 * k;
            vd[base + 0] = xL; vd[base + 0 + nVerts] = 0.0;
            vd[base + 1] = xL; vd[base + 1 + nVerts] = 0.0;
            vd[base + 2] = xL; vd[base + 2 + nVerts] = h;
            vd[base + 3] = xR; vd[base + 3 + nVerts] = h;
            vd[base + 4] = xR; vd[base + 4 + nVerts] = 0.0;
            fd[k + 0 * M] = keel::as<keel::f64>(base + 2);
            fd[k + 1 * M] = keel::as<keel::f64>(base + 3);
            fd[k + 2 * M] = keel::as<keel::f64>(base + 4);
            fd[k + 3 * M] = keel::as<keel::f64>(base + 5);
        }
        vd[5 * M] = cd[M - 1] + halfW;
        vd[5 * M + nVerts] = 0.0;
        if (scene.hasNode(pid)) {
            scene.seedProperty(pid, "Vertices", keel::move(verts), mr);
            scene.seedProperty(pid, "Faces", keel::move(faces), mr);
        }
        scene.syncPatchVerticesAndData(pid, "Vertices", mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = Value();
}


constexpr SceneBuiltinEntry kEntries[] = {
    {"bar",     "boxchart",     &scene_boxchart},
    {"bar",     "histogram2",   &scene_histogram2},
    {"image",   "imshow",       &scene_imshow},
    {"image",   "heatmap",      &scene_heatmap},
    {"bar",     "hist",         &scene_hist},
};

} // anonymous namespace

void registerChartsBoxHeatmapImshow(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
