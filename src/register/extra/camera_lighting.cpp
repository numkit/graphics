// src/register/extra_camera_lighting.cpp
#include "register/extra/extra_common.hpp"

#include <keel/array.h>
#include <numkit/sys/host_hooks.hpp>

namespace numkit::gfx::detail {

bool forwardExternal(CallContext &ctx, keel::StringRef name, keel::ArrayRef<Value> args,
                     keel::usize nargout, keel::MutArrayRef<Value> outs)
{
    const ExternalFunc *fn = ctx.engine->findExternal(name, ctx.env);
    if (!fn) return false;
    (*fn)(args, nargout, outs, ctx);
    return true;
}

Value toCallableHandle(const Value &v, CallContext &ctx, keel::StringRef varList, keel::Allocator *mr)
{
    if (v.isFuncHandle()) return v;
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
                body.append("@(");
                body.append(varList);
                body.append(") ");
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

void setView3D(GraphicsScene &scene, NodeId axId, keel::Allocator *mr)
{
    Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
    vw.dataMut<keel::f64>()[0] = -37.5;
    vw.dataMut<keel::f64>()[1] = 30.0;
    scene.setProperty(axId, "View", vw, mr);
}

namespace {

void scene_waitbar(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    NodeId fid = kInvalidNodeId;
    if (args.size() >= 2 && extractSceneHandle(args[1], fid) && scene.hasNode(fid)) {
        if (args.size() >= 3 && args[2].isText())
            scene.setProperty(fid, "Name", args[2], mr);
    } else {
        fid = scene.createFigure();
        if (args.size() >= 2 && args[1].isText())
            scene.setProperty(fid, "Name", args[1], mr);
    }
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(fid, mr) : Value();
}

void scene_whitebg(keel::ArrayRef<Value>, keel::usize,
                   keel::MutArrayRef<Value> outs, CallContext &)
{
    outs[0] = Value();
}

void scene_colordef(keel::ArrayRef<Value>, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    if (nargout >= 1) {
        const NodeId fid = scene.ensureCurrentFigure();
        outs[0] = scene.makeHandleValue(fid, mr);
    } else {
        outs[0] = Value();
    }
}

void dirCore(keel::StringRef prop, keel::ArrayRef<Value> args, keel::usize nargout,
             keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    const NodeId axId = (leadingAx != kInvalidNodeId) ? leadingAx : scene.ensureCurrentAxes();
    if (idx >= args.size()) {
        outs[0] = scene.getProperty(axId, prop, mr);
        return;
    }
    if (args[idx].isText())
        scene.setProperty(axId, prop, args[idx], mr);
    outs[0] = (nargout >= 1) ? scene.getProperty(axId, prop, mr) : Value();
}

void scene_xdir(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ dirCore("XDir", a, no, o, c); }
void scene_ydir(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ dirCore("YDir", a, no, o, c); }
void scene_colorscale(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ dirCore("ColorScale", a, no, o, c); }

void aspectCore(keel::StringRef prop, keel::StringRef modeProp, keel::ArrayRef<Value> args,
                keel::usize, keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    const NodeId axId = (leadingAx != kInvalidNodeId) ? leadingAx : scene.ensureCurrentAxes();
    if (idx >= args.size()) {
        outs[0] = scene.getProperty(axId, prop, mr);
        return;
    }
    if (args[idx].isText()) {
        const keel::String s = args[idx].toString();
        if (asciiEqualNoCase(s, "mode")) {
            outs[0] = scene.getProperty(axId, modeProp, mr);
            return;
        }
        if (asciiEqualNoCase(s, "auto") || asciiEqualNoCase(s, "manual"))
            scene.setProperty(axId, modeProp, args[idx], mr);
    } else if (args[idx].isNumeric() && args[idx].numel() >= 3) {
        scene.setProperty(axId, prop, args[idx], mr);
    }
    outs[0] = Value();
}

void scene_daspect(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ aspectCore("DataAspectRatio", "DataAspectRatioMode", a, no, o, c); }
void scene_pbaspect(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ aspectCore("PlotBoxAspectRatio", "PlotBoxAspectRatioMode", a, no, o, c); }

void tickFormatCore(char axis, keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    const NodeId axId = (leadingAx != kInvalidNodeId) ? leadingAx : scene.ensureCurrentAxes();
    const NodeId rulerId = scene.rulerId(axId, axis);
    if (idx >= args.size()) {
        outs[0] = (rulerId != kInvalidNodeId) ? scene.getProperty(rulerId, "TickLabelFormat", mr)
                                              : Value::fromString("%g", mr);
        return;
    }
    if (rulerId != kInvalidNodeId && args[idx].isText()) {
        const keel::String s = args[idx].toString();
        scene.setProperty(rulerId, "TickLabelFormat",
                          asciiEqualNoCase(s, "auto") ? Value::fromString("%g", mr) : args[idx], mr);
    }
    outs[0] = (nargout >= 1 && rulerId != kInvalidNodeId)
                  ? scene.getProperty(rulerId, "TickLabelFormat", mr) : Value();
}

void scene_xtickformat(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickFormatCore('x', a, no, o, c); }
void scene_ytickformat(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickFormatCore('y', a, no, o, c); }
void scene_ztickformat(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickFormatCore('z', a, no, o, c); }

void tickAngleCore(keel::StringRef prop, keel::ArrayRef<Value> args, keel::usize,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    const NodeId axId = (leadingAx != kInvalidNodeId) ? leadingAx : scene.ensureCurrentAxes();
    if (idx >= args.size()) {
        outs[0] = scene.getProperty(axId, prop, mr);
        return;
    }
    if (args[idx].isNumeric())
        scene.setProperty(axId, prop, args[idx], mr);
    outs[0] = Value();
}

void scene_xtickangle(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickAngleCore("XTickLabelRotation", a, no, o, c); }
void scene_ytickangle(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ tickAngleCore("YTickLabelRotation", a, no, o, c); }

void camPropCore(keel::StringRef prop, keel::StringRef modeProp, keel::ArrayRef<Value> args,
                 keel::usize nargout, keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    const NodeId axId = (leadingAx != kInvalidNodeId) ? leadingAx : scene.ensureCurrentAxes();
    if (idx >= args.size()) {
        outs[0] = scene.getProperty(axId, prop, mr);
        return;
    }
    if (args[idx].isText()) {
        const keel::String s = args[idx].toString();
        if (!modeProp.empty() && asciiEqualNoCase(s, "mode")) {
            outs[0] = scene.getProperty(axId, modeProp, mr);
            return;
        }
        if (!modeProp.empty() && (asciiEqualNoCase(s, "auto") || asciiEqualNoCase(s, "manual")))
            scene.setProperty(axId, modeProp, args[idx], mr);
        else
            scene.setProperty(axId, prop, args[idx], mr);
    } else {
        scene.setProperty(axId, prop, args[idx], mr);
    }
    outs[0] = (nargout >= 1) ? scene.getProperty(axId, prop, mr) : Value();
}

void scene_campos(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ camPropCore("CameraPosition", "CameraPositionMode", a, no, o, c); }
void scene_camtarget(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ camPropCore("CameraTarget", "CameraTargetMode", a, no, o, c); }
void scene_camup(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ camPropCore("CameraUpVector", "CameraUpVectorMode", a, no, o, c); }
void scene_camva(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ camPropCore("CameraViewAngle", "CameraViewAngleMode", a, no, o, c); }
void scene_camproj(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ camPropCore("Projection", keel::StringRef{}, a, no, o, c); }

void scene_lighting(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    const NodeId axId = (leadingAx != kInvalidNodeId) ? leadingAx : scene.currentAxesId();
    if (axId != kInvalidNodeId && idx < args.size() && args[idx].isText()) {
        for (NodeId cid : scene.childIds(axId)) {
            const ClassId chCls = scene.classOf(cid);
            if (chCls == ClassId::Surface || chCls == ClassId::Patch) {
                scene.setProperty(cid, "FaceLighting", args[idx], mr);
            }
        }
    }
    outs[0] = Value();
}

void scene_material(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx, true);
    const NodeId axId = (leadingAx != kInvalidNodeId) ? leadingAx : scene.currentAxesId();
    if (axId != kInvalidNodeId && idx < args.size() && args[idx].isText()) {
        const keel::String m = args[idx].toString();
        keel::f64 ka = 0.3, kd = 0.6, ks = 0.9;
        if (asciiEqualNoCase(m, "dull"))       { ka = 0.3; kd = 0.8; ks = 0.0; }
        else if (asciiEqualNoCase(m, "metal")) { ka = 0.3; kd = 0.3; ks = 1.0; }
        for (NodeId cid : scene.childIds(axId)) {
            const ClassId chCls = scene.classOf(cid);
            if (chCls == ClassId::Surface || chCls == ClassId::Patch) {
                scene.setProperty(cid, "AmbientStrength", Value::scalar(ka, mr), mr);
                scene.setProperty(cid, "DiffuseStrength", Value::scalar(kd, mr), mr);
                scene.setProperty(cid, "SpecularStrength", Value::scalar(ks, mr), mr);
            }
        }
    }
    outs[0] = Value();
}

void scene_surfl(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    keel::Array<Value> surfArgs(mr);
    surfArgs.reserve(args.size());

    keel::usize idx = 0;
    if (!args.empty() && isSceneGraphicsHandle(args[0])) {
        surfArgs.push_back(args[0]);
        idx = 1;
    }

    // Collect leading positional numeric arguments before any char/string options.
    keel::usize numStart = idx;
    while (idx < args.size() && args[idx].isNumeric())
        ++idx;
    const keel::usize numCount = idx - numStart;

    auto isSmallVec = [](const Value &v, keel::usize lo, keel::usize hi) -> bool {
        const keel::usize n = v.numel();
        return n >= lo && n <= hi && (v.dims().rows() == 1 || v.dims().cols() == 1);
    };

    // Keep only the surface coordinate/data arguments (Z, or X,Y,Z), stripping
    // optional lighting direction vector s ([az el] or [sx sy sz]) and
    // reflectance vector k ([ka kd ks spread]).
    keel::usize keepNum = numCount;
    if (numCount == 2) {
        const Value &z = args[numStart];
        const Value &a1 = args[numStart + 1];
        if (isSmallVec(a1, 2, 3) && (a1.dims().rows() != z.dims().rows() || a1.dims().cols() != z.dims().cols()))
            keepNum = 1;
    } else if (numCount == 3) {
        const Value &z = args[numStart];
        const Value &a1 = args[numStart + 1];
        const Value &a2 = args[numStart + 2];
        if (z.dims().rows() > 1 && z.dims().cols() > 1 && isSmallVec(a1, 2, 3) && isSmallVec(a2, 4, 4))
            keepNum = 1;
    } else if (numCount == 4) {
        const Value &z = args[numStart + 2];
        const Value &a3 = args[numStart + 3];
        if (isSmallVec(a3, 2, 3) && (a3.dims().rows() != z.dims().rows() || a3.dims().cols() != z.dims().cols()))
            keepNum = 3;
    } else if (numCount >= 5) {
        keepNum = 3;
    }

    for (keel::usize k = 0; k < keepNum; ++k)
        surfArgs.push_back(args[numStart + k]);

    // Consume optional lighting method token ('cdata' or 'light').
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "light") || asciiEqualNoCase(tok, "cdata"))
            ++idx;
    }
    for (; idx < args.size(); ++idx)
        surfArgs.push_back(args[idx]);

    forwardExternal(ctx, "surf", surfArgs.as_ref(), nargout, outs);
    Value lt[1] = {Value::fromString("gouraud", mr)};
    Value dummy[1];
    scene_lighting(keel::ArrayRef<Value>(lt, 1), 0, keel::MutArrayRef<Value>(dummy, 1), ctx);
}

void scene_drawnow(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 0u, 2u, "drawnow");
    argcheck::checkNargout(nargout, 0u, "drawnow");
    bool limitRate = false;
    bool allowCallbacks = true;
    for (keel::usize i = 0u; i < args.size(); ++i) {
        if (!args[i].isText()) {
            throw numkit::Error("drawnow: optional modifiers must be text strings.",
                                0, 0, "drawnow", "", "numkit:drawnow:InvalidOption");
        }
        keel::String mod = args[i].toString();
        mod.to_ascii_lower_in_place();
        if (mod == "limitrate") {
            limitRate = true;
        } else if (mod == "nocallbacks" || mod == "expose") {
            allowCallbacks = false;
        } else if (mod == "update") {
            // Accepted standard modifier; requests graphics flush without extra throttling.
        } else {
            throw numkit::Error(
                keel::format("drawnow: unrecognized option '{}'.", mod).c_str(),
                0, 0, "drawnow", "", "numkit:drawnow:InvalidOption");
        }
    }
    const sys::DrawnowMode mode = limitRate
        ? sys::DrawnowMode::LimitRate
        : (allowCallbacks ? sys::DrawnowMode::Full : sys::DrawnowMode::NoCallbacks);
    coreEngine(ctx).notifyDrawnow(mode, allowCallbacks);
    if (!outs.empty()) {
        outs[0] = Value();
    }
}

constexpr SceneBuiltinEntry kEntries[] = {
    {"layout", "waitbar",      &scene_waitbar},
    {"layout", "whitebg",      &scene_whitebg},
    {"layout", "colordef",     &scene_colordef},
    {"layout", "xdir",         &scene_xdir},
    {"layout", "ydir",         &scene_ydir},
    {"layout", "colorscale",   &scene_colorscale},
    {"layout", "pan3d",        &builtinNoop},
    {"layout", "zoom3d",       &builtinNoop},
    {"layout", "daspect",      &scene_daspect},
    {"layout", "pbaspect",     &scene_pbaspect},
    {"layout", "linkprop",     &builtinNoopRet1},
    {"layout", "linkdata",     &builtinNoopRet1},
    {"layout", "drawnow",      &scene_drawnow},
    {"layout", "camzoom",      &builtinNoop},
    {"layout", "camorbit",     &builtinNoop},
    {"layout", "campan",       &builtinNoop},
    {"layout", "camroll",      &builtinNoop},
    {"layout", "camdolly",     &builtinNoop},
    {"layout", "camva",        &scene_camva},
    {"layout", "camtarget",    &scene_camtarget},
    {"layout", "campos",       &scene_campos},
    {"layout", "camup",        &scene_camup},
    {"layout", "camproj",      &scene_camproj},
    {"layout", "xtickformat",  &scene_xtickformat},
    {"layout", "ytickformat",  &scene_ytickformat},
    {"layout", "ztickformat",  &scene_ztickformat},
    {"layout", "xtickangle",   &scene_xtickangle},
    {"layout", "ytickangle",   &scene_ytickangle},
    {"surface", "lighting",       &scene_lighting},
    {"surface", "material",       &scene_material},
    {"surface", "surfl",          &scene_surfl},
};

} // anonymous namespace

void registerExtraCameraLighting(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
    registerExtraTransformMesh(engine);
}

} // namespace numkit::gfx::detail
