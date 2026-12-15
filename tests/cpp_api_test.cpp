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

Value makeRowVec(keel::Allocator *mr, std::initializer_list<double> vals)
{
    Value v = Value::matrix(1u, vals.size(), ValueType::DOUBLE, mr);
    double *dst = v.dataMut<keel::f64>();
    keel::usize i = 0u;
    for (double x : vals) dst[i++] = x;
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
