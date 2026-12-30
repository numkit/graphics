// src/register/scene_helpers.hpp
//
// Shared private helpers for Handle Graphics registration translation units.

#pragma once

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/value/value.hpp>
#include <numkit/value/object.hpp>

namespace numkit::gfx::detail {

inline bool extractSceneHandle(const Value &v, NodeId &idOut,
                               bool requireScalar = false) noexcept
{
    if (requireScalar && numkit::objects::count(v) != 1)
        return false;
    keel::i32 id = -1;
    bool inScene = false;
    if (!graphicsHandleAt(v, 0, id, inScene) || !inScene)
        return false;
    idOut = id;
    return true;
}

inline bool isAxesLike(const GraphicsScene &scene, NodeId id) noexcept
{
    const ClassId cls = scene.classOf(id);
    return cls == ClassId::Axes || cls == ClassId::PolarAxes;
}

inline bool isChartParentLike(const GraphicsScene &scene, NodeId id) noexcept
{
    const ClassId cls = scene.classOf(id);
    return cls == ClassId::Axes || cls == ClassId::PolarAxes
        || cls == ClassId::Group || cls == ClassId::HgTransform;
}

inline NodeId enclosingAxesOrSelf(const GraphicsScene &scene, NodeId id) noexcept
{
    NodeId cur = id;
    keel::i32 guard = 0;
    while (cur != kInvalidNodeId && guard++ < 64) {
        if (isAxesLike(scene, cur))
            return cur;
        const ClassId cls = scene.classOf(cur);
        if (cls != ClassId::Group && cls != ClassId::HgTransform)
            break;
        cur = scene.parentOf(cur);
    }
    return kInvalidNodeId;
}

inline NodeId resolveLeadingAxesOpt(const GraphicsScene &scene,
                                    keel::ArrayRef<Value> args,
                                    keel::usize &idx,
                                    bool requireScalar = false) noexcept
{
    if (idx < args.size()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[idx], h, requireScalar) && isAxesLike(scene, h)) {
            ++idx;
            return h;
        }
    }
    return kInvalidNodeId;
}

NodeId resolvePlotTargetAxes(const GraphicsScene &scene,
                             keel::ArrayRef<Value> args,
                             keel::usize &idx,
                             NodeId *explicitParentOut = nullptr,
                             bool requireScalar = false) noexcept;

void invokeSceneCallback(Engine &engine, NodeId srcId,
                         keel::StringRef eventName, const Value &cb);

inline void builtinNoop(keel::ArrayRef<Value>, keel::usize,
                        keel::MutArrayRef<Value> outs, CallContext &)
{
    if (!outs.empty())
        outs[0] = Value();
}

inline void builtinNoopRet1(keel::ArrayRef<Value>, keel::usize nargout,
                            keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (!outs.empty())
        outs[0] = (nargout >= 1) ? Value::scalar(1.0, ctx.engine->allocator()) : Value();
}

struct SceneBuiltinEntry {
    keel::StringRef sub;
    keel::StringRef name;
    BuiltinFn fn;
};

inline void registerBareEntries(Engine &engine, keel::ArrayRef<BuiltinEntry> entries)
{
    for (const auto &e : entries)
        engine.registerFunction("", e.name, e.fn);
}

inline void registerSceneEntries(Engine &engine, keel::ArrayRef<SceneBuiltinEntry> entries)
{
    for (const auto &e : entries) {
        engine.registerFunction("", e.name, e.fn);
        engine.registerFunction("graphics", e.name, e.fn);
        engine.registerFunction("plot", e.name, e.fn);
        keel::SmallString<64> ns("graphics.");
        ns.append(e.sub);
        engine.registerFunction(ns, e.name, e.fn);
    }
}

void applyNameValuePairs(GraphicsScene &scene, NodeId id,
                         keel::ArrayRef<Value> args, keel::usize startIdx,
                         keel::Allocator *mr, bool skipParent = false);

void applyNameValuePairsToAll(GraphicsScene &scene, keel::ArrayRef<NodeId> ids,
                              keel::ArrayRef<Value> args, keel::usize startIdx,
                              keel::Allocator *mr);

} // namespace numkit::gfx::detail
