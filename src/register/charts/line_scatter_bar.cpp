// src/register/charts_line_scatter_bar.cpp
#include "register/charts/charts_common.hpp"

#include <keel/arena.h>
#include <keel/array.h>
#include <keel/vmath.h>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx::detail {

namespace {

void plotCore(keel::ArrayRef<Value> args, keel::usize nargout,
              keel::MutArrayRef<Value> outs, CallContext &ctx,
              keel::StringRef xScale, keel::StringRef yScale, bool clearOnReplace)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    NodeId explicitParent = kInvalidNodeId;
    const NodeId leadingAx = resolvePlotTargetAxes(scene, args, idx, &explicitParent);
    const NodeId preAx = (leadingAx != kInvalidNodeId) ? leadingAx : scene.currentAxesId();
    const bool wasHoldOn = (preAx != kInvalidNodeId) && scene.isHoldOn(preAx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, clearOnReplace);
    const NodeId createParent = (explicitParent != kInvalidNodeId
                                 && (scene.classOf(explicitParent) == ClassId::Group
                                     || scene.classOf(explicitParent) == ClassId::HgTransform))
                                    ? explicitParent : axId;

    const ClassSchema &lineSchema = schemaFor(ClassId::Line);
    keel::Array<NodeId> created(mr);
    keel::usize nvStart = args.size();

    while (idx < args.size()) {
        if (args[idx].isStruct()) {
            nvStart = idx;
            break;
        }
        if (args[idx].isText()) {
            nvStart = idx;
            break;
        }
        if (!isPlottableCoord(args[idx])) {
            ++idx;
            continue;
        }
        const Value &a0 = args[idx++];
        const Value *yPtr = nullptr;
        if (idx < args.size() && isPlottableCoord(args[idx])) {
            yPtr = &args[idx++];
        }
        ParsedLineSpec ls;
        if (idx < args.size() && args[idx].isText()) {
            const keel::String tok = args[idx].toString();
            const bool isPropName = ((args.size() - idx) % 2 == 0) && (lineSchema.findExactNoCase(tok) != nullptr);
            if (!isPropName) {
                ParsedLineSpec cand = parseLineSpec(tok, mr);
                if (cand.valid) {
                    ls = keel::move(cand);
                    ++idx;
                }
            }
        }

        auto addOneLine = [&](const Value &xv, const Value &yv) {
            if (xv.isEmpty() || yv.isEmpty())
                return;
            const NodeId lid = scene.createChartNode(ClassId::Line, createParent, true);
            if (scene.hasNode(lid)) {
                scene.seedProperty(lid, "XData", xv, mr);
                scene.seedProperty(lid, "YData", yv, mr);
            }
            applyLineSpecToNode(scene, lid, ls, mr);
            created.push_back(lid);
        };

        if (yPtr == nullptr) {
            // plot(Y) — complex vector plots real vs imag; matrix plots each column vs 1:rows.
            if (a0.isComplex()) {
                const keel::usize n = a0.numel();
                Value xv = Value::forDimsUninit(Dims(1, n), ValueType::DOUBLE, mr);
                Value yv = Value::forDimsUninit(Dims(1, n), ValueType::DOUBLE, mr);
                if (n > 0) {
                    keel::ArenaTemp scratch = keel::get_scratch(mr);
                    const auto cv = numkit::coerce::viewComplex(a0, scratch);
                    keel::vmath::real(cv.data(), xv.dataMut<keel::f64>(), n);
                    keel::vmath::imag(cv.data(), yv.dataMut<keel::f64>(), n);
                }
                addOneLine(xv, yv);
            } else if (a0.dims().rows() > 1 && a0.dims().cols() > 1) {
                const Value xv = makeRange1N(a0.dims().rows(), mr);
                for (keel::usize c = 0; c < a0.dims().cols(); ++c)
                    addOneLine(xv, extractColAsRowVec(a0, c, mr));
            } else {
                const Value yv = flattenToRowVec(a0, mr);
                const Value xv = makeRange1N(yv.numel(), mr);
                addOneLine(xv, yv);
            }
        } else {
            const Value &xArg = a0;
            const Value &yArg = *yPtr;
            const bool xVec = (xArg.dims().rows() == 1 || xArg.dims().cols() == 1);
            const bool yMat = (yArg.dims().rows() > 1 && yArg.dims().cols() > 1);
            if (xVec && yMat) {
                const Value xv = flattenToRowVec(xArg, mr);
                if (yArg.dims().rows() == xv.numel()) {
                    for (keel::usize c = 0; c < yArg.dims().cols(); ++c)
                        addOneLine(xv, extractColAsRowVec(yArg, c, mr));
                } else if (yArg.dims().cols() == xv.numel()) {
                    for (keel::usize r = 0; r < yArg.dims().rows(); ++r)
                        addOneLine(xv, extractRowAsRowVec(yArg, r, mr));
                } else {
                    addOneLine(xv, flattenToRowVec(yArg, mr));
                }
            } else if (!xVec && !yMat && (xArg.dims().rows() > 1 && xArg.dims().cols() > 1)) {
                const Value yv = flattenToRowVec(yArg, mr);
                if (xArg.dims().rows() == yv.numel()) {
                    for (keel::usize c = 0; c < xArg.dims().cols(); ++c)
                        addOneLine(extractColAsRowVec(xArg, c, mr), yv);
                } else {
                    for (keel::usize r = 0; r < xArg.dims().rows(); ++r)
                        addOneLine(extractRowAsRowVec(xArg, r, mr), yv);
                }
            } else if (!xVec && yMat && xArg.dims() == yArg.dims()) {
                for (keel::usize c = 0; c < yArg.dims().cols(); ++c)
                    addOneLine(extractColAsRowVec(xArg, c, mr), extractColAsRowVec(yArg, c, mr));
            } else if (xArg.numel() > 1 && yArg.numel() == 1) {
                // plot(vec, scalar) -> N 1-point lines (matches reference behavior).
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> xvv = numkit::coerce::viewDouble(xArg, scratch);
                const Value ys = Value::scalar(numkit::coerce::viewDouble(yArg, scratch)[0], mr);
                for (keel::usize k = 0; k < xvv.size(); ++k)
                    addOneLine(Value::scalar(xvv[k], mr), ys);
            } else if (yArg.numel() > 1 && xArg.numel() == 1) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const keel::ArrayRef<keel::f64> yvv = numkit::coerce::viewDouble(yArg, scratch);
                const Value xs = Value::scalar(numkit::coerce::viewDouble(xArg, scratch)[0], mr);
                for (keel::usize k = 0; k < yvv.size(); ++k)
                    addOneLine(xs, Value::scalar(yvv[k], mr));
            } else {
                addOneLine(flattenToRowVec(xArg, mr), flattenToRowVec(yArg, mr));
            }
        }
    }

    if (created.empty() && clearOnReplace && !wasHoldOn) {
        if (scene.classOf(axId) == ClassId::Axes)
            scene.seedProperty(axId, "Box", Value::fromString("off", mr), mr);
    }

    if (created.empty() && !clearOnReplace) {
        // Low-level line('XData', ..., 'YData', ...) form
        const NodeId lid = scene.createChartNode(ClassId::Line, createParent, true);
        if (scene.hasNode(lid)) {
            Value def = Value::matrix(1, 2, ValueType::DOUBLE, mr);
            def.dataMut<keel::f64>()[0] = 0.0; def.dataMut<keel::f64>()[1] = 1.0;
            scene.seedProperty(lid, "XData", def, mr);
            scene.seedProperty(lid, "YData", def, mr);
        }
        created.push_back(lid);
    }

    if (nvStart < args.size() && !created.empty())
        applyNameValuePairsToAll(scene, created.as_ref(), args, nvStart, mr);

    if (!wasHoldOn) {
        if (!xScale.empty()) scene.setProperty(axId, "XScale", Value::fromString(xScale, mr), mr);
        if (!yScale.empty()) scene.setProperty(axId, "YScale", Value::fromString(yScale, mr), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);

    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void scene_plot(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ plotCore(a, no, o, c, nullptr, nullptr, true); }
void scene_semilogx(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ plotCore(a, no, o, c, "log", nullptr, true); }
void scene_semilogy(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ plotCore(a, no, o, c, nullptr, "log", true); }
void scene_loglog(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ plotCore(a, no, o, c, "log", "log", true); }

void scene_line(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    NodeId explicitParent = kInvalidNodeId;
    const NodeId leadingAx = resolvePlotTargetAxes(scene, args, idx, &explicitParent);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, false);
    const NodeId createParent = (explicitParent != kInvalidNodeId
                                 && (scene.classOf(explicitParent) == ClassId::Group
                                     || scene.classOf(explicitParent) == ClassId::HgTransform))
                                    ? explicitParent : axId;

    // Check 3-arg numeric form: line(x, y, z, NV...)
    if (idx + 2 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric() && args[idx + 2].isNumeric()) {
        const NodeId lid = scene.createChartNode(ClassId::Line, createParent, true);
        if (scene.hasNode(lid)) {
            scene.seedProperty(lid, "XData", flattenToRowVec(args[idx], mr), mr);
            scene.seedProperty(lid, "YData", flattenToRowVec(args[idx + 1], mr), mr);
            scene.seedProperty(lid, "ZData", flattenToRowVec(args[idx + 2], mr), mr);
        }
        if (idx + 3 < args.size())
            applyNameValuePairs(scene, lid, args, idx + 3, mr);
        scene.recomputeAxesAutoLimits(axId, mr);
        outs[0] = (nargout >= 1) ? scene.makeHandleValue(lid, mr) : Value();
        return;
    }
    plotCore(args, nargout, outs, ctx, nullptr, nullptr, false);
}

void scene_plot3(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    NodeId explicitParent = kInvalidNodeId;
    const NodeId leadingAx = resolvePlotTargetAxes(scene, args, idx, &explicitParent);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, true);
    const NodeId createParent = (explicitParent != kInvalidNodeId
                                 && (scene.classOf(explicitParent) == ClassId::Group
                                     || scene.classOf(explicitParent) == ClassId::HgTransform))
                                    ? explicitParent : axId;

    const ClassSchema &lineSchema = schemaFor(ClassId::Line);
    keel::Array<NodeId> created(mr);
    keel::usize nvStart = args.size();
    while (idx + 2 < args.size() && isPlottableCoord(args[idx]) && isPlottableCoord(args[idx + 1]) && isPlottableCoord(args[idx + 2])) {
        const Value &xa = args[idx];
        const Value &ya = args[idx + 1];
        const Value &za = args[idx + 2];
        idx += 3;
        ParsedLineSpec ls;
        if (idx < args.size() && args[idx].isText()) {
            const keel::String tok = args[idx].toString();
            if (!(((args.size() - idx) % 2 == 0) && lineSchema.findExactNoCase(tok) != nullptr)) {
                ParsedLineSpec cand = parseLineSpec(tok, mr);
                if (cand.valid) { ls = keel::move(cand); ++idx; }
            }
        }
        auto addOne3D = [&](const Value &xv, const Value &yv, const Value &zv) {
            const NodeId lid = scene.createChartNode(ClassId::Line, createParent, true);
            if (scene.hasNode(lid)) {
                scene.seedProperty(lid, "XData", xv, mr);
                scene.seedProperty(lid, "YData", yv, mr);
                scene.seedProperty(lid, "ZData", zv, mr);
            }
            applyLineSpecToNode(scene, lid, ls, mr);
            created.push_back(lid);
        };
        const bool xMat = (xa.dims().rows() > 1 && xa.dims().cols() > 1);
        const bool yMat = (ya.dims().rows() > 1 && ya.dims().cols() > 1);
        const bool zMat = (za.dims().rows() > 1 && za.dims().cols() > 1);
        if (xMat || yMat || zMat) {
            const keel::usize nCols = xMat ? xa.dims().cols() : (yMat ? ya.dims().cols() : za.dims().cols());
            const Value xFlat = xMat ? Value() : flattenToRowVec(xa, mr);
            const Value yFlat = yMat ? Value() : flattenToRowVec(ya, mr);
            const Value zFlat = zMat ? Value() : flattenToRowVec(za, mr);
            for (keel::usize c = 0; c < nCols; ++c) {
                const Value xv = xMat ? extractColAsRowVec(xa, c < xa.dims().cols() ? c : xa.dims().cols() - 1, mr) : xFlat;
                const Value yv = yMat ? extractColAsRowVec(ya, c < ya.dims().cols() ? c : ya.dims().cols() - 1, mr) : yFlat;
                const Value zv = zMat ? extractColAsRowVec(za, c < za.dims().cols() ? c : za.dims().cols() - 1, mr) : zFlat;
                addOne3D(xv, yv, zv);
            }
        } else {
            addOne3D(flattenToRowVec(xa, mr), flattenToRowVec(ya, mr), flattenToRowVec(za, mr));
        }
    }
    if (idx < args.size()) nvStart = idx;
    if (nvStart < args.size() && !created.empty())
        applyNameValuePairsToAll(scene, created.as_ref(), args, nvStart, mr);

    Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
    scene.setProperty(axId, "View", vw, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

// ── scatter / scatter3 ──────────────────────────────────────────────────

void scatterCore(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx, bool is3D)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    NodeId explicitParent = kInvalidNodeId;
    const NodeId leadingAx = resolvePlotTargetAxes(scene, args, idx, &explicitParent);
    const NodeId targetCheck = (leadingAx != kInvalidNodeId) ? leadingAx : scene.currentAxesId();
    const bool wasHoldOn = (targetCheck != kInvalidNodeId) && scene.isHoldOn(targetCheck);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, is3D);
    if (!wasHoldOn) {
        if (scene.classOf(axId) == ClassId::Axes)
            scene.seedProperty(axId, "Box", Value::fromString("off", mr), mr);
    }
    const NodeId createParent = (explicitParent != kInvalidNodeId
                                 && (scene.classOf(explicitParent) == ClassId::Group
                                     || scene.classOf(explicitParent) == ClassId::HgTransform))
                                    ? explicitParent : axId;

    const NodeId sid = scene.createChartNode(ClassId::Scatter, createParent, true);
    if (idx + (is3D ? 2 : 1) < args.size()) {
        if (scene.hasNode(sid)) {
            scene.seedProperty(sid, "XData", flattenToRowVec(args[idx++], mr), mr);
            scene.seedProperty(sid, "YData", flattenToRowVec(args[idx++], mr), mr);
            if (is3D)
                scene.seedProperty(sid, "ZData", flattenToRowVec(args[idx++], mr), mr);
        }
    }
    // Optional SizeData (numeric or empty [])
    if (idx < args.size() && args[idx].isNumeric()) {
        if (!args[idx].isEmpty())
            scene.setProperty(sid, "SizeData", flattenToRowVec(args[idx], mr), mr);
        ++idx;
    }
    // Optional Color C (numeric vector/matrix or color string)
    const ClassSchema &scSchema = schemaFor(ClassId::Scatter);
    if (idx < args.size()) {
        if (args[idx].isNumeric()) {
            if (!args[idx].isEmpty())
                scene.setProperty(sid, "CData", ensure2DDouble(args[idx], mr), mr);
            ++idx;
        } else if (args[idx].isText()) {
            const keel::String tok = args[idx].toString();
            if (asciiEqualNoCase(tok, "filled")) {
                scene.setProperty(sid, "MarkerFaceColor", Value::fromString("flat", mr), mr);
                ++idx;
            } else if (!(((args.size() - idx) % 2 == 0) && scSchema.findExactNoCase(tok) != nullptr)) {
                ParsedLineSpec ls = parseLineSpec(tok, mr);
                if (ls.valid) {
                    if (!ls.color.empty()) {
                        Value rgb = parseColorSpec(Value::fromString(ls.color, mr), false, false, "CData", mr);
                        scene.setProperty(sid, "CData", rgb, mr);
                    }
                    if (!ls.marker.empty())
                        scene.setProperty(sid, "Marker", Value::fromString(ls.marker, mr), mr);
                    ++idx;
                }
            }
        }
    }
    // Check trailing 'filled' or marker token before NV pairs
    while (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "filled")) {
            scene.setProperty(sid, "MarkerFaceColor", Value::fromString("flat", mr), mr);
            ++idx;
            continue;
        }
        if (((args.size() - idx) % 2 == 0) && scSchema.findExactNoCase(tok) != nullptr)
            break;
        ParsedLineSpec ls = parseLineSpec(tok, mr);
        if (ls.valid && !ls.marker.empty()) {
            scene.setProperty(sid, "Marker", Value::fromString(ls.marker, mr), mr);
            ++idx;
            continue;
        }
        break;
    }

    if (idx < args.size())
        applyNameValuePairs(scene, sid, args, idx, mr);
    if (is3D) {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
        scene.setProperty(axId, "View", vw, mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(sid, mr) : Value();
}

void scene_scatter(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ scatterCore(a, no, o, c, false); }
void scene_scatter3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ scatterCore(a, no, o, c, true); }

// ── bar / barh ──────────────────────────────────────────────────────────

void barCore(keel::ArrayRef<Value> args, keel::usize nargout,
             keel::MutArrayRef<Value> outs, CallContext &ctx, bool horizontal)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true);

    Value xArg, yArg;
    bool hasX = false;
    keel::f64 width = 0.8;
    keel::String layout = keel::String::from("grouped", mr);
    keel::String colorSpec(mr);

    if (idx < args.size() && isPlottableCoord(args[idx])) {
        if (idx + 1 < args.size() && isPlottableCoord(args[idx + 1]) && args[idx + 1].numel() > 1) {
            xArg = args[idx++];
            yArg = args[idx++];
            hasX = true;
        } else {
            yArg = args[idx++];
        }
    }
    if (idx < args.size() && args[idx].isNumeric() && args[idx].numel() == 1) {
        width = args[idx++].toScalar();
    }
    const ClassSchema &barSchema = schemaFor(ClassId::Bar);
    while (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "grouped") || asciiEqualNoCase(tok, "stacked")
            || asciiEqualNoCase(tok, "hist") || asciiEqualNoCase(tok, "histc")) {
            if (asciiEqualNoCase(tok, "grouped") || asciiEqualNoCase(tok, "stacked"))
                layout = tok.clone(mr);
            else
                width = 1.0;
            ++idx;
            continue;
        }
        if (((args.size() - idx) % 2 == 0) && barSchema.findExactNoCase(tok) != nullptr)
            break;
        if (isColorCharOrName(tok)) {
            colorSpec = tok.clone(mr);
            ++idx;
            continue;
        }
        break;
    }

    keel::Array<NodeId> created(mr);
    auto addBar = [&](const Value &xv, const Value &yv) {
        const NodeId bid = scene.createChartNode(ClassId::Bar, axId, true);
        if (scene.hasNode(bid)) {
            scene.seedProperty(bid, "XData", xv, mr);
            scene.seedProperty(bid, "YData", yv, mr);
            scene.seedProperty(bid, "BarWidth", Value::scalar(width, mr), mr);
            scene.seedProperty(bid, "BarLayout", Value::fromString(layout, mr), mr);
            scene.seedProperty(bid, "Horizontal", Value::fromString(horizontal ? "on" : "off", mr), mr);
        }
        if (!colorSpec.empty())
            scene.setProperty(bid, "FaceColor", Value::fromString(colorSpec, mr), mr);
        created.push_back(bid);
    };

    if (!yArg.isEmpty()) {
        const bool yMat = (yArg.dims().rows() > 1 && yArg.dims().cols() > 1);
        if (!yMat) {
            const Value yv = flattenToRowVec(yArg, mr);
            const Value xv = hasX ? flattenToRowVec(xArg, mr) : makeRange1N(yv.numel(), mr);
            addBar(xv, yv);
        } else {
            const Value xv = hasX ? flattenToRowVec(xArg, mr) : makeRange1N(yArg.dims().rows(), mr);
            if (hasX && yArg.dims().cols() == xv.numel() && yArg.dims().rows() != xv.numel()) {
                for (keel::usize r = 0; r < yArg.dims().rows(); ++r)
                    addBar(xv, extractRowAsRowVec(yArg, r, mr));
            } else {
                for (keel::usize c = 0; c < yArg.dims().cols(); ++c)
                    addBar(xv, extractColAsRowVec(yArg, c, mr));
            }
        }
    }

    if (idx < args.size() && !created.empty())
        applyNameValuePairsToAll(scene, created.as_ref(), args, idx, mr);

    scene.recomputeBarEndPoints(axId, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void scene_bar(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ barCore(a, no, o, c, false); }
void scene_barh(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ barCore(a, no, o, c, true); }


constexpr SceneBuiltinEntry kEntries[] = {
    {"line",    "plot",         &scene_plot},
    {"line",    "plot3",        &scene_plot3},
    {"line",    "line",         &scene_line},
    {"line",    "semilogx",     &scene_semilogx},
    {"line",    "semilogy",     &scene_semilogy},
    {"line",    "loglog",       &scene_loglog},
    {"bar",     "scatter",      &scene_scatter},
    {"bar",     "scatter3",     &scene_scatter3},
    {"bar",     "bar",          &scene_bar},
    {"bar",     "barh",         &scene_barh},
};

} // anonymous namespace

void registerChartsLineScatterBar(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
