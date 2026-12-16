// src/register/scene_axes_limits_builtins.cpp
#include "register/axes/axes_common.hpp"

#include <keel/arena.h>
#include <keel/math.h>
#include <numkit/value/coercions.hpp>
#include <numkit/value/error.hpp>

namespace numkit::gfx::detail {

namespace {

void limHelper(keel::StringRef limProp, keel::StringRef modeProp, keel::StringRef methodProp,
               keel::ArrayRef<Value> args, keel::usize nargout,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);

    // Query form: xlim / xlim(ax)
    if (idx >= args.size()) {
        outs[0] = scene.getProperty(axId, limProp, mr);
        return;
    }

    if (args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "mode")) {
            outs[0] = scene.getProperty(axId, modeProp, mr);
            return;
        }
        if (!methodProp.empty() && asciiEqualNoCase(tok, "method")) {
            outs[0] = scene.getProperty(axId, methodProp, mr);
            return;
        }
        if (asciiEqualNoCase(tok, "auto") || asciiEqualNoCase(tok, "manual")) {
            scene.setProperty(axId, modeProp, args[idx], mr);
            outs[0] = (nargout >= 1) ? scene.getProperty(axId, limProp, mr) : Value();
            return;
        }
        if (!methodProp.empty() && (asciiEqualNoCase(tok, "tight") || asciiEqualNoCase(tok, "padded")
                                    || asciiEqualNoCase(tok, "tickaligned"))) {
            scene.setProperty(axId, methodProp, args[idx], mr);
            outs[0] = Value();
            return;
        }
    }

    scene.setProperty(axId, limProp, args[idx], mr);
    outs[0] = (nargout >= 1) ? scene.getProperty(axId, limProp, mr) : Value();
}

void scene_xlim(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ limHelper("XLim", "XLimMode", "XLimitMethod", a, no, o, c); }
void scene_ylim(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ limHelper("YLim", "YLimMode", "YLimitMethod", a, no, o, c); }
void scene_zlim(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ limHelper("ZLim", "ZLimMode", "ZLimitMethod", a, no, o, c); }
void scene_clim(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ limHelper("CLim", "CLimMode", nullptr, a, no, o, c); }
void scene_rlim(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ limHelper("RLim", "RLimMode", nullptr, a, no, o, c); }
void scene_thetalim(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ limHelper("ThetaLim", "ThetaLimMode", nullptr, a, no, o, c); }

void tickHelper(keel::StringRef valProp, keel::StringRef modeProp,
                keel::ArrayRef<Value> args, keel::usize,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    if (idx >= args.size()) {
        outs[0] = scene.getProperty(axId, valProp, mr);
        return;
    }
    if (args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "mode")) {
            outs[0] = scene.getProperty(axId, modeProp, mr);
            return;
        }
        if (asciiEqualNoCase(tok, "auto") || asciiEqualNoCase(tok, "manual")) {
            scene.setProperty(axId, modeProp, args[idx], mr);
            outs[0] = Value();
            return;
        }
    }
    scene.setProperty(axId, valProp, args[idx], mr);
    outs[0] = Value();
}

void scene_xticks(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickHelper("XTick", "XTickMode", a, no, o, c); }
void scene_yticks(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickHelper("YTick", "YTickMode", a, no, o, c); }
void scene_zticks(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickHelper("ZTick", "ZTickMode", a, no, o, c); }
void scene_rticks(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickHelper("RTick", "RTickMode", a, no, o, c); }
void scene_thetaticks(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickHelper("ThetaTick", "ThetaTickMode", a, no, o, c); }
void scene_xticklabels(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickHelper("XTickLabel", "XTickLabelMode", a, no, o, c); }
void scene_yticklabels(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickHelper("YTickLabel", "YTickLabelMode", a, no, o, c); }
void scene_zticklabels(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickHelper("ZTickLabel", "ZTickLabelMode", a, no, o, c); }

void scaleHelper(keel::StringRef prop, keel::ArrayRef<Value> args,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    if (idx >= args.size()) {
        outs[0] = scene.getProperty(axId, prop, mr);
        return;
    }
    scene.setProperty(axId, prop, args[idx], mr);
    outs[0] = Value();
}

void scene_xscale(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ scaleHelper("XScale", a, o, c); }
void scene_yscale(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ scaleHelper("YScale", a, o, c); }
void scene_zscale(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ scaleHelper("ZScale", a, o, c); }

void scene_grid(keel::ArrayRef<Value> args, keel::usize,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    const bool isPolar = (scene.classOf(axId) == ClassId::PolarAxes);

    keel::String mode = keel::String::from("toggle", mr);
    if (idx < args.size() && args[idx].isText())
        mode = args[idx].toString();

    if (asciiEqualNoCase(mode, "minor")) {
        if (isPolar) {
            const bool cur = asciiEqualNoCase(scene.getProperty(axId, "RMinorGrid", mr).toString(), "on");
            const Value nv = Value::fromString(cur ? "off" : "on", mr);
            scene.setProperty(axId, "RMinorGrid", nv, mr);
            scene.setProperty(axId, "ThetaMinorGrid", nv, mr);
        } else {
            const bool cur = asciiEqualNoCase(scene.getProperty(axId, "XMinorGrid", mr).toString(), "on");
            const Value nv = Value::fromString(cur ? "off" : "on", mr);
            scene.setProperty(axId, "XMinorGrid", nv, mr);
            scene.setProperty(axId, "YMinorGrid", nv, mr);
            scene.setProperty(axId, "ZMinorGrid", nv, mr);
        }
    } else {
        const keel::StringRef probeProp = isPolar ? "RGrid" : "XGrid";
        const bool cur = asciiEqualNoCase(scene.getProperty(axId, probeProp, mr).toString(), "on");
        const bool wantOn = asciiEqualNoCase(mode, "on") ? true
                          : (asciiEqualNoCase(mode, "off") ? false : !cur);
        const Value nv = Value::fromString(wantOn ? "on" : "off", mr);
        if (isPolar) {
            scene.setProperty(axId, "RGrid", nv, mr);
            scene.setProperty(axId, "ThetaGrid", nv, mr);
        } else {
            scene.setProperty(axId, "XGrid", nv, mr);
            scene.setProperty(axId, "YGrid", nv, mr);
            scene.setProperty(axId, "ZGrid", nv, mr);
        }
    }
    outs[0] = Value();
}

void scene_box(keel::ArrayRef<Value> args, keel::usize,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    const bool cur = asciiEqualNoCase(scene.getProperty(axId, "Box", mr).toString(), "on");
    bool wantOn = !cur;
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "on")) wantOn = true;
        else if (asciiEqualNoCase(tok, "off")) wantOn = false;
    }
    scene.setProperty(axId, "Box", Value::fromString(wantOn ? "on" : "off", mr), mr);
    outs[0] = Value();
}

void scene_view(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    if (idx >= args.size()) {
        const Value vw = scene.getProperty(axId, "View", mr);
        if (nargout >= 2) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(vw, scratch);
            outs[0] = Value::scalar(dv[0], mr);
            outs[1] = Value::scalar(dv[1], mr);
        } else {
            outs[0] = vw;
        }
        return;
    }

    keel::f64 az = 0.0, el = 90.0;
    if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
        az = args[idx].toScalar();
        el = args[idx + 1].toScalar();
    } else if (args[idx].isNumeric()) {
        if (args[idx].numel() == 1) {
            const keel::i32 dim = keel::as<keel::i32>(args[idx].toScalar());
            if (dim == 3) { az = -37.5; el = 30.0; }
            else { az = 0.0; el = 90.0; }
        } else if (args[idx].numel() == 2) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(args[idx], scratch);
            az = dv[0];
            el = dv[1];
        } else if (args[idx].numel() >= 3) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(args[idx], scratch);
            const keel::f64 x = dv[0];
            const keel::f64 y = dv[1];
            const keel::f64 z = dv[2];
            const keel::f64 rxy = keel::sqrt(x * x + y * y);
            az = keel::atan2(x, -y) * (180.0 / keel::kPi);
            el = keel::atan2(z, rxy) * (180.0 / keel::kPi);
        }
    }

    // Reference engine: 3-D views are not supported on axes with dual Y-axes (yyaxis).
    if (scene.rulerId(axId, 'Y') != kInvalidNodeId && el != 90.0) {
        outs[0] = (nargout >= 1) ? scene.getProperty(axId, "View", mr) : Value();
        return;
    }

    Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    vw.dataMut<keel::f64>()[0] = az;
    vw.dataMut<keel::f64>()[1] = el;
    scene.setProperty(axId, "View", vw, mr);
    outs[0] = (nargout >= 1) ? vw : Value();
}

void scene_colormap(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId targetId = kInvalidNodeId;
    keel::usize idx = 0;
    if (!args.empty()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h)) {
            targetId = h;
            idx = 1;
        }
    }
    if (targetId == kInvalidNodeId)
        targetId = scene.ensureCurrentFigure();

    if (idx >= args.size()) {
        outs[0] = scene.getProperty(targetId, "Colormap", mr);
        return;
    }

    Value cmap;
    if (args[idx].isNumeric()) {
        cmap = args[idx];
    } else if (args[idx].isText()) {
        const keel::String nm = args[idx].toString();
        if (asciiEqualNoCase(nm, "default") || asciiEqualNoCase(nm, "parula")) {
            cmap = makeDefaultParulaColormap(mr);
        } else if (const ExternalFunc *cf = ctx.engine->findExternal(nm, ctx.env)) {
            Value tmpOut[1];
            (*cf)({}, 1, keel::MutArrayRef<Value>(tmpOut, 1), ctx);
            if (tmpOut[0].isNumeric() && tmpOut[0].dims().cols() == 3)
                cmap = keel::move(tmpOut[0]);
            else
                cmap = makeDefaultParulaColormap(mr);
        } else {
            cmap = makeDefaultParulaColormap(mr);
        }
    } else {
        throw Error("colormap: expected a colormap name or N-by-3 RGB matrix.",
                    0, 0, "colormap", "", "numkit:graphics:InvalidColormap");
    }

    scene.setProperty(targetId, "Colormap", cmap, mr);
    if (scene.classOf(targetId) == ClassId::Figure) {
        const NodeId curAx = scene.currentAxesId(targetId);
        if (scene.hasNode(curAx))
            scene.setProperty(curAx, "Colormap", cmap, mr);
    }
    outs[0] = (nargout >= 1) ? cmap : Value();
}

void scene_axis(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);

    auto getLimVec = [&]() -> Value {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        if (!scene.hasProperty(axId, "XLim") && scene.hasProperty(axId, "RLim")) {
            const Value rl = scene.getProperty(axId, "RLim", mr);
            const keel::ArrayRef<keel::f64> rlv = numkit::coerce::viewDouble(rl, scratch);
            const keel::f64 rmax = rlv.size() >= 2 ? rlv[1] : 1.0;
            Value v = Value::matrix(1, 4, ValueType::DOUBLE, mr);
            v.dataMut<keel::f64>()[0] = -rmax;
            v.dataMut<keel::f64>()[1] =  rmax;
            v.dataMut<keel::f64>()[2] = -rmax;
            v.dataMut<keel::f64>()[3] =  rmax;
            return v;
        }
        const Value xl = scene.getProperty(axId, "XLim", mr);
        const Value yl = scene.getProperty(axId, "YLim", mr);
        const keel::ArrayRef<keel::f64> xlv = numkit::coerce::viewDouble(xl, scratch);
        const keel::ArrayRef<keel::f64> ylv = numkit::coerce::viewDouble(yl, scratch);
        Value v = Value::matrix(1, 4, ValueType::DOUBLE, mr);
        v.dataMut<keel::f64>()[0] = xlv[0];
        v.dataMut<keel::f64>()[1] = xlv[1];
        v.dataMut<keel::f64>()[2] = ylv[0];
        v.dataMut<keel::f64>()[3] = ylv[1];
        return v;
    };

    if (idx >= args.size()) {
        outs[0] = getLimVec();
        return;
    }

    bool needsRecompute = false;
    for (keel::usize i = idx; i < args.size(); ++i) {
        if (args[i].isNumeric() && args[i].numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(args[i], scratch);
            if (!scene.hasProperty(axId, "XLim") && scene.hasProperty(axId, "RLim")) {
                const keel::f64 x0 = keel::abs(dv[0]);
                const keel::f64 x1 = keel::abs(dv[1]);
                const keel::f64 y0 = keel::abs(dv[2]);
                const keel::f64 y1 = keel::abs(dv[3]);
                const keel::f64 rmax = keel::max(keel::max(x0, x1), keel::max(y0, y1));
                Value rl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
                rl.dataMut<keel::f64>()[0] = 0.0;
                rl.dataMut<keel::f64>()[1] = rmax > 0.0 ? rmax : 1.0;
                scene.setProperty(axId, "RLim", rl, mr);
                continue;
            }
            Value xl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
            xl.dataMut<keel::f64>()[0] = dv[0];
            xl.dataMut<keel::f64>()[1] = dv[1];
            Value yl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
            yl.dataMut<keel::f64>()[0] = dv[2];
            yl.dataMut<keel::f64>()[1] = dv[3];
            scene.setProperty(axId, "XLim", xl, mr);
            scene.setProperty(axId, "YLim", yl, mr);
            if (dv.size() >= 6) {
                Value zl = Value::matrix(1, 2, ValueType::DOUBLE, mr);
                zl.dataMut<keel::f64>()[0] = dv[4];
                zl.dataMut<keel::f64>()[1] = dv[5];
                scene.setProperty(axId, "ZLim", zl, mr);
            }
            continue;
        }
        if (!args[i].isText())
            continue;
        const keel::String opt = args[i].toString();
        auto setIfHas = [&](keel::StringRef pName, const Value &val) {
            if (scene.hasProperty(axId, pName))
                scene.setProperty(axId, pName, val, mr);
        };
        if (asciiEqualNoCase(opt, "equal")) {
            Value dar = Value::matrix(1, 3, ValueType::DOUBLE, mr);
            dar.dataMut<keel::f64>()[0] = 1.0; dar.dataMut<keel::f64>()[1] = 1.0; dar.dataMut<keel::f64>()[2] = 1.0;
            setIfHas("DataAspectRatio", dar);
            needsRecompute = true;
        } else if (asciiEqualNoCase(opt, "square")) {
            Value pbar = Value::matrix(1, 3, ValueType::DOUBLE, mr);
            pbar.dataMut<keel::f64>()[0] = 1.0; pbar.dataMut<keel::f64>()[1] = 1.0; pbar.dataMut<keel::f64>()[2] = 1.0;
            setIfHas("PlotBoxAspectRatio", pbar);
            needsRecompute = true;
        } else if (asciiEqualNoCase(opt, "image")) {
            Value dar = Value::matrix(1, 3, ValueType::DOUBLE, mr);
            dar.dataMut<keel::f64>()[0] = 1.0; dar.dataMut<keel::f64>()[1] = 1.0; dar.dataMut<keel::f64>()[2] = 1.0;
            setIfHas("DataAspectRatio", dar);
            setIfHas("XLimitMethod", Value::fromString("tight", mr));
            setIfHas("YLimitMethod", Value::fromString("tight", mr));
            needsRecompute = true;
        } else if (asciiEqualNoCase(opt, "normal")) {
            setIfHas("DataAspectRatioMode", Value::fromString("auto", mr));
            setIfHas("PlotBoxAspectRatioMode", Value::fromString("auto", mr));
            needsRecompute = true;
        } else if (asciiEqualNoCase(opt, "tight") || asciiEqualNoCase(opt, "padded") || asciiEqualNoCase(opt, "tickaligned")) {
            setIfHas("XLimitMethod", args[i]);
            setIfHas("YLimitMethod", args[i]);
            setIfHas("ZLimitMethod", args[i]);
            needsRecompute = true;
        } else if (asciiEqualNoCase(opt, "auto") || asciiEqualNoCase(opt, "manual")) {
            setIfHas("XLimMode", args[i]);
            setIfHas("YLimMode", args[i]);
            setIfHas("ZLimMode", args[i]);
            if (asciiEqualNoCase(opt, "auto"))
                needsRecompute = true;
        } else if (asciiEqualNoCase(opt, "ij")) {
            setIfHas("YDir", Value::fromString("reverse", mr));
        } else if (asciiEqualNoCase(opt, "xy")) {
            setIfHas("YDir", Value::fromString("normal", mr));
        } else if (asciiEqualNoCase(opt, "off") || asciiEqualNoCase(opt, "on")) {
            setIfHas("Visible", Value::fromString(asciiEqualNoCase(opt, "on") ? "on" : "off", mr));
        }
    }
    if (needsRecompute)
        scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? getLimVec() : Value();
}

constexpr SceneBuiltinEntry kAxesLimitsEntries[] = {
        {"layout", "xlim",        &scene_xlim},
        {"layout", "ylim",        &scene_ylim},
        {"layout", "zlim",        &scene_zlim},
        {"layout", "clim",        &scene_clim},
        {"layout", "caxis",       &scene_clim},
        {"polar",  "rlim",        &scene_rlim},
        {"polar",  "thetalim",    &scene_thetalim},

        {"layout", "xticks",      &scene_xticks},
        {"layout", "yticks",      &scene_yticks},
        {"layout", "zticks",      &scene_zticks},
        {"polar",  "rticks",      &scene_rticks},
        {"polar",  "thetaticks",  &scene_thetaticks},
        {"layout", "xticklabels", &scene_xticklabels},
        {"layout", "yticklabels", &scene_yticklabels},
        {"layout", "zticklabels", &scene_zticklabels},

        {"layout", "xscale",      &scene_xscale},
        {"layout", "yscale",      &scene_yscale},
        {"layout", "zscale",      &scene_zscale},
        {"layout", "grid",        &scene_grid},
        {"layout", "box",         &scene_box},
        {"layout", "view",        &scene_view},
        {"layout", "colormap",    &scene_colormap},
        {"layout", "axis",        &scene_axis},
};

} // anonymous namespace

void registerAxesLimitsBuiltins(Engine &engine)
{
    registerSceneEntries(engine, kAxesLimitsEntries);
}

} // namespace numkit::gfx::detail
