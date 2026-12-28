#pragma once
// modules/graphics/tests/test_engine.hpp — Test-only Engine helper for graphics tests.

#include <keel/memory.h>
#include <keel/smart_ptr.h>
#include <numkit/dsp.hpp>
#include <numkit/engine/engine.hpp>
#include <numkit/graphics/library.hpp>
#include <numkit/io.hpp>
#include <numkit/linalg.hpp>
#include <numkit/m_lang/lang.hpp>
#include <numkit/math.hpp>
#include <numkit/str.hpp>
#include <numkit/table.hpp>
#include <numkit/time.hpp>

namespace numkit::test_support {

inline void installTestModules(Engine &engine)
{
    m_lang::installLanguageRuntime(engine);
    str::install(engine);
    time::install(engine);
    table::install(engine);
    math::install(engine);
    linalg::install(engine);
    dsp::install(engine);
    io::install(engine);
}

struct TestEngine : Engine {
    TestEngine() { installTestModules(*this); }
    explicit TestEngine(NamespaceMode mode) { setNamespaceMode(mode); installTestModules(*this); }
    explicit TestEngine(keel::Allocator *mr) : Engine(mr) { installTestModules(*this); }
};

inline keel::UniquePtr<Engine> makeTestEngine(keel::Allocator *mr = nullptr)
{
    auto engine = keel::make_unique<Engine>(mr);
    installTestModules(*engine);
    return engine;
}

} // namespace numkit::test_support
