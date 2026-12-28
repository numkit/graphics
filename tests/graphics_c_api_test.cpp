// tests/graphics_c_api_test.cpp
//
// Standalone C-ABI tests for `numkit_graphics_c` (`numkit_gfx_*`) layered on `numkit_engine_c`.
#include <numkit/graphics/c_api.h>
#include <numkit/engine/engine.hpp>
#include <numkit/m_lang/lang.hpp>
#include <numkit/math.hpp>
#include <numkit/str.hpp>

#include <gtest/gtest.h>

namespace numkit::c_abi {
NUMKIT_ENGINE_API Engine *unwrapEngine(numkit_engine_ctx *ctx) noexcept;
} // namespace numkit::c_abi

namespace {
numkit_engine_ctx *createGfxTestEngine(numkit_error *err)
{
    numkit_engine_ctx *ctx = numkit_engine_create(err);
    if (!ctx) return nullptr;
    auto *eng = numkit::c_abi::unwrapEngine(ctx);
    numkit::m_lang::installLanguageRuntime(*eng);
    numkit::str::install(*eng);
    numkit::math::install(*eng);
    numkit_gfx_install(ctx);
    return ctx;
}
} // namespace

TEST(NumkitGraphicsCApi, GraphicsSceneModelAndEvents)
{
    const int64_t base = numkit_debug_live_values();
    numkit_error err{};
    numkit_engine_ctx *ctx = createGfxTestEngine(&err);
    ASSERT_NE(ctx, nullptr) << err.message;

    const int32_t rootId = numkit_gfx_root(ctx);
    EXPECT_EQ(rootId, 1);
    EXPECT_EQ(numkit_gfx_node_valid(ctx, rootId), 1);

    char clsBuf[64]{};
    EXPECT_GT(numkit_gfx_node_class(ctx, rootId, clsBuf, sizeof(clsBuf)), 0u);
    EXPECT_STREQ(clsBuf, "matlab.ui.Root");

    const uint64_t g0 = numkit_gfx_generation(ctx);
    numkit_val *r = numkit_engine_eval(ctx, "f = figure('Visible','off','Name','GuiFig');", &err);
    ASSERT_NE(r, nullptr) << err.message;
    numkit_val_release(r);

    int32_t kids[8]{};
    const size_t nKids = numkit_gfx_node_children(ctx, rootId, 0, kids, 8);
    ASSERT_EQ(nKids, 1u);
    const int32_t figId = kids[0];
    EXPECT_EQ(numkit_gfx_node_parent(ctx, figId), rootId);
    EXPECT_GT(numkit_gfx_node_class(ctx, figId, clsBuf, sizeof(clsBuf)), 0u);
    EXPECT_STREQ(clsBuf, "matlab.ui.Figure");

    numkit_val *nameVal = numkit_gfx_get_prop(ctx, figId, "Name", &err);
    ASSERT_NE(nameVal, nullptr) << err.message;
    char fmtBuf[64]{};
    EXPECT_GT(numkit_engine_format(ctx, nameVal, fmtBuf, sizeof(fmtBuf)), 0u);
    EXPECT_STREQ(fmtBuf, "GuiFig");
    numkit_val_release(nameVal);

    numkit_val *newTag = numkit_engine_eval(ctx, "'from_gui'", &err);
    ASSERT_NE(newTag, nullptr) << err.message;
    EXPECT_EQ(numkit_gfx_set_prop(ctx, figId, "Tag", newTag, &err), 0) << err.message;
    numkit_val_release(newTag);

    numkit_val *evCheck = numkit_engine_eval(ctx, "strcmp(f.Tag, 'from_gui')", &err);
    ASSERT_NE(evCheck, nullptr) << err.message;
    EXPECT_DOUBLE_EQ(numkit_val_as_double(evCheck, &err), 1.0);
    numkit_val_release(evCheck);

    numkit_gfx_event evs[32]{};
    const size_t nEvs = numkit_gfx_poll_events(ctx, g0, evs, 32);
    EXPECT_GT(nEvs, 2u);
    numkit_gfx_clear_events(ctx);
    EXPECT_EQ(numkit_gfx_poll_events(ctx, 0, evs, 32), 0u);

    numkit_engine_destroy(ctx);
    EXPECT_EQ(numkit_debug_live_values(), base);
}

TEST(NumkitGraphicsCApi, GraphicsSceneFullTreeTraversalAndLiveMutation)
{
    const int64_t base = numkit_debug_live_values();
    numkit_error err{};
    numkit_engine_ctx *ctx = createGfxTestEngine(&err);
    ASSERT_NE(ctx, nullptr) << err.message;

    const uint64_t g0 = numkit_gfx_generation(ctx);
    numkit_val *r = numkit_engine_eval(
        ctx,
        "f = figure('Visible','off','Name','PlotFig');"
        "ax = axes(f);"
        "h = plot(ax, [0 10], [0 20]);"
        "hold(ax, 'on');"
        "cl = xline(ax, 5, '--r', 'mid');",
        &err);
    ASSERT_NE(r, nullptr) << err.message;
    numkit_val_release(r);

    // Traverse Root -> Figure -> Axes -> [ConstantLine, Line] (newest-first)
    const int32_t rootId = numkit_gfx_root(ctx);
    int32_t figs[4]{};
    ASSERT_EQ(numkit_gfx_node_children(ctx, rootId, 0, figs, 4), 1u);
    int32_t axKids[4]{};
    ASSERT_EQ(numkit_gfx_node_children(ctx, figs[0], 0, axKids, 4), 1u);
    const int32_t axId = axKids[0];

    char clsBuf[80]{};
    EXPECT_GT(numkit_gfx_node_class(ctx, axId, clsBuf, sizeof(clsBuf)), 0u);
    EXPECT_STREQ(clsBuf, "matlab.graphics.axis.Axes");

    int32_t chartKids[8]{};
    ASSERT_EQ(numkit_gfx_node_children(ctx, axId, 0, chartKids, 8), 2u);
    // Newest-first: chartKids[0] = ConstantLine, chartKids[1] = Line
    EXPECT_GT(numkit_gfx_node_class(ctx, chartKids[0], clsBuf, sizeof(clsBuf)), 0u);
    EXPECT_STREQ(clsBuf, "matlab.graphics.chart.decoration.ConstantLine");
    const int32_t lineId = chartKids[1];
    EXPECT_GT(numkit_gfx_node_class(ctx, lineId, clsBuf, sizeof(clsBuf)), 0u);
    EXPECT_STREQ(clsBuf, "matlab.graphics.chart.primitive.Line");

    // Mutate Line.YData directly from host C-API -> verify Axes.YLim auto-updates to [0 200]
    numkit_val *newY = numkit_engine_eval(ctx, "[0 200]", &err);
    ASSERT_NE(newY, nullptr) << err.message;
    ASSERT_EQ(numkit_gfx_set_prop(ctx, lineId, "YData", newY, &err), 0) << err.message;
    numkit_val_release(newY);

    numkit_val *ylimV = numkit_gfx_get_prop(ctx, axId, "YLim", &err);
    ASSERT_NE(ylimV, nullptr) << err.message;
    ASSERT_EQ(numkit_val_numel(ylimV), 2u);
    ASSERT_EQ(numkit_val_type(ylimV), NUMKIT_DTYPE_DOUBLE);
    const double *ylData = static_cast<const double *>(numkit_val_raw_data(ylimV));
    ASSERT_NE(ylData, nullptr);
    EXPECT_DOUBLE_EQ(ylData[0], 0.0);
    EXPECT_DOUBLE_EQ(ylData[1], 200.0);
    numkit_val_release(ylimV);

    numkit_gfx_event evs[64]{};
    EXPECT_GT(numkit_gfx_poll_events(ctx, g0, evs, 64), 4u);

    numkit_engine_destroy(ctx);
    EXPECT_EQ(numkit_debug_live_values(), base);
}
