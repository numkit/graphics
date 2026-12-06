#include <numkit/core/engine.hpp>
#include <numkit/graphics/library.hpp>

namespace numkit::gfx::detail {
namespace {
struct GraphicsStandardHookRegistrar {
    GraphicsStandardHookRegistrar()
    {
        Engine::registerStandardLibraryHook(&GraphicsLibrary::install);
    }
};
const GraphicsStandardHookRegistrar gGraphicsStandardHookRegistrar{};
} // namespace
} // namespace numkit::gfx::detail
