// Engine-free direct C++ API tests for numkit::gfx & numkit::figrender (<numkit/graphics.hpp>).

#include <gtest/gtest.h>

#include <keel/core.h>
#include <keel/string.h>
#include <keel/array.h>
#include <numkit/graphics.hpp>
#include <numkit/value/cell_ops.hpp>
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

TEST(GraphicsCppApiTest, TextBackgroundEdgeMarginAndRotationRender)
{
    ng::GraphicsScene scene;
    keel::Allocator *mr = scene.allocator();
    const ng::NodeId figId = scene.createOrActivateFigure(1);
    const ng::NodeId axId = scene.ensureCurrentAxes(figId);
    const ng::NodeId txtId = scene.createChartNode(ng::ClassId::Text, axId);

    const double pos[2] = {0.5, 0.5};
    const double bg[3] = {0.4, 0.6, 0.8};
    const double ec[3] = {0.9, 0.1, 0.1};
    scene.setProperty(txtId, "Position", makeRowVec(mr, pos), mr);
    scene.setProperty(txtId, "String", Value::fromString("0.35398", mr), mr);
    scene.setProperty(txtId, "BackgroundColor", makeRowVec(mr, bg), mr);
    scene.setProperty(txtId, "EdgeColor", makeRowVec(mr, ec), mr);
    scene.setProperty(txtId, "LineWidth", Value::scalar(1.5, mr), mr);
    scene.setProperty(txtId, "Margin", Value::scalar(4.0, mr), mr);
    scene.setProperty(txtId, "HorizontalAlignment", Value::fromString("center", mr), mr);
    scene.setProperty(txtId, "VerticalAlignment", Value::fromString("middle", mr), mr);

    numkit::FigureState state;
    ASSERT_TRUE(ng::projectSceneFigureToRenderState(scene, figId, state, mr));
    ASSERT_EQ(state.axes.size(), 1u);
    ASSERT_EQ(state.axes[0].datasets.size(), 1u);
    const auto &ds = state.axes[0].datasets[0];
    EXPECT_EQ(ds.kind, numkit::RenderChartKind::Text);
    EXPECT_TRUE(ds.hasFaceColor && !ds.faceNone);
    EXPECT_EQ(ds.faceColor.r, 102u);
    EXPECT_EQ(ds.faceColor.g, 153u);
    EXPECT_EQ(ds.faceColor.b, 204u);
    EXPECT_TRUE(ds.hasEdgeColor && !ds.edgeNone);
    EXPECT_EQ(ds.edgeColor.r, 230u);
    EXPECT_DOUBLE_EQ(ds.textMargin, 4.0);

    const keel::Array<keel::u8> rgb = nf::renderFigureRgb(state, 240, 180);
    ASSERT_EQ(rgb.size(), 240u * 180u * 3u);
    keel::usize bgHits = 0u;
    keel::usize edgeHits = 0u;
    for (keel::usize i = 0u; i + 2u < rgb.size(); i += 3u) {
        if (rgb[i] >= 96u && rgb[i] <= 108u && rgb[i + 1] >= 147u && rgb[i + 1] <= 159u && rgb[i + 2] >= 198u && rgb[i + 2] <= 210u) {
            ++bgHits;
        }
        if (rgb[i] >= 210u && rgb[i + 1] <= 45u && rgb[i + 2] <= 45u) {
            ++edgeHits;
        }
    }
    EXPECT_GT(bgHits, 100u);
    EXPECT_GT(edgeHits, 20u);

    // Rotated text with BackgroundColor must also emit filled rotated box pixels.
    scene.setProperty(txtId, "Rotation", Value::scalar(45.0, mr), mr);
    numkit::FigureState rotState;
    ASSERT_TRUE(ng::projectSceneFigureToRenderState(scene, figId, rotState, mr));
    EXPECT_DOUBLE_EQ(rotState.axes[0].datasets[0].textRotation, 45.0);
    const keel::Array<keel::u8> rotRgb = nf::renderFigureRgb(rotState, 240, 180);
    keel::usize rotBgHits = 0u;
    for (keel::usize i = 0u; i + 2u < rotRgb.size(); i += 3u) {
        if (rotRgb[i] >= 96u && rotRgb[i] <= 108u && rotRgb[i + 1] >= 147u && rotRgb[i + 1] <= 159u && rotRgb[i + 2] >= 198u && rotRgb[i + 2] <= 210u) {
            ++rotBgHits;
        }
    }
    EXPECT_GT(rotBgHits, 100u);
}

TEST(GraphicsCppApiTest, MultilineCellInterpreterNonePolarAnd3DText)
{
    ng::GraphicsScene scene;
    keel::Allocator *mr = scene.allocator();
    const ng::NodeId figId = scene.createOrActivateFigure(1);
    const ng::NodeId axId = scene.ensureCurrentAxes(figId);

    // 1. Multi-line CELL String with Interpreter='none' preserves literal '\alpha_1'
    const ng::NodeId txtId = scene.createChartNode(ng::ClassId::Text, axId);
    const double pos[3] = {1.0, 2.0, 3.0};
    scene.setProperty(txtId, "Position", makeRowVec(mr, pos), mr);
    Value cellStr = numkit::cells::create(1u, 2u, mr);
    numkit::cells::atMut(cellStr, 0u) = Value::fromString("\\alpha_1", mr);
    numkit::cells::atMut(cellStr, 1u) = Value::fromString("Line 2", mr);
    scene.setProperty(txtId, "String", keel::move(cellStr), mr);
    scene.setProperty(txtId, "Interpreter", Value::fromString("none", mr), mr);

    const double view3d[2] = {-37.5, 30.0};
    scene.setProperty(axId, "View", makeRowVec(mr, view3d), mr);
    const ng::NodeId ln3 = scene.createChartNode(ng::ClassId::Line, axId);
    const double xv[2] = {0.0, 4.0};
    const double yv[2] = {0.0, 4.0};
    const double zv[2] = {0.0, 4.0};
    scene.setProperty(ln3, "XData", makeRowVec(mr, xv), mr);
    scene.setProperty(ln3, "YData", makeRowVec(mr, yv), mr);
    scene.setProperty(ln3, "ZData", makeRowVec(mr, zv), mr);

    numkit::FigureState state3d;
    ASSERT_TRUE(ng::projectSceneFigureToRenderState(scene, figId, state3d, mr));
    ASSERT_EQ(state3d.axes.size(), 1u);
    const auto &tds = state3d.axes[0].datasets[0];
    EXPECT_EQ(tds.kind, numkit::RenderChartKind::Text);
    EXPECT_EQ(tds.label, "\\alpha_1\nLine 2");
    EXPECT_FALSE(tds.texInterpreter);
    ASSERT_EQ(tds.z.size(), 1u);
    EXPECT_DOUBLE_EQ(tds.z[0], 3.0);
    const keel::String svg3d = nf::renderFigureSvg(state3d, 320, 240);
    EXPECT_NE(svg3d.find("\\alpha_1"), keel::kInvalidIndex);
    EXPECT_NE(svg3d.find("Line 2"), keel::kInvalidIndex);

    // 2. PolarAxes Text renders BackgroundColor box without distorting RLim
    const ng::NodeId pFig = scene.createOrActivateFigure(2);
    const ng::NodeId pAx = scene.createChartNode(ng::ClassId::PolarAxes, pFig, false);
    const ng::NodeId pTxt = scene.createChartNode(ng::ClassId::Text, pAx);
    const double pPos[2] = {0.5, 100.0};
    const double bg[3] = {0.4, 0.6, 0.8};
    scene.setProperty(pTxt, "Position", makeRowVec(mr, pPos), mr);
    scene.setProperty(pTxt, "String", Value::fromString("P", mr), mr);
    scene.setProperty(pTxt, "BackgroundColor", makeRowVec(mr, bg), mr);
    const double rlim[2] = {0.0, 2.0};
    scene.setProperty(pAx, "RLim", makeRowVec(mr, rlim), mr);
    numkit::FigureState pState;
    ASSERT_TRUE(ng::projectSceneFigureToRenderState(scene, pFig, pState, mr));
    const keel::String pSvg = nf::renderFigureSvg(pState, 320, 240);
    EXPECT_NE(pSvg.find(">P<"), keel::kInvalidIndex);
}

TEST(GraphicsCppApiTest, NextPlotReplaceVsReplaceChildrenAndLayoutPreserved)
{
    ng::GraphicsScene scene;
    auto *mr = scene.allocator();
    const ng::NodeId figId = scene.createOrActivateFigure(1);
    const ng::NodeId axId = scene.createAxes(figId);

    const keel::f64 posVals[4] = {0.6916, 0.11, 0.2134, 0.2157};
    scene.setProperty(axId, "Position", makeRowVec(mr, posVals), mr);
    scene.setProperty(axId, "Layout", Value::fromString("tile_1", mr), mr);
    scene.setProperty(axId, "Visible", Value::fromString("off", mr), mr);
    scene.setProperty(axId, "YDir", Value::fromString("reverse", mr), mr);
    const keel::f64 darVals[3] = {1.0, 1.0, 1.0};
    scene.setProperty(axId, "DataAspectRatio", makeRowVec(mr, darVals), mr);
    const ng::NodeId titleId = scene.decorationId(axId, ng::DecorationSlot::Title);
    ASSERT_NE(titleId, ng::kInvalidNodeId);
    scene.setProperty(titleId, "String", Value::fromString("Old Title", mr), mr);

    // 1. 'replacechildren': isHoldOn() is false; clears children but preserves properties and title
    scene.setProperty(axId, "NextPlot", Value::fromString("replacechildren", mr), mr);
    EXPECT_FALSE(scene.isHoldOn(axId));
    keel::discard(scene.createChartNode(ng::ClassId::Line, axId));
    EXPECT_EQ(scene.visibleChildren(axId).size(), 1u);
    scene.prepareAxesForPlot(axId, true, false);
    EXPECT_EQ(scene.visibleChildren(axId).size(), 0u);
    EXPECT_EQ(scene.getProperty(axId, "Visible", mr).toString(), "off");
    EXPECT_EQ(scene.getProperty(axId, "YDir", mr).toString(), "reverse");
    EXPECT_EQ(scene.getProperty(titleId, "String", mr).toString(), "Old Title");

    // 2. 'replace': clears children, resets non-PreserveOnReset props and title, preserves Position & Layout
    scene.setProperty(axId, "NextPlot", Value::fromString("replace", mr), mr);
    EXPECT_FALSE(scene.isHoldOn(axId));
    keel::discard(scene.createChartNode(ng::ClassId::Image, axId, false));
    scene.prepareAxesForPlot(axId, true, false);
    EXPECT_EQ(scene.visibleChildren(axId).size(), 0u);
    EXPECT_EQ(scene.getProperty(axId, "Visible", mr).toString(), "on");
    EXPECT_EQ(scene.getProperty(axId, "YDir", mr).toString(), "normal");
    EXPECT_EQ(scene.getProperty(axId, "Box", mr).toString(), "on");
    EXPECT_EQ(scene.getProperty(axId, "DataAspectRatioMode", mr).toString(), "auto");
    EXPECT_EQ(scene.getProperty(titleId, "String", mr).toString(), "");
    const Value posAfter = scene.getProperty(axId, "Position", mr);
    ASSERT_EQ(posAfter.numel(), 4u);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(posAfter, 0), posVals[0]);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(posAfter, 1), posVals[1]);
    EXPECT_EQ(scene.getProperty(axId, "Layout", mr).toString(), "tile_1");

    // 3. Auto-fitted Position (seedProperty) resets to factory default on 'replace'
    const ng::NodeId standaloneAx = scene.createAxes(figId);
    const keel::f64 autoPos[4] = {0.1479, 0.1183, 0.7042, 0.8299};
    scene.seedProperty(standaloneAx, "Position", makeRowVec(mr, autoPos), mr);
    scene.prepareAxesForPlot(standaloneAx, true, false);
    const Value resetPos = scene.getProperty(standaloneAx, "Position", mr);
    ASSERT_EQ(resetPos.numel(), 4u);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(resetPos, 0), 0.13);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(resetPos, 1), 0.11);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(resetPos, 2), 0.775);
    EXPECT_DOUBLE_EQ(numkit::doubleElem(resetPos, 3), 0.815);

    // 4. Dual-Y axes cleanup on clearAxes(ax, true)
    const ng::NodeId yyAx = scene.createAxes(figId);
    scene.setYYAxisSide(yyAx, true);
    EXPECT_EQ(scene.getProperty(yyAx, "YAxis", mr).numel(), 2u);
    scene.clearAxes(yyAx, /*resetProps=*/true);
    EXPECT_EQ(scene.getProperty(yyAx, "YAxis", mr).numel(), 1u);
}
