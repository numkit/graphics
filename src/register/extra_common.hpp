// Shared secondary builtin helpers & sub-registrars.
#pragma once

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/static_array.h>
#include <keel/string.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/math.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/value_factory.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>

#include "scene_helpers.hpp"


namespace numkit::gfx::detail {

bool forwardExternal(CallContext &ctx, keel::StringRef name, keel::ArrayRef<Value> args,
                     keel::usize nargout, keel::MutArrayRef<Value> outs);
Value toCallableHandle(const Value &v, CallContext &ctx, const char *varList, keel::Allocator *mr);
void setView3D(GraphicsScene &scene, NodeId axId, keel::Allocator *mr);

void registerExtraCameraLighting(Engine &engine);
void registerExtraStatsGeo(Engine &engine);
void registerExtraFuncStreamTri(Engine &engine);

} // namespace numkit::gfx::detail
