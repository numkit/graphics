// Internal helpers & sub-registrars shared by scene_axes_*_builtins.cpp.
#pragma once

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/number.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/value.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/string_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>

#include "scene_helpers.hpp"


namespace numkit::gfx::detail {

bool isLabelOwner(const GraphicsScene &scene, NodeId id) noexcept;
void applyNV(GraphicsScene &scene, NodeId id,
             keel::ArrayRef<Value> args, keel::usize startIdx,
             keel::Allocator *mr);
NodeId findParentOverride(keel::ArrayRef<Value> args, keel::usize startIdx) noexcept;
void applyNVSkippingParent(GraphicsScene &scene, NodeId id,
                           keel::ArrayRef<Value> args, keel::usize startIdx,
                           keel::Allocator *mr);
keel::String joinTextArg(const Value &v, keel::Allocator *mr);
NodeId resolveLeadingAxes(GraphicsScene &scene, keel::ArrayRef<Value> args, keel::usize &nextIdx);

void registerAxesLayoutBuiltins(Engine &engine);
void registerAxesDecorBuiltins(Engine &engine);
void registerAxesLimitsBuiltins(Engine &engine);

} // namespace numkit::gfx::detail
