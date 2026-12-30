// src/register/extra/transform_mesh.cpp
//
// Transform / Group hierarchy constructors (`hgtransform`, `hggroup`),
// `surf2patch` mesh converter, `getpixelposition` layout query, and
// declarative interaction constructors (`zoomInteraction`, etc.).

#include "register/extra/extra_common.hpp"

#include <keel/arena.h>
#include <keel/array.h>
#include <keel/math.h>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/graphics/ui_dom.hpp>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/struct_ops.hpp>

namespace numkit::gfx::detail {

namespace {

void groupTransformCore(ClassId cls, keel::ArrayRef<Value> args, keel::usize,
                        keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    NodeId explicitParent = kInvalidNodeId;
    const NodeId axId = resolvePlotTargetAxes(scene, args, idx, &explicitParent);
    const NodeId targetAx = (axId != kInvalidNodeId) ? axId : scene.ensureCurrentAxes();
    const NodeId parentId = (explicitParent != kInvalidNodeId) ? explicitParent : targetAx;

    const NodeId id = scene.createChartNode(cls, parentId, false);
    if (idx < args.size())
        applyNameValuePairs(scene, id, args, idx, mr, /*skipParent=*/explicitParent != kInvalidNodeId);
    scene.recomputeAxesAutoLimits(targetAx, mr);
    outs[0] = scene.makeHandleValue(id, mr);
}

void scene_hgtransform(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{
    groupTransformCore(ClassId::HgTransform, a, no, o, c);
}

void scene_hggroup(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{
    groupTransformCore(ClassId::Group, a, no, o, c);
}

void scene_surf2patch(keel::ArrayRef<Value> args, keel::usize nargout,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1u, 5u, "surf2patch");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize endIdx = args.size();
    bool asTriangles = false;
    if (endIdx > 1u && args[endIdx - 1u].isText()) {
        const keel::String opt = args[endIdx - 1u].toString();
        if (asciiStartsWithNoCase(opt, "tri")) {
            asTriangles = true;
            --endIdx;
        } else {
            throw Error("surf2patch: unrecognized option (expected 'triangles').",
                        0, 0, "surf2patch", "", "numkit:surf2patch:InvalidOption");
        }
    }

    Value xv, yv, zv, cv;
    bool hasC = false;
    NodeId surfId = kInvalidNodeId;
    if (endIdx == 1u && extractSceneHandle(args[0], surfId, true) && scene.hasNode(surfId)) {
        if (scene.hasProperty(surfId, "XData")) xv = scene.getProperty(surfId, "XData", mr);
        if (scene.hasProperty(surfId, "YData")) yv = scene.getProperty(surfId, "YData", mr);
        if (scene.hasProperty(surfId, "ZData")) zv = scene.getProperty(surfId, "ZData", mr);
        if (scene.hasProperty(surfId, "CData")) {
            cv = scene.getProperty(surfId, "CData", mr);
            hasC = !cv.isEmpty();
        }
    } else if (endIdx == 1u) {
        zv = args[0];
    } else if (endIdx == 2u) {
        zv = args[0];
        cv = args[1];
        hasC = true;
    } else if (endIdx == 3u) {
        xv = args[0];
        yv = args[1];
        zv = args[2];
    } else if (endIdx >= 4u) {
        xv = args[0];
        yv = args[1];
        zv = args[2];
        cv = args[3];
        hasC = true;
    }

    if (!zv.isNumeric() || zv.isComplex()) {
        throw Error("surf2patch: Z must be a real numeric matrix.",
                    0, 0, "surf2patch", "", "numkit:surf2patch:InvalidZ");
    }

    const keel::usize M = zv.dims().rows();
    const keel::usize N = zv.dims().cols();
    const keel::usize nv = M * N;

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> zd = coerce::viewDouble(zv, scratch);
    const keel::ArrayRef<keel::f64> xd = (!xv.isEmpty() && xv.isNumeric())
                                             ? coerce::viewDouble(xv, scratch)
                                             : keel::ArrayRef<keel::f64>{};
    const keel::ArrayRef<keel::f64> yd = (!yv.isEmpty() && yv.isNumeric())
                                             ? coerce::viewDouble(yv, scratch)
                                             : keel::ArrayRef<keel::f64>{};

    const bool xIsMat = (!xd.empty() && xv.dims().rows() == M && xv.dims().cols() == N);
    const bool yIsMat = (!yd.empty() && yv.dims().rows() == M && yv.dims().cols() == N);

    Value V = Value::matrix(nv, 3u, ValueType::DOUBLE, mr);
    keel::f64 *vp = V.dataMut<keel::f64>();
    for (keel::usize c = 0u; c < N; ++c) {
        for (keel::usize r = 0u; r < M; ++r) {
            const keel::usize vi = r + c * M;
            const keel::f64 xVal = xd.empty()
                                       ? keel::as<keel::f64>(c + 1u)
                                       : (xIsMat ? xd[vi] : xd[keel::min(c, xd.size() - 1u)]);
            const keel::f64 yVal = yd.empty()
                                       ? keel::as<keel::f64>(r + 1u)
                                       : (yIsMat ? yd[vi] : yd[keel::min(r, yd.size() - 1u)]);
            vp[vi + 0u * nv] = xVal;
            vp[vi + 1u * nv] = yVal;
            vp[vi + 2u * nv] = zd[vi];
        }
    }

    const keel::usize nQuads = (M >= 2u && N >= 2u) ? ((M - 1u) * (N - 1u)) : 0u;
    Value F;
    if (asTriangles) {
        const keel::usize nf = nQuads * 2u;
        F = Value::matrix(nf, 3u, ValueType::DOUBLE, mr);
        keel::f64 *fp = F.dataMut<keel::f64>();
        keel::usize qIdx = 0u;
        for (keel::usize c = 0u; c + 1u < N; ++c) {
            for (keel::usize r = 0u; r + 1u < M; ++r) {
                const keel::f64 v00 = keel::as<keel::f64>(r + c * M + 1u);
                const keel::f64 v10 = keel::as<keel::f64>((r + 1u) + c * M + 1u);
                const keel::f64 v11 = keel::as<keel::f64>((r + 1u) + (c + 1u) * M + 1u);
                const keel::f64 v01 = keel::as<keel::f64>(r + (c + 1u) * M + 1u);
                fp[qIdx + 0u * nf] = v00;
                fp[qIdx + 1u * nf] = v10;
                fp[qIdx + 2u * nf] = v11;
                fp[(qIdx + nQuads) + 0u * nf] = v00;
                fp[(qIdx + nQuads) + 1u * nf] = v11;
                fp[(qIdx + nQuads) + 2u * nf] = v01;
                ++qIdx;
            }
        }
    } else {
        F = Value::matrix(nQuads, 4u, ValueType::DOUBLE, mr);
        keel::f64 *fp = F.dataMut<keel::f64>();
        keel::usize qIdx = 0u;
        for (keel::usize c = 0u; c + 1u < N; ++c) {
            for (keel::usize r = 0u; r + 1u < M; ++r) {
                const keel::f64 v00 = keel::as<keel::f64>(r + c * M + 1u);
                const keel::f64 v10 = keel::as<keel::f64>((r + 1u) + c * M + 1u);
                const keel::f64 v11 = keel::as<keel::f64>((r + 1u) + (c + 1u) * M + 1u);
                const keel::f64 v01 = keel::as<keel::f64>(r + (c + 1u) * M + 1u);
                fp[qIdx + 0u * nQuads] = v00;
                fp[qIdx + 1u * nQuads] = v10;
                fp[qIdx + 2u * nQuads] = v11;
                fp[qIdx + 3u * nQuads] = v01;
                ++qIdx;
            }
        }
    }

    Value fvc;
    const Value &cSrc = (hasC && cv.isNumeric() && !cv.isEmpty()) ? cv : zv;
    if (cSrc.dims().ndim() >= 3u && cSrc.dims().rows() == M && cSrc.dims().cols() == N && cSrc.dims().dim(2) == 3u) {
        fvc = Value::matrix(nv, 3u, ValueType::DOUBLE, mr);
        keel::f64 *cp = fvc.dataMut<keel::f64>();
        const keel::ArrayRef<keel::f64> cd = coerce::viewDouble(cSrc, scratch);
        const bool isU8 = (cSrc.type() == ValueType::UINT8);
        for (keel::usize ch = 0u; ch < 3u; ++ch) {
            for (keel::usize k = 0u; k < nv; ++k) {
                const keel::f64 val = cd[k + ch * nv];
                cp[k + ch * nv] = isU8 ? (val / 255.0) : val;
            }
        }
    } else {
        const keel::ArrayRef<keel::f64> cd = coerce::viewDouble(cSrc, scratch);
        const keel::usize cn = cd.size();
        fvc = Value::matrix(cn, 1u, ValueType::DOUBLE, mr);
        keel::f64 *cp = fvc.dataMut<keel::f64>();
        for (keel::usize k = 0u; k < cn; ++k)
            cp[k] = cd[k];
    }

    if (nargout <= 1u) {
        Value st = structs::create(mr);
        structs::fieldMut(st, "faces") = keel::move(F);
        structs::fieldMut(st, "vertices") = keel::move(V);
        structs::fieldMut(st, "facevertexcdata") = keel::move(fvc);
        outs[0] = keel::move(st);
    } else {
        outs[0] = keel::move(F);
        if (outs.size() >= 2u)
            outs[1] = keel::move(V);
        if (nargout >= 3u && outs.size() >= 3u)
            outs[2] = keel::move(fvc);
    }
}

void readNodeLocalPixelRect(const GraphicsScene &scene, NodeId id, keel::f64 rectOut[4], keel::Allocator *mr)
{
    rectOut[0] = 1.0; rectOut[1] = 1.0; rectOut[2] = 100.0; rectOut[3] = 100.0;
    if (!scene.hasNode(id))
        return;
    const ClassId cls = scene.classOf(id);
    if (cls == ClassId::Figure) {
        const Value pos = scene.getProperty(id, "Position", mr);
        if (pos.isNumeric() && pos.numel() >= 4u) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto pv = coerce::viewDouble(pos, scratch);
            for (keel::usize k = 0u; k < 4u; ++k) rectOut[k] = pv[k];
        }
        return;
    }
    const NodeId par = scene.parentOf(id);
    const ClassId parCls = (par != kInvalidNodeId) ? scene.classOf(par) : ClassId::Placeholder;
    if (isUiContainerClass(parCls) || isUiComponentClass(cls) || isUiContainerClass(cls) || isUiAxes(scene, id)) {
        const Value p = computeUiNodePositionBottomUp(scene, id, mr);
        if (p.isNumeric() && p.numel() >= 4u) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto pv = coerce::viewDouble(p, scratch);
            for (keel::usize k = 0u; k < 4u; ++k) rectOut[k] = pv[k];
            return;
        }
    }
    if (!scene.hasProperty(id, "Position"))
        return;
    const Value pos = scene.getProperty(id, "Position", mr);
    if (!pos.isNumeric() || pos.numel() < 4u)
        return;
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const auto pv = coerce::viewDouble(pos, scratch);
    keel::String units = scene.hasProperty(id, "Units")
                             ? scene.getProperty(id, "Units", mr).toString()
                             : keel::String::from("pixels", mr);
    if (asciiEqualNoCase(units, "normalized")) {
        keel::f64 parRect[4] = {1.0, 1.0, 560.0, 420.0};
        const NodeId figId = (par != kInvalidNodeId) ? par : scene.containingFigure(id);
        if (figId != kInvalidNodeId)
            readNodeLocalPixelRect(scene, figId, parRect, mr);
        rectOut[0] = pv[0] * parRect[2] + 1.0;
        rectOut[1] = pv[1] * parRect[3] + 1.0;
        rectOut[2] = pv[2] * parRect[2];
        rectOut[3] = pv[3] * parRect[3];
    } else if (asciiEqualNoCase(units, "points")) {
        const keel::f64 s = 96.0 / 72.0;
        rectOut[0] = pv[0] * s; rectOut[1] = pv[1] * s; rectOut[2] = pv[2] * s; rectOut[3] = pv[3] * s;
    } else if (asciiEqualNoCase(units, "inches")) {
        rectOut[0] = pv[0] * 96.0; rectOut[1] = pv[1] * 96.0; rectOut[2] = pv[2] * 96.0; rectOut[3] = pv[3] * 96.0;
    } else if (asciiEqualNoCase(units, "centimeters")) {
        const keel::f64 s = 96.0 / 2.54;
        rectOut[0] = pv[0] * s; rectOut[1] = pv[1] * s; rectOut[2] = pv[2] * s; rectOut[3] = pv[3] * s;
    } else {
        for (keel::usize k = 0u; k < 4u; ++k) rectOut[k] = pv[k];
    }
}

void scene_getpixelposition(keel::ArrayRef<Value> args, keel::usize,
                            keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1u, 2u, "getpixelposition");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId id = kInvalidNodeId;
    if (!extractSceneHandle(args[0], id, true) || !scene.hasNode(id)) {
        throw Error("getpixelposition: first argument must be a valid graphics handle.",
                    0, 0, "getpixelposition", "", "numkit:graphics:InvalidHandle");
    }
    bool recursive = false;
    if (args.size() >= 2u) {
        if (args[1].isLogical() && !args[1].isEmpty())
            recursive = (args[1].logicalSpan()[0] != 0u);
        else if (args[1].isNumeric() && !args[1].isEmpty())
            recursive = (args[1].toScalar() != 0.0);
    }

    keel::f64 rect[4];
    readNodeLocalPixelRect(scene, id, rect, mr);
    if (recursive && scene.classOf(id) != ClassId::Figure) {
        NodeId par = scene.parentOf(id);
        keel::i32 guard = 0;
        while (par != kInvalidNodeId && guard++ < 64) {
            const ClassId pCls = scene.classOf(par);
            if (pCls == ClassId::Figure || pCls == ClassId::Root)
                break;
            keel::f64 parRect[4];
            readNodeLocalPixelRect(scene, par, parRect, mr);
            rect[0] += (parRect[0] - 1.0);
            rect[1] += (parRect[1] - 1.0);
            par = scene.parentOf(par);
        }
    }

    Value out = Value::matrix(1u, 4u, ValueType::DOUBLE, mr);
    for (keel::usize k = 0u; k < 4u; ++k)
        out.dataMut<keel::f64>()[k] = rect[k];
    outs[0] = keel::move(out);
}

void interactionCtorCore(keel::StringRef kind, keel::ArrayRef<Value> args,
                         keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    Value st = structs::create(mr);
    structs::fieldMut(st, "Type") = Value::fromString(kind, mr);
    structs::fieldMut(st, "Dimensions") = Value::fromString("xyz", mr);
    for (keel::usize i = 0u; i + 1u < args.size(); i += 2u) {
        if (args[i].isText())
            structs::fieldMut(st, args[i].toString()) = args[i + 1u];
    }
    outs[0] = keel::move(st);
}

void scene_zoomInteraction(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ interactionCtorCore("zoom", a, o, c); }
void scene_panInteraction(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ interactionCtorCore("pan", a, o, c); }
void scene_rotateInteraction(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ interactionCtorCore("rotate", a, o, c); }
void scene_dataTipInteraction(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ interactionCtorCore("datatip", a, o, c); }
void scene_regionZoomInteraction(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ interactionCtorCore("regionzoom", a, o, c); }
void scene_rulerPanInteraction(keel::ArrayRef<Value> a, keel::usize, keel::MutArrayRef<Value> o, CallContext &c)
{ interactionCtorCore("rulerpan", a, o, c); }

constexpr SceneBuiltinEntry kTransformMeshEntries[] = {
    {"handle",  "hgtransform",                 &scene_hgtransform},
    {"handle",  "hggroup",                     &scene_hggroup},
    {"surface", "surf2patch",                  &scene_surf2patch},
    {"layout",  "getpixelposition",            &scene_getpixelposition},
    {"layout",  "zoomInteraction",             &scene_zoomInteraction},
    {"layout",  "panInteraction",              &scene_panInteraction},
    {"layout",  "rotateInteraction",           &scene_rotateInteraction},
    {"layout",  "dataTipInteraction",          &scene_dataTipInteraction},
    {"layout",  "regionZoomInteraction",       &scene_regionZoomInteraction},
    {"layout",  "rulerPanInteraction",         &scene_rulerPanInteraction},
    {"layout",  "disableDefaultInteractivity", &builtinNoop},
    {"layout",  "enableDefaultInteractivity",  &builtinNoop},
};

} // anonymous namespace

void registerExtraTransformMesh(Engine &engine)
{
    registerSceneEntries(engine, kTransformMeshEntries);
}

} // namespace numkit::gfx::detail
