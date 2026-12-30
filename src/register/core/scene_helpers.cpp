// src/register/core/scene_helpers.cpp
//
// Canonical Name-Value argument parsing shared across all graphics registration units.

#include "register/scene_helpers.hpp"

#include <keel/array.h>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/struct_ops.hpp>

namespace numkit::gfx::detail {

NodeId resolvePlotTargetAxes(const GraphicsScene &scene,
                             keel::ArrayRef<Value> args,
                             keel::usize &idx,
                             NodeId *explicitParentOut,
                             bool requireScalar) noexcept
{
    if (explicitParentOut)
        *explicitParentOut = kInvalidNodeId;
    if (idx < args.size()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[idx], h, requireScalar) && isChartParentLike(scene, h)) {
            ++idx;
            if (explicitParentOut)
                *explicitParentOut = h;
            return enclosingAxesOrSelf(scene, h);
        }
    }
    for (keel::usize i = idx; i + 1 < args.size(); ++i) {
        if (!args[i].isText() || !asciiEqualNoCase(args[i].toString(), "Parent"))
            continue;
        NodeId p = kInvalidNodeId;
        if (extractSceneHandle(args[i + 1], p, true) && isChartParentLike(scene, p)) {
            if (explicitParentOut)
                *explicitParentOut = p;
            return enclosingAxesOrSelf(scene, p);
        }
    }
    return kInvalidNodeId;
}

void invokeSceneCallback(Engine &engine, NodeId srcId,
                         keel::StringRef eventName, const Value &cb)
{
    if (cb.isEmpty())
        return;
    auto *mr = engine.allocator();
    auto &sc = numkit::gfx::scene(engine);
    try {
        if (cb.isText()) {
            const keel::String code = cb.toString();
            if (!code.empty())
                engine.eval(code);
            return;
        }
        const Value srcVal = sc.makeHandleValue(srcId, mr);
        Value evt = structs::create(mr);
        structs::fieldMut(evt, "Source") = srcVal;
        structs::fieldMut(evt, "EventName") = Value::fromString(eventName, mr);
        if (cb.isFuncHandle()) {
            const Value callArgs[2] = {srcVal, evt};
            try {
                keel::discard(engine.callFunctionHandleMulti(cb, {callArgs, 2}, 0));
            } catch (const Error &e) {
                if (e.identifier().find("TooManyInputs") != keel::kInvalidIndex)
                    keel::discard(engine.callFunctionHandleMulti(cb, {}, 0));
            }
            return;
        }
        if (cb.isCell() && cb.numel() >= 1 && cells::at(cb, 0).isFuncHandle()) {
            keel::Array<Value> callArgs(mr);
            callArgs.reserve(cb.numel() + 1);
            callArgs.push_back(srcVal);
            callArgs.push_back(evt);
            for (keel::usize k = 1; k < cb.numel(); ++k)
                callArgs.push_back(cells::at(cb, k));
            keel::discard(engine.callFunctionHandleMulti(cells::at(cb, 0), callArgs.as_ref(), 0));
        }
    } catch (...) {
    }
}

void applyNameValuePairs(GraphicsScene &scene, NodeId id,
                         keel::ArrayRef<Value> args, keel::usize startIdx,
                         keel::Allocator *mr, bool skipParent)
{
    for (keel::usize i = startIdx; i < args.size();) {
        if (args[i].isStruct()) {
            const auto fields = numkit::structs::fieldNamesInOrder(args[i], mr);
            for (const auto &fn : fields) {
                if (skipParent && asciiEqualNoCase(fn, "Parent"))
                    continue;
                scene.setProperty(id, fn, numkit::structs::field(args[i], fn), mr);
            }
            ++i;
            continue;
        }
        if (i + 1 >= args.size()) {
            throw Error("Graphics property Name-Value arguments must appear in pairs.",
                        0, 0, "set", "", "numkit:graphics:InvalidNameValue");
        }
        if (!args[i].isText()) {
            throw Error("Property name must be a character vector or string.",
                        0, 0, "set", "", "numkit:graphics:InvalidPropName");
        }
        if (!skipParent || !asciiEqualNoCase(args[i].toString(), "Parent"))
            scene.setProperty(id, args[i].toString(), args[i + 1], mr);
        i += 2;
    }
}

void applyNameValuePairsToAll(GraphicsScene &scene, keel::ArrayRef<NodeId> ids,
                              keel::ArrayRef<Value> args, keel::usize startIdx,
                              keel::Allocator *mr)
{
    for (NodeId id : ids)
        applyNameValuePairs(scene, id, args, startIdx, mr);
}

} // namespace numkit::gfx::detail
