// Engine-free direct C++ API tests for numkit::gfx & numkit::figrender (<numkit/graphics.hpp>).

#include <gtest/gtest.h>

#include <keel/core.h>
#include <keel/string.h>
#include <keel/array.h>
#include <numkit/graphics.hpp>
#include <numkit/value/value.hpp>
#include <numkit/value/subscripts.hpp>

namespace ng = numkit::gfx;
namespace nf = numkit::figrender;
using numkit::Value;
using numkit::ValueType;

namespace {

template <keel::usize N>
Value makeRowVec(keel::Allocator *mr, const double (&vals)[N])
{
    Value v = Value::matrix(1u, N, ValueType::DOUBLE, mr);
    double *dst = v.dataMut<keel::f64>();
    for (keel::usize i = 0u; i < N; ++i) dst[i] = vals[i];
    return v;
}

} // namespace

TEST(GraphicsCppApiTest, PropertySchemaAndHandles)
{
    EXPECT_TRUE(ng::asciiEqualNoCase("Color", "color"));
    EXPECT_FALSE(ng::asciiEqualNoCase("Color", "Colors"));
    EXPECT_TRUE(ng::asciiStartsWithNoCase("Visible", "vis"));

    EXPECT_EQ(ng::parseOnOff(Value::logicalScalar(true), "Visible"), "on");
    EXPECT_EQ(ng::parseOnOff(Value::fromString("OFF"), "Visible"), "off");

    const Value rgb = ng::parseColorSpec(Value::fromString("red"), false, false, "Color");
    EXPECT_EQ(rgb.numel(), 3u);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(rgb, 0), 1.0);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(rgb, 1), 0.0);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(rgb, 2), 0.0);

    const Value defCol = ng::factoryDefaultValue(ng::ClassId::Figure, "Color");
    EXPECT_EQ(defCol.numel(), 3u);

    const Value h = numkit::makeGraphicsHandleValue("matlab.graphics.chart.primitive.Line", 42);
    EXPECT_EQ(numkit::graphicsHandleIdOf(h), 42);
}

TEST(GraphicsCppApiTest, SceneLifecycleLimitsCheckpointAndRender)
{
    ng::GraphicsScene scene;
    const ng::NodeId figId = scene.createOrActivateFigure(1);
    const ng::NodeId axId = scene.ensureCurrentAxes(figId);
    const ng::NodeId lineId = scene.createChartNode(ng::ClassId::Line, axId);

    scene.setProperty(lineId, "XData", makeRowVec(scene.allocator(), {0.0, 2.0, 5.0}), scene.allocator());
    scene.setProperty(lineId, "YData", makeRowVec(scene.allocator(), {1.0, 4.0, 2.0}), scene.allocator());
    scene.setProperty(lineId, "Color", Value::fromString("blue"), scene.allocator());
    scene.recomputeAxesAutoLimits(axId, scene.allocator());

    const Value xlim = scene.getProperty(axId, "XLim", scene.allocator());
    EXPECT_EQ(xlim.numel(), 2u);
    EXPECT_LE(numkit::doubleElem(xlim, 0), 0.0);
    EXPECT_GE(numkit::doubleElem(xlim, 1), 5.0);

    const Value handleVal = scene.makeHandleValue(lineId, scene.allocator());
    EXPECT_TRUE(numkit::isSceneGraphicsHandle(handleVal));
    EXPECT_EQ(numkit::graphicsHandleIdOf(handleVal), lineId);

    const auto cp = scene.checkpoint();
    scene.setProperty(axId, "Title", Value::fromString("Temporary"), scene.allocator());
    scene.restore(cp);

    numkit::FigureState state;
    ASSERT_TRUE(ng::projectSceneFigureToRenderState(scene, figId, state, scene.allocator()));
    EXPECT_FALSE(state.axes.empty());

    const keel::Array<keel::f64> ticks = nf::niceTicks(0.0, 10.0, 5);
    EXPECT_FALSE(ticks.empty());

    const keel::String svg = nf::renderFigureSvg(state, 320, 240);
    EXPECT_NE(svg.find("<svg"), keel::kInvalidIndex);

    const keel::Array<keel::u8> rgb = nf::renderFigureRgb(state, 64, 48);
    EXPECT_EQ(rgb.size(), 64u * 48u * 3u);
}

TEST(GraphicsCppApiTest, PimplSealedSceneContract)
{
    static_assert(sizeof(ng::GraphicsScene) <= 48, "GraphicsScene must remain Pimpl-sealed");

    ng::GraphicsScene scene;
    keel::Allocator *mr = scene.allocator();

    // Placeholder validity vs node existence
    EXPECT_TRUE(scene.isValidNode(ng::kPlaceholderNodeId));
    EXPECT_FALSE(scene.hasNode(ng::kPlaceholderNodeId));

    const ng::NodeId figId = scene.createOrActivateFigure(1);
    const ng::NodeId axId = scene.ensureCurrentAxes(figId);
    EXPECT_TRUE(scene.hasNode(figId));
    EXPECT_TRUE(scene.hasNode(axId));
    EXPECT_NE(scene.rulerId(axId, 'x'), ng::kInvalidNodeId);
    EXPECT_NE(scene.rulerId(axId, 'y'), ng::kInvalidNodeId);
    EXPECT_NE(scene.decorationId(axId, ng::DecorationSlot::Title), ng::kInvalidNodeId);

    scene.setSubplotSlot(axId, ng::SubplotSlot{2, 2, 3});
    const ng::SubplotSlot sp = scene.subplotSlotOf(axId);
    EXPECT_EQ(sp.rows, 2);
    EXPECT_EQ(sp.cols, 2);
    EXPECT_EQ(sp.index, 3);

    const ng::NodeId lineId = scene.createChartNode(ng::ClassId::Line, axId);
    EXPECT_EQ(scene.peekExplicitProperty(lineId, "XData"), nullptr);
    const double xv[3] = {1.0, 2.0, 3.0};
    const double yv[3] = {4.0, 5.0, 6.0};
    scene.seedProperty(lineId, "XData", makeRowVec(mr, xv), mr);
    scene.seedProperty(lineId, "YData", makeRowVec(mr, yv), mr);
    EXPECT_NE(scene.peekExplicitProperty(lineId, "XData"), nullptr);
    scene.recomputeAxesAutoLimits(axId, mr);
    const ng::AxesBoundsFlags bf = scene.axesBoundsFlags(axId);
    EXPECT_TRUE(bf.anyX);
    EXPECT_TRUE(bf.anyY);
    EXPECT_DOUBLE_EQ(bf.xMin, 1.0);
    EXPECT_DOUBLE_EQ(bf.xMax, 3.0);

    const ng::NodeId alId = scene.createChartNode(ng::ClassId::AnimatedLine, axId);
    scene.animatedLineAddPoints(alId, makeRowVec(mr, xv), makeRowVec(mr, yv), nullptr, mr);
    const ng::AnimatedLineView alv = scene.animatedLinePointsView(alId);
    EXPECT_EQ(alv.x.size(), 3u);
    EXPECT_EQ(alv.y.size(), 3u);
    EXPECT_FALSE(alv.hasZ);
}
