// src/register/charts_3d_stats_geom.cpp
#include "register/charts/charts_common.hpp"

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/format.h>
#include <keel/math.h>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/string_ops.hpp>

namespace numkit::gfx::detail {

namespace {

void scene_ribbon(keel::ArrayRef<Value> args, keel::usize nargout,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, true);

    keel::Array<const Value *> nums(mr);
    while (idx < args.size() && args[idx].isNumeric()) {
        nums.push_back(&args[idx++]);
        if (nums.size() == 3) break;
    }
    Value xv, zv;
    keel::f64 width = 0.75;
    if (nums.size() == 1) {
        zv = ensure2DDouble(*nums[0], mr);
    } else if (nums.size() == 2) {
        if (nums[1]->numel() == 1) {
            zv = ensure2DDouble(*nums[0], mr);
            width = nums[1]->toScalar();
        } else {
            xv = ensure2DDouble(*nums[0], mr);
            zv = ensure2DDouble(*nums[1], mr);
        }
    } else if (nums.size() >= 3) {
        xv = ensure2DDouble(*nums[0], mr);
        zv = ensure2DDouble(*nums[1], mr);
        width = nums[2]->toScalar();
    }

    keel::Array<NodeId> created(mr);
    if (!zv.isEmpty()) {
        const keel::usize R = zv.dims().rows();
        const keel::usize C = zv.dims().cols();
        const keel::f64 halfW = 0.5 * width;
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> xvv = xv.isEmpty() ? keel::ArrayRef<keel::f64>{} : numkit::coerce::viewDouble(xv, scratch);
        const keel::ArrayRef<keel::f64> zvv = numkit::coerce::viewDouble(zv, scratch);
        for (keel::usize c = 0; c < C; ++c) {
            const NodeId sid = scene.createChartNode(ClassId::Surface, axId, false);
            Value rx = Value::matrix(R, 2, ValueType::DOUBLE, mr);
            Value ry = Value::matrix(R, 2, ValueType::DOUBLE, mr);
            Value rz = Value::matrix(R, 2, ValueType::DOUBLE, mr);
            Value rc = Value::matrix(R, 2, ValueType::DOUBLE, mr);
            const keel::f64 cx = keel::as<keel::f64>(c + 1);
            for (keel::usize r = 0; r < R; ++r) {
                const keel::f64 yVal = (r < xvv.size()) ? xvv[r] : keel::as<keel::f64>(r + 1);
                const keel::f64 zVal = zvv[r + c * R];
                rx.dataMut<keel::f64>()[r]     = cx - halfW;
                rx.dataMut<keel::f64>()[r + R] = cx + halfW;
                ry.dataMut<keel::f64>()[r]     = yVal;
                ry.dataMut<keel::f64>()[r + R] = yVal;
                rz.dataMut<keel::f64>()[r]     = zVal;
                rz.dataMut<keel::f64>()[r + R] = zVal;
                rc.dataMut<keel::f64>()[r]     = cx;
                rc.dataMut<keel::f64>()[r + R] = cx;
            }
            if (scene.hasNode(sid)) {
                scene.seedProperty(sid, "XData", keel::move(rx), mr);
                scene.seedProperty(sid, "YData", keel::move(ry), mr);
                scene.seedProperty(sid, "ZData", keel::move(rz), mr);
                scene.seedProperty(sid, "CData", keel::move(rc), mr);
            }
            created.push_back(sid);
        }
    }
    if (idx < args.size() && !created.empty())
        applyNameValuePairsToAll(scene, created.as_ref(), args, idx, mr);
    Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
    scene.setProperty(axId, "View", vw, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void cometCore(keel::ArrayRef<Value> args, keel::usize,
               keel::MutArrayRef<Value> outs, CallContext &ctx, bool is3D)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, is3D);

    Value xv, yv, zv;
    if (!is3D) {
        if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
            xv = flattenToRowVec(args[idx++], mr);
            yv = flattenToRowVec(args[idx++], mr);
        } else if (idx < args.size() && args[idx].isNumeric()) {
            yv = flattenToRowVec(args[idx++], mr);
            xv = makeRange1N(yv.numel(), mr);
        }
    } else if (idx + 2 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric() && args[idx + 2].isNumeric()) {
        xv = flattenToRowVec(args[idx++], mr);
        yv = flattenToRowVec(args[idx++], mr);
        zv = flattenToRowVec(args[idx++], mr);
    }

    // Reference comet/comet3 creates 3 children: 1 head Line (1 point at end) + 2 AnimatedLine (body, tail).
    const NodeId headId = scene.createChartNode(ClassId::Line, axId, true);
    const NodeId bodyId = scene.createChartNode(ClassId::AnimatedLine, axId, true);
    const NodeId tailId = scene.createChartNode(ClassId::AnimatedLine, axId, true);
    if (!xv.isEmpty() && !yv.isEmpty()) {
        const keel::usize n = keel::min(xv.numel(), yv.numel());
        if (scene.hasNode(headId) && n > 0) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> xvv = numkit::coerce::viewDouble(xv, scratch);
            const keel::ArrayRef<keel::f64> yvv = numkit::coerce::viewDouble(yv, scratch);
            scene.seedProperty(headId, "XData", Value::scalar(xvv[n - 1], mr), mr);
            scene.seedProperty(headId, "YData", Value::scalar(yvv[n - 1], mr), mr);
            if (is3D && !zv.isEmpty()) {
                const keel::ArrayRef<keel::f64> zvv = numkit::coerce::viewDouble(zv, scratch);
                scene.seedProperty(headId, "ZData", Value::scalar(zvv[keel::min(n, zvv.size()) - 1], mr), mr);
            }
            scene.seedProperty(headId, "Marker", Value::fromString("o", mr), mr);
        }
        const Value *zPtr = (is3D && !zv.isEmpty()) ? &zv : nullptr;
        scene.animatedLineAddPoints(bodyId, xv, yv, zPtr, mr);
        scene.animatedLineAddPoints(tailId, xv, yv, zPtr, mr);
    }
    if (is3D) {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
        scene.setProperty(axId, "View", vw, mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = Value();
}

void scene_comet(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ cometCore(a, no, o, c, false); }
void scene_comet3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ cometCore(a, no, o, c, true); }

Value toParamHandle(const Value &v, CallContext &ctx, keel::Allocator *mr)
{
    if (v.isFuncHandle())
        return v;
    if (v.isObject() && (numkit::objects::classNameRef(v) == "sym" || numkit::objects::classNameRef(v) == "symfun")) {
        const ExternalFunc *mf = ctx.engine->findExternal("matlabFunction", ctx.env);
        if (!mf) mf = ctx.engine->findExternal("cas.matlabFunction", ctx.env);
        if (mf) {
            Value outV[1];
            (*mf)(keel::ArrayRef<Value>(&v, 1), 1, keel::MutArrayRef<Value>(outV, 1), ctx);
            return outV[0];
        }
    }
    if (v.isText()) {
        const keel::String expr = v.toString();
        if (const ExternalFunc *s2f = ctx.engine->findExternal("str2func", ctx.env)) {
            keel::String body(mr);
            if (expr.find('@') == keel::kInvalidIndex) {
                body.append("@(t) ");
                body.append(expr);
            } else {
                body.append(expr);
            }
            Value sArg = Value::fromString(body, mr);
            Value outV[1];
            (*s2f)(keel::ArrayRef<Value>(&sArg, 1), 1, keel::MutArrayRef<Value>(outV, 1), ctx);
            return outV[0];
        }
    }
    return Value();
}

void fplot3Core(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx, bool isEz)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, true);
    if (idx + 2 >= args.size()) {
        outs[0] = Value();
        return;
    }
    const Value fx = toParamHandle(args[idx++], ctx, mr);
    const Value fy = toParamHandle(args[idx++], ctx, mr);
    const Value fz = toParamHandle(args[idx++], ctx, mr);
    if (!fx.isFuncHandle() || !fy.isFuncHandle() || !fz.isFuncHandle()) {
        outs[0] = Value();
        return;
    }
    keel::f64 lo = isEz ? 0.0 : -5.0;
    keel::f64 hi = isEz ? (2.0 * keel::kPi) : 5.0;
    if (idx < args.size() && args[idx].isNumeric() && args[idx].numel() >= 2) {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> limv = numkit::coerce::viewDouble(args[idx], scratch);
        lo = limv[0];
        hi = limv[1];
        ++idx;
    }
    // Optional 'animate' flag on ezplot3
    bool animate = false;
    if (isEz && idx < args.size() && args[idx].isText()
        && asciiEqualNoCase(args[idx].toString(), "animate")) {
        animate = true;
        ++idx;
    }

    const keel::usize kN = isEz ? 300 : 200;
    Value xv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    Value yv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    Value zv = Value::matrix(1, kN, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < kN; ++i) {
        const keel::f64 t = lo + (hi - lo) * keel::as<keel::f64>(i) / keel::as<keel::f64>(kN - 1);
        const Value tArr[1] = {Value::scalar(t, mr)};
        const Value rx = ctx.engine->callFunctionHandle(fx, keel::ArrayRef<Value>(tArr, 1));
        const Value ry = ctx.engine->callFunctionHandle(fy, keel::ArrayRef<Value>(tArr, 1));
        const Value rz = ctx.engine->callFunctionHandle(fz, keel::ArrayRef<Value>(tArr, 1));
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        xv.dataMut<keel::f64>()[i] = rx.isNumeric() && !rx.isEmpty() ? numkit::coerce::viewDouble(rx, scratch)[0] : keel::kNaN;
        yv.dataMut<keel::f64>()[i] = ry.isNumeric() && !ry.isEmpty() ? numkit::coerce::viewDouble(ry, scratch)[0] : keel::kNaN;
        zv.dataMut<keel::f64>()[i] = rz.isNumeric() && !rz.isEmpty() ? numkit::coerce::viewDouble(rz, scratch)[0] : keel::kNaN;
    }

    const keel::f64 xLast = xv.data<keel::f64>()[kN - 1];
    const keel::f64 yLast = yv.data<keel::f64>()[kN - 1];
    const keel::f64 zLast = zv.data<keel::f64>()[kN - 1];

    const ClassId lineCid = isEz ? ClassId::Line : ClassId::ParameterizedFunctionLine;
    const NodeId lid = scene.createChartNode(lineCid, axId, true);
    if (scene.hasNode(lid)) {
        scene.seedProperty(lid, "XData", keel::move(xv), mr);
        scene.seedProperty(lid, "YData", keel::move(yv), mr);
        scene.seedProperty(lid, "ZData", keel::move(zv), mr);
    }
    if (animate) {
        // ezplot3(..., 'animate') appends a 1-point marker head line at the final point.
        const NodeId headId = scene.createChartNode(ClassId::Line, axId, false);
        if (scene.hasNode(headId)) {
            scene.seedProperty(headId, "XData", Value::scalar(xLast, mr), mr);
            scene.seedProperty(headId, "YData", Value::scalar(yLast, mr), mr);
            scene.seedProperty(headId, "ZData", Value::scalar(zLast, mr), mr);
            scene.seedProperty(headId, "Marker", Value::fromString("o", mr), mr);
            scene.seedProperty(headId, "LineStyle", Value::fromString("none", mr), mr);
        }
    }
    if (idx < args.size()) {
        const ClassSchema &lSchema = schemaFor(ClassId::Line);
        if (args[idx].isText()
            && !(((args.size() - idx) % 2 == 0) && lSchema.findExactNoCase(args[idx].toString()) != nullptr)) {
            const ParsedLineSpec ls = parseLineSpec(args[idx].toString(), mr);
            if (ls.valid) { applyLineSpecToNode(scene, lid, ls, mr); ++idx; }
        }
        if (idx < args.size())
            applyNameValuePairs(scene, lid, args, idx, mr);
    }
    Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
    scene.setProperty(axId, "View", vw, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(lid, mr) : Value();
}

void scene_fplot3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fplot3Core(a, no, o, c, false); }
void scene_ezplot3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ fplot3Core(a, no, o, c, true); }

void scene_gscatter(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (args.size() < 2) {
        outs[0] = Value();
        return;
    }
    const NodeId axId = scene.prepareAxesForPlot(kInvalidNodeId, true);
    const Value &X = args[0];
    const Value &Y = args[1];
    const keel::usize N = keel::min(X.numel(), Y.numel());
    if (N == 0) {
        outs[0] = Value();
        return;
    }

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> xvData = numkit::coerce::viewDouble(X, scratch);
    const keel::ArrayRef<keel::f64> yvData = numkit::coerce::viewDouble(Y, scratch);

    struct GroupKey {
        keel::String label;
        keel::f64 numVal = 0.0;
        bool isNumeric = false;
    };
    keel::Array<GroupKey> groupKeys(mr);
    keel::Array<keel::usize> groupIdx(N, 0, mr);
    if (args.size() >= 3 && !args[2].isEmpty()) {
        const Value &G = args[2];
        const bool gNum = G.isNumeric() || G.isLogical();
        const keel::ArrayRef<keel::f64> gvData = gNum ? numkit::coerce::viewDouble(G, scratch) : keel::ArrayRef<keel::f64>{};
        for (keel::usize i = 0; i < N; ++i) {
            const keel::usize giPos = (i < G.numel()) ? i : (G.numel() - 1);
            keel::String key(mr);
            keel::f64 nv = 0.0;
            if (G.isCell()) key = numkit::cells::at(G, giPos).toString();
            else if (G.isString()) key = numkit::strings::elem(G, giPos, mr);
            else { nv = gvData[giPos]; key = keel::format("{:.6g}", nv); }
            keel::usize found = groupKeys.size();
            for (keel::usize j = 0; j < groupKeys.size(); ++j) {
                if (gNum ? (groupKeys[j].numVal == nv) : (groupKeys[j].label == key)) {
                    found = j;
                    break;
                }
            }
            if (found == groupKeys.size())
                groupKeys.push_back(GroupKey{keel::move(key), nv, gNum});
            groupIdx[i] = found;
        }
    } else {
        groupKeys.push_back(GroupKey{keel::String::from("1", mr), 1.0, true});
    }

    // Reference gscatter orders unique groups ascending (numeric or lexicographic).
    keel::Array<keel::usize> order(groupKeys.size(), mr);
    for (keel::usize i = 0; i < groupKeys.size(); ++i) order[i] = i;
    keel::sort(order.begin(), order.end(), [&](keel::usize a, keel::usize b) {
        if (groupKeys[a].isNumeric && groupKeys[b].isNumeric)
            return groupKeys[a].numVal < groupKeys[b].numVal;
        return groupKeys[a].label < groupKeys[b].label;
    });

    keel::Array<keel::String> groupNames(mr);
    keel::Array<NodeId> created(mr);
    for (keel::usize oi = 0; oi < order.size(); ++oi) {
        const keel::usize gi = order[oi];
        keel::Array<keel::f64> gx(mr), gy(mr);
        for (keel::usize i = 0; i < N; ++i) {
            if (groupIdx[i] == gi) {
                gx.push_back(xvData[i]);
                gy.push_back(yvData[i]);
            }
        }
        const NodeId lid = scene.createChartNode(ClassId::Line, axId, true);
        Value xv = Value::matrix(1, gx.size(), ValueType::DOUBLE, mr);
        Value yv = Value::matrix(1, gy.size(), ValueType::DOUBLE, mr);
        for (keel::usize k = 0; k < gx.size(); ++k) {
            xv.dataMut<keel::f64>()[k] = gx[k];
            yv.dataMut<keel::f64>()[k] = gy[k];
        }
        if (scene.hasNode(lid)) {
            scene.seedProperty(lid, "XData", keel::move(xv), mr);
            scene.seedProperty(lid, "YData", keel::move(yv), mr);
            scene.seedProperty(lid, "LineStyle", Value::fromString("none", mr), mr);
            scene.seedProperty(lid, "Marker", Value::fromString(".", mr), mr);
            scene.seedProperty(lid, "DisplayName", Value::fromString(groupKeys[gi].label, mr), mr);
        }
        groupNames.push_back(groupKeys[gi].label.clone(mr));
        created.push_back(lid);
    }
    scene.createOrUpdateLegend(axId, groupNames.as_ref());
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void scene_boxplot(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true);
    if (idx >= args.size()) {
        outs[0] = Value();
        return;
    }
    const Value &X = args[idx++];
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> xvData = numkit::coerce::viewDouble(X, scratch);
    keel::Array<keel::String> labels(mr);
    keel::Array<keel::Array<keel::f64>> groups(mr);

    if (idx < args.size() && (args[idx].isCell() || args[idx].isString() || args[idx].isNumeric())
        && args[idx].numel() == X.numel() && X.numel() > 1) {
        const Value &G = args[idx++];
        const keel::ArrayRef<keel::f64> gvData = (!G.isCell() && !G.isString())
            ? numkit::coerce::viewDouble(G, scratch) : keel::ArrayRef<keel::f64>{};
        for (keel::usize i = 0; i < X.numel(); ++i) {
            keel::String key(mr);
            if (G.isCell()) key = numkit::cells::at(G, i).toString();
            else if (G.isString()) key = numkit::strings::elem(G, i, mr);
            else key = keel::format("{:.6g}", gvData[i]);
            keel::usize gi = labels.size();
            for (keel::usize j = 0; j < labels.size(); ++j) {
                if (labels[j] == key) { gi = j; break; }
            }
            if (gi == labels.size()) {
                labels.push_back(keel::move(key));
                groups.push_back(keel::Array<keel::f64>(mr));
            }
            const keel::f64 v = xvData[i];
            if (keel::is_finite(v))
                groups[gi].push_back(v);
        }
    } else if (X.dims().rows() > 1 && X.dims().cols() > 1) {
        for (keel::usize c = 0; c < X.dims().cols(); ++c) {
            labels.push_back(keel::format("{}", c + 1));
            keel::Array<keel::f64> col(mr);
            for (keel::usize r = 0; r < X.dims().rows(); ++r) {
                const keel::f64 v = xvData[r + c * X.dims().rows()];
                if (keel::is_finite(v)) col.push_back(v);
            }
            groups.push_back(keel::move(col));
        }
    } else {
        labels.push_back(keel::String::from("1", mr));
        keel::Array<keel::f64> col(mr);
        for (keel::usize i = 0; i < xvData.size(); ++i) {
            const keel::f64 v = xvData[i];
            if (keel::is_finite(v)) col.push_back(v);
        }
        groups.push_back(keel::move(col));
    }

    // Reference boxplot groups all box/whisker/median primitives under a single hggroup child of Axes.
    const NodeId grpId = scene.createChartNode(ClassId::Group, axId, false);
    if (scene.hasNode(grpId))
        scene.seedProperty(grpId, "Tag", Value::fromString("boxplot", mr), mr);
    keel::Array<NodeId> created(mr);
    for (keel::usize g = 0; g < groups.size(); ++g) {
        keel::Array<keel::f64> &vals = groups[g];
        if (vals.empty()) continue;
        keel::sort(vals);
        auto pct = [&](keel::f64 p) -> keel::f64 {
            const keel::f64 pos = p * keel::as<keel::f64>(vals.size() - 1);
            const keel::usize lo = keel::as<keel::usize>(keel::floor(pos));
            const keel::usize hi = keel::min(lo + 1, vals.size() - 1);
            return vals[lo] + (pos - keel::as<keel::f64>(lo)) * (vals[hi] - vals[lo]);
        };
        const keel::f64 q1 = pct(0.25), med = pct(0.5), q3 = pct(0.75);
        const keel::f64 cx = keel::as<keel::f64>(g + 1);
        const keel::f64 hw = 0.25;
        const NodeId boxId = scene.createChartNode(ClassId::Line, grpId, false);
        Value bx = Value::matrix(1, 5, ValueType::DOUBLE, mr);
        Value by = Value::matrix(1, 5, ValueType::DOUBLE, mr);
        bx.dataMut<keel::f64>()[0] = cx - hw; by.dataMut<keel::f64>()[0] = q1;
        bx.dataMut<keel::f64>()[1] = cx + hw; by.dataMut<keel::f64>()[1] = q1;
        bx.dataMut<keel::f64>()[2] = cx + hw; by.dataMut<keel::f64>()[2] = q3;
        bx.dataMut<keel::f64>()[3] = cx - hw; by.dataMut<keel::f64>()[3] = q3;
        bx.dataMut<keel::f64>()[4] = cx - hw; by.dataMut<keel::f64>()[4] = q1;
        if (scene.hasNode(boxId)) {
            scene.seedProperty(boxId, "XData", keel::move(bx), mr);
            scene.seedProperty(boxId, "YData", keel::move(by), mr);
            scene.seedProperty(boxId, "Tag", Value::fromString("Box", mr), mr);
        }
        const NodeId medId = scene.createChartNode(ClassId::Line, grpId, false);
        Value mx = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        Value my = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        mx.dataMut<keel::f64>()[0] = cx - hw; my.dataMut<keel::f64>()[0] = med;
        mx.dataMut<keel::f64>()[1] = cx + hw; my.dataMut<keel::f64>()[1] = med;
        if (scene.hasNode(medId)) {
            scene.seedProperty(medId, "XData", keel::move(mx), mr);
            scene.seedProperty(medId, "YData", keel::move(my), mr);
            scene.seedProperty(medId, "Tag", Value::fromString("Median", mr), mr);
        }
        created.push_back(boxId);
        created.push_back(medId);
    }
    if (!labels.empty()) {
        Value xtk = Value::matrix(1, labels.size(), ValueType::DOUBLE, mr);
        Value xtl = numkit::cells::create(1, labels.size(), mr);
        for (keel::usize i = 0; i < labels.size(); ++i) {
            xtk.dataMut<keel::f64>()[i] = keel::as<keel::f64>(i + 1);
            numkit::cells::atMut(xtl, i) = Value::fromString(labels[i], mr);
        }
        scene.setProperty(axId, "XTick", keel::move(xtk), mr);
        scene.setProperty(axId, "XTickLabel", keel::move(xtl), mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void scene_probplot(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    if (idx < args.size() && args[idx].isText())
        ++idx; // distribution name (default 'normal')
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true);
    keel::Array<keel::f64> ys(mr);
    if (idx < args.size() && args[idx].isNumeric()) {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(args[idx], scratch);
        for (keel::usize i = 0; i < dv.size(); ++i) {
            const keel::f64 v = dv[i];
            if (keel::is_finite(v)) ys.push_back(v);
        }
    }
    keel::sort(ys);
    const keel::usize n = ys.size();
    // Acklam rational approximation of standard normal inverse CDF (relative error < 1.15e-9).
    auto normInv = [](keel::f64 p) -> keel::f64 {
        p = keel::clamp(p, 1e-15, 1.0 - 1e-15);
        constexpr keel::f64 a1 = -3.969683028665376e+01, a2 =  2.209460984245205e+02,
                            a3 = -2.759285104469687e+02, a4 =  1.383577518672690e+02,
                            a5 = -3.066479806614716e+01, a6 =  2.506628277459239e+00;
        constexpr keel::f64 b1 = -5.447609879822406e+01, b2 =  1.615858368580409e+02,
                            b3 = -1.556989798598866e+02, b4 =  6.680131188771972e+01,
                            b5 = -1.328068155288572e+01;
        constexpr keel::f64 c1 = -7.784894002430293e-03, c2 = -3.223964580411365e-01,
                            c3 = -2.400758277161838e+00, c4 = -2.549732539343734e+00,
                            c5 =  4.374664141464968e+00, c6 =  2.938163982698783e+00;
        constexpr keel::f64 d1 =  7.784695709041462e-03, d2 =  3.224671290700398e-01,
                            d3 =  2.445134137142996e+00, d4 =  3.754408661907416e+00;
        constexpr keel::f64 pLow = 0.02425, pHigh = 1.0 - pLow;
        if (p < pLow) {
            const keel::f64 q = keel::sqrt(-2.0 * keel::log(p));
            return (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6)
                 / ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
        }
        if (p <= pHigh) {
            const keel::f64 q = p - 0.5;
            const keel::f64 r = q * q;
            return (((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q
                 / (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
        }
        const keel::f64 q = keel::sqrt(-2.0 * keel::log(1.0 - p));
        return -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6)
              / ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
    };

    // Reference probplot emits FunctionLine (reference fit) first, then data Line (N points) second.
    const NodeId refLine = scene.createChartNode(ClassId::FunctionLine, axId, false);
    const NodeId dataLine = scene.createChartNode(ClassId::Line, axId, true);
    if (n > 0) {
        Value xv = Value::matrix(1, n, ValueType::DOUBLE, mr);
        Value yv = Value::matrix(1, n, ValueType::DOUBLE, mr);
        for (keel::usize i = 0; i < n; ++i) {
            const keel::f64 p = (keel::as<keel::f64>(i) + 0.5) / keel::as<keel::f64>(n);
            xv.dataMut<keel::f64>()[i] = ys[i];
            yv.dataMut<keel::f64>()[i] = normInv(p);
        }
        if (scene.hasNode(dataLine)) {
            scene.seedProperty(dataLine, "XData", keel::move(xv), mr);
            scene.seedProperty(dataLine, "YData", keel::move(yv), mr);
            scene.seedProperty(dataLine, "LineStyle", Value::fromString("none", mr), mr);
            scene.seedProperty(dataLine, "Marker", Value::fromString("+", mr), mr);
        }
        auto qAt = [&](keel::f64 p) -> keel::f64 {
            const keel::f64 pos = p * keel::as<keel::f64>(n) - 0.5;
            if (pos <= 0.0) return ys[0];
            if (pos >= keel::as<keel::f64>(n - 1)) return ys[n - 1];
            const keel::usize lo = keel::as<keel::usize>(keel::floor(pos));
            const keel::usize hi = keel::min(lo + 1, n - 1);
            return ys[lo] + (pos - keel::as<keel::f64>(lo)) * (ys[hi] - ys[lo]);
        };
        const keel::f64 q25 = qAt(0.25), q75 = qAt(0.75);
        const keel::f64 z25 = normInv(0.25), z75 = normInv(0.75);
        const keel::f64 slope = (keel::abs(q75 - q25) > 1e-15) ? (z75 - z25) / (q75 - q25) : 0.0;
        const keel::f64 intercept = z25 - slope * q25;
        constexpr keel::usize kRefN = 45;
        Value rx = Value::matrix(1, kRefN, ValueType::DOUBLE, mr);
        Value ry = Value::matrix(1, kRefN, ValueType::DOUBLE, mr);
        for (keel::usize k = 0; k < kRefN; ++k) {
            const keel::f64 xk = ys[0] + (ys[n - 1] - ys[0]) * keel::as<keel::f64>(k) / keel::as<keel::f64>(kRefN - 1);
            rx.dataMut<keel::f64>()[k] = xk;
            ry.dataMut<keel::f64>()[k] = intercept + slope * xk;
        }
        if (scene.hasNode(refLine)) {
            scene.seedProperty(refLine, "XData", keel::move(rx), mr);
            scene.seedProperty(refLine, "YData", keel::move(ry), mr);
            scene.seedProperty(refLine, "LineStyle", Value::fromString("--", mr), mr);
        }
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    if (nargout >= 1) {
        const NodeId pair[2] = {dataLine, refLine};
        outs[0] = scene.makeHandleColumn(keel::ArrayRef<NodeId>(pair, 2), mr);
    } else {
        outs[0] = Value();
    }
}

void scene_rectangle(keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, false);
    const NodeId rid = scene.createChartNode(ClassId::Rectangle, axId, false);
    if (idx < args.size())
        applyNameValuePairs(scene, rid, args, idx, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(rid, mr) : Value();
}

constexpr SceneBuiltinEntry kEntries[] = {
    {"line",    "fplot3",       &scene_fplot3},
    {"line",    "ezplot3",      &scene_ezplot3},
    {"line",    "comet",        &scene_comet},
    {"line",    "comet3",       &scene_comet3},
    {"line",    "ribbon",       &scene_ribbon},
    {"bar",     "gscatter",     &scene_gscatter},
    {"bar",     "boxplot",      &scene_boxplot},
    {"bar",     "probplot",     &scene_probplot},
    {"bar",     "rectangle",    &scene_rectangle},
};

} // anonymous namespace

void registerCharts3dStatsGeom(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
