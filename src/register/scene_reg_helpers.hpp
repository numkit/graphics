// src/register/scene_reg_helpers.hpp
//
// Shared private helpers for Handle Graphics scene registrations across
// scene_builtins.cpp, scene_axes_builtins.cpp, scene_charts_builtins.cpp,
// and scene_extra_builtins.cpp.

#pragma once

#include <keel/core.h>
#include <keel/ref.h>

#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/value/value.hpp>

namespace numkit::gfx::detail {

inline bool extractSceneHandle(const Value &v, NodeId &idOut,
                               bool requireScalar = false) noexcept
{
    if (requireScalar && v.objectCount() != 1)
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
    const GraphicsNode *n = scene.findNode(id);
    return n && (n->classId == ClassId::Axes || n->classId == ClassId::PolarAxes);
}

} // namespace numkit::gfx::detail
