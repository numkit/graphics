// Internal helpers & sub-registrars shared by axes registration units.
#pragma once

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/value/value.hpp>

#include "register/scene_helpers.hpp"

namespace numkit::gfx::detail {

bool isLabelOwner(const GraphicsScene &scene, NodeId id) noexcept;
NodeId findParentOverride(keel::ArrayRef<Value> args, keel::usize startIdx) noexcept;
keel::String joinTextArg(const Value &v, keel::Allocator *mr);
NodeId resolveLeadingAxes(GraphicsScene &scene, keel::ArrayRef<Value> args, keel::usize &nextIdx);

void registerAxesLayoutBuiltins(Engine &engine);
void registerAxesDecorBuiltins(Engine &engine);
void registerAxesLimitsBuiltins(Engine &engine);

} // namespace numkit::gfx::detail
