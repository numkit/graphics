// Shared secondary builtin helpers & sub-registrars.
#pragma once

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/value/value.hpp>

#include "register/scene_helpers.hpp"

namespace numkit::gfx::detail {

bool forwardExternal(CallContext &ctx, keel::StringRef name, keel::ArrayRef<Value> args,
                     keel::usize nargout, keel::MutArrayRef<Value> outs);
Value toCallableHandle(const Value &v, CallContext &ctx, keel::StringRef varList, keel::Allocator *mr);
void setView3D(GraphicsScene &scene, NodeId axId, keel::Allocator *mr);

void registerExtraCameraLighting(Engine &engine);
void registerExtraTransformMesh(Engine &engine);
void registerExtraStatsGeo(Engine &engine);
void registerExtraFuncStreamTri(Engine &engine);

} // namespace numkit::gfx::detail
