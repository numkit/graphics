// src/register/scene_class_builtins.cpp
#include <keel/arena.h>
#include <keel/algo.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/smart_ptr.h>
#include <keel/string.h>

#include <numkit/engine/engine.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/graphics/ui_dom.hpp>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/value.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>

#include "register/scene_helpers.hpp"


namespace numkit::gfx::detail {

namespace {

// ── BuiltinClass hooks for Scene classes ────────────────────────────────

bool scenePropGet(const Value &self, keel::StringRef name, Value &out, CallContext &ctx)
{
    NodeId id = kInvalidNodeId;
    if (!extractSceneHandle(self, id))
        return false;
    if (id == kPlaceholderNodeId) {
        throw Error("Unrecognized property for class 'matlab.graphics.GraphicsPlaceholder'.",
                    0, 0, "get", "", "numkit:graphics:UnrecognizedProperty");
    }
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    out = scene.getProperty(id, name, ctx.engine->allocator());
    return true;
}

bool scenePropSet(Value &self, keel::StringRef name, const Value &val, CallContext &ctx)
{
    NodeId id = kInvalidNodeId;
    if (!extractSceneHandle(self, id))
        return false;
    if (id == kPlaceholderNodeId) {
        throw Error("Cannot set property on 'matlab.graphics.GraphicsPlaceholder'.",
                    0, 0, "set", "", "numkit:graphics:UnrecognizedProperty");
    }
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    scene.setProperty(id, name, val, ctx.engine->allocator());
    return true;
}

void sceneEqOp(Value &, keel::ArrayRef<Value> args, keel::usize,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    if (args.size() < 2) {
        outs[0] = Value::logicalScalar(false, mr);
        return;
    }
    const Value &a = args[0];
    const Value &b = args[1];
    auto elemId = [](const Value &v, keel::usize idx, keel::i32 &idOut, bool &inSc) -> bool {
        if (v.isObject() && numkit::objects::count(v) > 0)
            return graphicsHandleAt(v, idx, idOut, inSc);
        return false;
    };
    const keel::usize na = a.isObject() ? numkit::objects::count(a) : a.numel();
    const keel::usize nb = b.isObject() ? numkit::objects::count(b) : b.numel();
    if (na == 0 || nb == 0) {
        outs[0] = Value::matrix(0, 0, ValueType::LOGICAL, mr);
        return;
    }
    const keel::usize n = (na == 1) ? nb : na;
    const Dims dims = (na == 1) ? b.dims() : a.dims();
    Value res = Value::matrix(dims.rows(), dims.cols(), ValueType::LOGICAL, mr);
    keel::u8 *dst = res.logicalSpanMut().data();
    for (keel::usize i = 0; i < n; ++i) {
        keel::i32 ida = -1, idb = -1;
        bool sca = false, scb = false;
        const bool ha = elemId(a, na == 1 ? 0 : i, ida, sca);
        const bool hb = elemId(b, nb == 1 ? 0 : i, idb, scb);
        dst[i] = (ha && hb && sca == scb && ida == idb && ida >= 0) ? 1u : 0u;
    }
    outs[0] = keel::move(res);
}

void sceneNeOp(Value &self, keel::ArrayRef<Value> args, keel::usize nargout,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    sceneEqOp(self, args, nargout, outs, ctx);
    if (outs[0].isLogical()) {
        keel::u8 *p = outs[0].logicalSpanMut().data();
        for (keel::usize i = 0; i < outs[0].numel(); ++i)
            p[i] = p[i] ? 0u : 1u;
    }
}

keel::String sceneDispText(Engine &engine, const Value &self)
{
    if (numkit::objects::count(self) != 1)
        return {};
    NodeId id = kInvalidNodeId;
    if (!extractSceneHandle(self, id))
        return {};
    if (id == kPlaceholderNodeId)
        return keel::String::from("  GraphicsPlaceholder with no properties.\n");
    const auto &scene = numkit::gfx::scene(engine);
    if (!scene.hasNode(id))
        return keel::String::from("  handle to deleted graphics object\n");
    const ClassId nodeCls = scene.classOf(id);
    const ClassSchema &s = schemaFor(nodeCls);
    if (nodeCls == ClassId::Figure) {
        const Value numV = scene.getProperty(id, "Number");
        const Value nameV = scene.getProperty(id, "Name");
        const Value posV = scene.getProperty(id, "Position");
        const Value visV = scene.getProperty(id, "Visible");
        keel::ArenaTemp scratch = keel::get_scratch(engine.allocator());
        const keel::ArrayRef<keel::f64> pos = numkit::coerce::viewDouble(posV, scratch);
        keel::String numStr = numV.isEmpty() ? keel::String::from("[]")
                                             : keel::format("{}", keel::as<keel::i32>(numV.toScalar()));
        return keel::format(
            "  Figure ({}) with properties:\n\n"
            "      Number: {}\n"
            "        Name: '{}'\n"
            "       Color: [3x1 double]\n"
            "    Position: [{:.4g} {:.4g} {:.4g} {:.4g}]\n"
            "     Visible: '{}'\n",
            numStr, numStr, nameV.toString(),
            pos[0], pos[1], pos[2], pos[3],
            visV.toString());
    }
    if (nodeCls == ClassId::Root) {
        const Value szV = scene.getProperty(id, "ScreenSize");
        keel::ArenaTemp scratch = keel::get_scratch(engine.allocator());
        const keel::ArrayRef<keel::f64> sz = numkit::coerce::viewDouble(szV, scratch);
        return keel::format(
            "  Graphics Root with properties:\n\n"
            "      CurrentFigure: [{}]\n"
            "         ScreenSize: [{:.4g} {:.4g} {:.4g} {:.4g}]\n"
            "  ShowHiddenHandles: '{}'\n",
            scene.currentFigureId() != kInvalidNodeId ? "1x1 Figure" : "0x0 GraphicsPlaceholder",
            sz[0], sz[1], sz[2], sz[3],
            scene.getProperty(id, "ShowHiddenHandles").toString());
    }
    if (nodeCls == ClassId::Theme) {
        return keel::format(
            "  GraphicsTheme with properties:\n\n"
            "              Name: '{}'\n"
            "    BaseColorStyle: '{}'\n",
            scene.getProperty(id, "Name").toString(),
            scene.getProperty(id, "BaseColorStyle").toString());
    }
    if (nodeCls == ClassId::Axes) {
        const Value xl = scene.getProperty(id, "XLim");
        const Value yl = scene.getProperty(id, "YLim");
        keel::ArenaTemp scratch = keel::get_scratch(engine.allocator());
        const keel::ArrayRef<keel::f64> xv = numkit::coerce::viewDouble(xl, scratch);
        const keel::ArrayRef<keel::f64> yv = numkit::coerce::viewDouble(yl, scratch);
        return keel::format(
            "  Axes with properties:\n\n"
            "             XLim: [{:.4g} {:.4g}]\n"
            "             YLim: [{:.4g} {:.4g}]\n"
            "           XScale: '{}'\n"
            "           YScale: '{}'\n"
            "         NextPlot: '{}'\n",
            xv[0], xv[1], yv[0], yv[1],
            scene.getProperty(id, "XScale").toString(),
            scene.getProperty(id, "YScale").toString(),
            scene.getProperty(id, "NextPlot").toString());
    }
    if (nodeCls == ClassId::Text) {
        return keel::format(
            "  Text ('{}') with properties:\n\n"
            "      String: '{}'\n"
            "    FontSize: {:.4g}\n",
            scene.getProperty(id, "String").toString(),
            scene.getProperty(id, "String").toString(),
            scene.getProperty(id, "FontSize").toScalar());
    }
    return keel::format("  {} with properties\n", s.className);
}

void registerOneSceneClass(Engine &engine, ClassId cid)
{
    const ClassSchema &schema = schemaFor(cid);
    BuiltinClass cls;
    cls.name = keel::String::from(schema.className);
    cls.isHandle = true;
    cls.heterogeneousGroup = keel::String::from("graphics");
    cls.superclasses.push_back(keel::String::from("matlab.graphics.Graphics"));
    cls.superclasses.push_back(keel::String::from("matlab.mixin.Handle"));
    cls.superclasses.push_back(keel::String::from("handle"));

    for (keel::usize i = 0; i < schema.propCount; ++i) {
        if (schema.props[i].isHidden())
            continue;
        cls.propNames.push_back(keel::String::from(schema.props[i].name));
        PropMeta pm;
        pm.name = keel::String::from(schema.props[i].name);
        pm.getAccess = keel::String::from("public");
        pm.setAccess = keel::String::from(schema.props[i].isReadOnly() ? "private" : "public");
        cls.propMeta.push_back(keel::move(pm));
    }

    cls.propGet = &scenePropGet;
    cls.propSet = &scenePropSet;
    cls.ops.put(keel::String::from("eq"), &sceneEqOp);
    cls.ops.put(keel::String::from("ne"), &sceneNeOp);
    cls.dispText = [&engine](const Value &self) -> keel::String {
        return sceneDispText(engine, self);
    };
    cls.construct = [cid](keel::ArrayRef<Value> args, CallContext &ctx) -> Value {
        auto &scene = numkit::gfx::scene(coreEngine(ctx));
        auto *mr = ctx.engine->allocator();
        if (cid == ClassId::Root)
            return scene.makeHandleValue(kRootNodeId, mr);
        if (cid == ClassId::Placeholder)
            return scene.makeHandleValue(kPlaceholderNodeId, mr);
        if (cid == ClassId::Figure) {
            const NodeId fid = scene.createFigure();
            applyNameValuePairs(scene, fid, args, 0, mr);
            scene.raiseFigure(fid);
            return scene.makeHandleValue(fid, mr);
        }
        if (cid == ClassId::Axes) {
            const NodeId axId = scene.createAxes();
            applyNameValuePairs(scene, axId, args, 0, mr);
            return scene.makeHandleValue(axId, mr);
        }
        if (cid == ClassId::PolarAxes) {
            const NodeId paxId = scene.createPolarAxes();
            applyNameValuePairs(scene, paxId, args, 0, mr);
            return scene.makeHandleValue(paxId, mr);
        }
        if (cid == ClassId::TiledChartLayout) {
            const NodeId tlId = scene.createTiledLayout(kInvalidNodeId, 1, 1);
            applyNameValuePairs(scene, tlId, args, 0, mr);
            return scene.makeHandleValue(tlId, mr);
        }
        if (cid == ClassId::Text) {
            const NodeId tid = scene.createText(kInvalidNodeId, 0.0, 0.0, 0.0, {});
            applyNameValuePairs(scene, tid, args, 0, mr);
            return scene.makeHandleValue(tid, mr);
        }
        if (cid == ClassId::Legend) {
            const NodeId lgId = scene.createOrUpdateLegend(scene.ensureCurrentAxes(), {});
            applyNameValuePairs(scene, lgId, args, 0, mr);
            return scene.makeHandleValue(lgId, mr);
        }
        if (cid == ClassId::ColorBar) {
            const NodeId cbId = scene.createOrUpdateColorBar(scene.ensureCurrentAxes());
            applyNameValuePairs(scene, cbId, args, 0, mr);
            return scene.makeHandleValue(cbId, mr);
        }
        if (cid == ClassId::ConstantLine) {
            const NodeId clId = scene.createConstantLine(kInvalidNodeId, 'x', 0.0, {});
            applyNameValuePairs(scene, clId, args, 0, mr);
            return scene.makeHandleValue(clId, mr);
        }
        if (GraphicsScene::isChartClass(cid) || cid == ClassId::TextBox) {
            const NodeId id = scene.createChartNode(cid, kInvalidNodeId, cid != ClassId::TextBox);
            if (cid == ClassId::Line) {
                Value def = Value::matrix(1, 2, ValueType::DOUBLE, mr);
                def.dataMut<keel::f64>()[0] = 0.0;
                def.dataMut<keel::f64>()[1] = 1.0;
                scene.seedProperty(id, "XData", def, mr);
                scene.seedProperty(id, "YData", def, mr);
            }
            applyNameValuePairs(scene, id, args, 0, mr);
            if (scene.hasNode(id) && GraphicsScene::isChartClass(cid))
                scene.recomputeAxesAutoLimits(scene.parentOf(id), mr);
            return scene.makeHandleValue(id, mr);
        }
        if (isUiComponentClass(cid) && cid != ClassId::UiGridLayoutOptions) {
            const NodeId id = createUiNode(scene, cid, kInvalidNodeId);
            applyNameValuePairs(scene, id, args, 0, mr);
            return scene.makeHandleValue(id, mr);
        }
        return scene.makeEmptyPlaceholder(mr);
    };
    engine.registerClass(keel::move(cls));
}

// ── Scene Builtins ──────────────────────────────────────────────────────

void scene_figure(keel::ArrayRef<Value> args, keel::usize nargout,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId fid = kInvalidNodeId;
    keel::usize nvStart = 0;

    if (args.empty() || args[0].isText() || args[0].isStruct()) {
        fid = scene.createFigure();
        nvStart = 0;
        if (nvStart < args.size())
            applyNameValuePairs(scene, fid, args, nvStart, mr);
        scene.raiseFigure(fid);
    } else if (args[0].isObject()) {
        NodeId existingId = kInvalidNodeId;
        if (numkit::objects::count(args[0]) != 1u ||
            !extractSceneHandle(args[0], existingId, /*requireScalar=*/true) ||
            !scene.hasNode(existingId) || scene.classOf(existingId) != ClassId::Figure) {
            throw Error("figure: handle must be a valid scalar Figure object.",
                        0, 0, "figure", "", "numkit:graphics:InvalidFigureHandle");
        }
        if (args.size() > 1u)
            throw Error("figure: too many input arguments.",
                        0, 0, "figure", "", "numkit:figure:TooManyInputs");
        const Value vis = scene.getProperty(existingId, "Visible", mr);
        if (vis.isText() && vis.toString().equals_ignore_ascii_case("off"))
            scene.setProperty(existingId, "Visible", Value::fromString("on", mr), mr);
        scene.setCurrentFigure(existingId);
        scene.raiseFigure(existingId);
        fid = existingId;
    } else if (args[0].isNumeric() && !args[0].isComplex() && args[0].numel() == 1) {
        const keel::f64 raw = args[0].toScalar();
        if (!keel::is_finite(raw) || raw < 1.0 || raw != keel::floor(raw)) {
            throw Error("figure: figure number must be a positive integer.",
                        0, 0, "figure", "", "numkit:graphics:InvalidFigureNumber");
        }
        if (args.size() > 1u)
            throw Error("figure: too many input arguments.",
                        0, 0, "figure", "", "numkit:figure:TooManyInputs");
        bool created = false;
        fid = scene.createOrActivateFigure(keel::as<keel::i32>(raw), &created);
        if (!created) {
            const Value vis = scene.getProperty(fid, "Visible", mr);
            if (vis.isText() && vis.toString().equals_ignore_ascii_case("off"))
                scene.setProperty(fid, "Visible", Value::fromString("on", mr), mr);
        }
        scene.raiseFigure(fid);
    } else {
        throw Error("figure: first argument must be a Figure handle, positive integer, or Name-Value pair.",
                    0, 0, "figure", "", "numkit:graphics:InvalidArgument");
    }

    outs[0] = (nargout >= 1) ? scene.makeHandleValue(fid, mr) : Value();
}

void scene_gcf(keel::ArrayRef<Value> args, keel::usize,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 0, 0, "gcf");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    const NodeId fid = scene.ensureCurrentFigure();
    outs[0] = scene.makeHandleValue(fid, mr);
}

void scene_groot(keel::ArrayRef<Value> args, keel::usize,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 0, 0, "groot");
    outs[0] = numkit::gfx::scene(coreEngine(ctx)).makeHandleValue(kRootNodeId, ctx.engine->allocator());
}

void scene_gobjects(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    keel::usize r = 1, c = 1;
    if (args.size() == 1 && args[0].isNumeric()) {
        if (args[0].numel() == 1 && !args[0].isComplex()) {
            r = c = keel::as<keel::usize>(keel::max(0.0, args[0].toScalar()));
        } else if (args[0].numel() >= 1) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> dv = numkit::coerce::viewDouble(args[0], scratch);
            r = keel::as<keel::usize>(keel::max(0.0, dv[0]));
            c = (dv.size() >= 2) ? keel::as<keel::usize>(keel::max(0.0, dv[1])) : r;
        }
    } else if (args.size() >= 2 && args[0].isNumeric() && args[1].isNumeric()) {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::f64 rVal = (!args[0].isComplex() && args[0].numel() == 1)
                                   ? args[0].toScalar()
                                   : (args[0].numel() >= 1 ? numkit::coerce::viewDouble(args[0], scratch)[0] : 0.0);
        const keel::f64 cVal = (!args[1].isComplex() && args[1].numel() == 1)
                                   ? args[1].toScalar()
                                   : (args[1].numel() >= 1 ? numkit::coerce::viewDouble(args[1], scratch)[0] : 0.0);
        r = keel::as<keel::usize>(keel::max(0.0, rVal));
        c = keel::as<keel::usize>(keel::max(0.0, cVal));
    }
    auto *res = mr ? mr : keel::default_allocator();
    const keel::usize n = r * c;
    keel::Array<keel::Arc<ObjectState>> states(res);
    states.reserve(n);
    for (keel::usize i = 0; i < n; ++i) {
        auto payload = keel::make_arc_in<GraphicsHandlePayload>(res);
        payload->handleId = kPlaceholderNodeId;
        payload->inScene = true;
        auto st = keel::make_arc_in<ObjectState>(res, res);
        st->native = keel::move(payload);
        states.push_back(keel::move(st));
    }
    outs[0] = numkit::objects::createArray("matlab.graphics.GraphicsPlaceholder",
                                 Dims(r, c), keel::move(states),
                                 /*isHandle=*/true, res);
}

void scene_clf(keel::ArrayRef<Value> args, keel::usize nargout,
               keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 0u, 2u, "clf");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    bool hasExplicitTarget = false;
    NodeId targetFig = kInvalidNodeId;
    bool doReset = false;
    keel::usize idx = 0u;
    if (idx < args.size() && !args[idx].isText()) {
        hasExplicitTarget = true;
        if (args[idx].isObject()) {
            if (!extractSceneHandle(args[idx], targetFig, /*requireScalar=*/true) ||
                !scene.hasNode(targetFig) || scene.classOf(targetFig) != ClassId::Figure) {
                throw Error("clf: handle must be a valid scalar Figure object.",
                            0, 0, "clf", "", "numkit:graphics:InvalidFigureHandle");
            }
        } else if (args[idx].isNumeric() && !args[idx].isComplex() && args[idx].numel() == 1u) {
            const keel::f64 raw = args[idx].toScalar();
            if (!keel::is_finite(raw) || raw < 1.0 || raw != keel::floor(raw)) {
                throw Error("clf: figure number must be a positive integer.",
                            0, 0, "clf", "", "numkit:graphics:InvalidFigureHandle");
            }
            targetFig = scene.findFigureByNumber(keel::as<keel::i32>(raw));
            if (targetFig == kInvalidNodeId) {
                throw Error("clf: figure number does not exist.",
                            0, 0, "clf", "", "numkit:graphics:InvalidFigureHandle");
            }
        } else {
            throw Error("clf: invalid figure handle or option.",
                        0, 0, "clf", "", "numkit:graphics:InvalidFigureHandle");
        }
        ++idx;
    }
    if (idx < args.size()) {
        if (idx + 1u == args.size() && args[idx].isText() &&
            asciiEqualNoCase(args[idx].toString(), "reset")) {
            doReset = true;
        } else {
            throw Error("clf: unrecognized option (expected 'reset').",
                        0, 0, "clf", "", "numkit:clf:InvalidOption");
        }
    }
    if (hasExplicitTarget) {
        scene.setCurrentFigure(targetFig);
    } else {
        targetFig = scene.ensureCurrentFigure();
    }

    scene.clearFigure(targetFig, doReset);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(targetFig, mr) : Value();
}

void closeOneFigureWithHook(Engine &eng, GraphicsScene &scene, NodeId fid, bool force, keel::Allocator *mr)
{
    if (!scene.hasNode(fid))
        return;
    if (!force && scene.classOf(fid) == ClassId::Figure) {
        const Value crf = scene.getProperty(fid, "CloseRequestFcn", mr);
        if (!crf.isEmpty() && !(crf.isText() && (crf.toString().empty() || asciiEqualNoCase(crf.toString(), "closereq")))) {
            invokeSceneCallback(eng, fid, "Close", crf);
            return;
        }
    }
    scene.closeFigure(fid, force);
}

void scene_close(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &eng = coreEngine(ctx);
    auto &scene = numkit::gfx::scene(eng);
    auto *mr = ctx.engine->allocator();

    if (args.empty()) {
        const NodeId cur = scene.currentFigureId();
        if (cur != kInvalidNodeId)
            closeOneFigureWithHook(eng, scene, cur, false, mr);
        outs[0] = (nargout >= 1) ? Value::scalar(1.0, mr) : Value();
        return;
    }

    bool forceOpt = false;
    for (keel::usize i = 1; i < args.size(); ++i) {
        if (args[i].isText() && asciiEqualNoCase(args[i].toString(), "force"))
            forceOpt = true;
    }

    if (args[0].isText()) {
        const keel::String tok = args[0].toString();
        if (asciiEqualNoCase(tok, "all")) {
            bool hidden = false;
            bool force = false;
            for (keel::usize i = 1; i < args.size(); ++i) {
                if (!args[i].isText()) continue;
                const keel::String opt = args[i].toString();
                if (asciiEqualNoCase(opt, "hidden")) hidden = true;
                if (asciiEqualNoCase(opt, "force"))  force = true;
            }
            if (force) {
                scene.closeAllFigures(hidden, true);
            } else {
                auto figs = scene.allChildren(kRootNodeId, mr);
                for (NodeId fid : figs) {
                    if (scene.classOf(fid) != ClassId::Figure) continue;
                    if (!hidden && !scene.isHandleVisible(fid)) continue;
                    closeOneFigureWithHook(eng, scene, fid, false, mr);
                }
            }
            outs[0] = (nargout >= 1) ? Value::scalar(1.0, mr) : Value();
            return;
        }
        auto figs = scene.allChildren(kRootNodeId, mr);
        for (NodeId fid : figs) {
            const Value nv = scene.getProperty(fid, "Name", mr);
            if (nv.toString() == tok)
                closeOneFigureWithHook(eng, scene, fid, forceOpt, mr);
        }
        outs[0] = (nargout >= 1) ? Value::scalar(1.0, mr) : Value();
        return;
    }

    if (args[0].isObject()) {
        for (keel::usize k = 0; k < numkit::objects::count(args[0]); ++k) {
            keel::i32 id = -1;
            bool inSc = false;
            if (!graphicsHandleAt(args[0], k, id, inSc) || !inSc || id == kPlaceholderNodeId)
                continue;
            if (!scene.hasNode(id))
                throw Error("Invalid or deleted object.", 0, 0, "close", "", "numkit:graphics:InvalidHandle");
            if (scene.classOf(id) == ClassId::Figure)
                closeOneFigureWithHook(eng, scene, id, forceOpt, mr);
            else if (scene.classOf(id) == ClassId::UiProgressDialog)
                scene.deleteNode(id);
        }
        outs[0] = (nargout >= 1) ? Value::scalar(1.0, mr) : Value();
        return;
    }

    if (args[0].isNumeric()) {
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> nums = numkit::coerce::viewDouble(args[0], scratch);
        for (keel::usize k = 0; k < nums.size(); ++k) {
            const keel::i32 num = keel::as<keel::i32>(nums[k]);
            const NodeId fid = scene.findFigureByNumber(num);
            if (fid != kInvalidNodeId)
                closeOneFigureWithHook(eng, scene, fid, forceOpt, mr);
        }
    }
    outs[0] = (nargout >= 1) ? Value::scalar(1.0, mr) : Value();
}

void scene_allchild(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 1, "allchild");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId id = kInvalidNodeId;
    if (args[0].isNumeric() && !args[0].isComplex() && args[0].numel() == 1 && args[0].toScalar() == 0.0) {
        id = kRootNodeId;
    } else if (!extractSceneHandle(args[0], id)) {
        outs[0] = scene.makeEmptyPlaceholder(mr);
        return;
    }
    auto kids = scene.allChildren(id, mr);
    outs[0] = scene.makeHandleColumn(kids.as_ref(), mr);
}

void scene_ancestor(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 2, 3, "ancestor");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId id = kInvalidNodeId;
    if (!extractSceneHandle(args[0], id)) {
        outs[0] = scene.makeEmptyPlaceholder(mr);
        return;
    }
    keel::Array<keel::String> types(mr);
    if (args[1].isText()) {
        types.push_back(args[1].toString());
    } else if (args[1].isCell()) {
        for (keel::usize i = 0; i < args[1].numel(); ++i)
            types.push_back(numkit::cells::at(args[1], i).toString());
    } else {
        throw Error("ancestor: second argument must be a type name or cell array of type names.",
                    0, 0, "ancestor", "", "numkit:graphics:InvalidArgument");
    }
    bool toplevel = false;
    if (args.size() == 3 && args[2].isText()) {
        if (asciiEqualNoCase(args[2].toString(), "toplevel"))
            toplevel = true;
    }
    const NodeId hit = scene.ancestor(id, types.as_ref(), toplevel);
    outs[0] = scene.makeHandleValue(hit, mr);
}

void scene_copyobj(keel::ArrayRef<Value> args, keel::usize,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 2, 2, "copyobj");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId parentId = kInvalidNodeId;
    if (args[1].isNumeric() && !args[1].isComplex() && args[1].numel() == 1 && args[1].toScalar() == 0.0) {
        parentId = kRootNodeId;
    } else if (!extractSceneHandle(args[1], parentId)) {
        throw Error("copyobj: second argument must be a valid parent graphics handle.",
                    0, 0, "copyobj", "", "numkit:graphics:InvalidParent");
    }

    if (args[0].isObject() && numkit::objects::count(args[0]) > 1) {
        keel::Array<NodeId> created(mr);
        created.reserve(numkit::objects::count(args[0]));
        for (keel::usize k = 0; k < numkit::objects::count(args[0]); ++k) {
            keel::i32 srcId = -1;
            bool inSc = false;
            if (!graphicsHandleAt(args[0], k, srcId, inSc) || !inSc)
                throw Error("copyobj: invalid source handle.", 0, 0, "copyobj", "", "numkit:graphics:InvalidHandle");
            created.push_back(scene.copyNode(srcId, parentId));
        }
        outs[0] = scene.makeHandleColumn(created.as_ref(), mr);
        return;
    }
    NodeId srcId = kInvalidNodeId;
    if (!extractSceneHandle(args[0], srcId))
        throw Error("copyobj: first argument must be a valid graphics handle.",
                    0, 0, "copyobj", "", "numkit:graphics:InvalidHandle");
    outs[0] = scene.makeHandleValue(scene.copyNode(srcId, parentId), mr);
}

void scene_reset(keel::ArrayRef<Value> args, keel::usize,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 1, "reset");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    if (args[0].isObject() && numkit::objects::count(args[0]) > 0) {
        for (keel::usize k = 0; k < numkit::objects::count(args[0]); ++k) {
            keel::i32 id = -1;
            bool inSc = false;
            if (graphicsHandleAt(args[0], k, id, inSc) && inSc && id != kPlaceholderNodeId)
                scene.resetNode(id);
        }
    }
    outs[0] = Value();
}

} // anonymous namespace

void registerSceneAxesBuiltins(Engine &engine);
void registerSceneChartsBuiltins(Engine &engine);
void registerSceneExtraBuiltins(Engine &engine);

void registerSceneGraphics(Engine &engine)
{
    registerOneSceneClass(engine, ClassId::Root);
    registerOneSceneClass(engine, ClassId::Figure);
    registerOneSceneClass(engine, ClassId::Theme);
    registerOneSceneClass(engine, ClassId::Placeholder);
    registerOneSceneClass(engine, ClassId::Axes);
    registerOneSceneClass(engine, ClassId::NumericRuler);
    registerOneSceneClass(engine, ClassId::PolarAxes);
    registerOneSceneClass(engine, ClassId::TiledChartLayout);
    registerOneSceneClass(engine, ClassId::Text);
    registerOneSceneClass(engine, ClassId::Legend);
    registerOneSceneClass(engine, ClassId::ColorBar);
    registerOneSceneClass(engine, ClassId::ConstantLine);
    registerOneSceneClass(engine, ClassId::Line);
    registerOneSceneClass(engine, ClassId::Scatter);
    registerOneSceneClass(engine, ClassId::Bar);
    registerOneSceneClass(engine, ClassId::Surface);
    registerOneSceneClass(engine, ClassId::Patch);
    registerOneSceneClass(engine, ClassId::Quiver);
    registerOneSceneClass(engine, ClassId::Contour);
    registerOneSceneClass(engine, ClassId::Stem);
    registerOneSceneClass(engine, ClassId::ErrorBar);
    registerOneSceneClass(engine, ClassId::Histogram);
    registerOneSceneClass(engine, ClassId::Area);
    registerOneSceneClass(engine, ClassId::Image);
    registerOneSceneClass(engine, ClassId::Stair);
    registerOneSceneClass(engine, ClassId::AnimatedLine);
    registerOneSceneClass(engine, ClassId::TextBox);
    registerOneSceneClass(engine, ClassId::Light);
    registerOneSceneClass(engine, ClassId::BoxChart);
    registerOneSceneClass(engine, ClassId::Histogram2);
    registerOneSceneClass(engine, ClassId::HeatmapChart);
    registerOneSceneClass(engine, ClassId::Rectangle);
    registerOneSceneClass(engine, ClassId::Group);
    registerOneSceneClass(engine, ClassId::HgTransform);
    registerOneSceneClass(engine, ClassId::FunctionLine);
    registerOneSceneClass(engine, ClassId::ParameterizedFunctionLine);
    registerOneSceneClass(engine, ClassId::UiGridLayout);
    registerOneSceneClass(engine, ClassId::UiGridLayoutOptions);
    registerOneSceneClass(engine, ClassId::UiPanel);
    registerOneSceneClass(engine, ClassId::UiTabGroup);
    registerOneSceneClass(engine, ClassId::UiTab);
    registerOneSceneClass(engine, ClassId::UiButtonGroup);
    registerOneSceneClass(engine, ClassId::UiButton);
    registerOneSceneClass(engine, ClassId::UiStateButton);
    registerOneSceneClass(engine, ClassId::UiLabel);
    registerOneSceneClass(engine, ClassId::UiCheckBox);
    registerOneSceneClass(engine, ClassId::UiRadioButton);
    registerOneSceneClass(engine, ClassId::UiSwitch);
    registerOneSceneClass(engine, ClassId::UiToggleSwitch);
    registerOneSceneClass(engine, ClassId::UiRockerSwitch);
    registerOneSceneClass(engine, ClassId::UiSlider);
    registerOneSceneClass(engine, ClassId::UiRangeSlider);
    registerOneSceneClass(engine, ClassId::UiSpinner);
    registerOneSceneClass(engine, ClassId::UiEditField);
    registerOneSceneClass(engine, ClassId::UiNumericEditField);
    registerOneSceneClass(engine, ClassId::UiTextArea);
    registerOneSceneClass(engine, ClassId::UiDropDown);
    registerOneSceneClass(engine, ClassId::UiListBox);
    registerOneSceneClass(engine, ClassId::UiLamp);
    registerOneSceneClass(engine, ClassId::UiToggleButton);
    registerOneSceneClass(engine, ClassId::UiHyperlink);
    registerOneSceneClass(engine, ClassId::UiHtml);
    registerOneSceneClass(engine, ClassId::UiImage);
    registerOneSceneClass(engine, ClassId::UiTable);
    registerOneSceneClass(engine, ClassId::UiTree);
    registerOneSceneClass(engine, ClassId::UiCheckBoxTree);
    registerOneSceneClass(engine, ClassId::UiTreeNode);
    registerOneSceneClass(engine, ClassId::UiMenu);
    registerOneSceneClass(engine, ClassId::UiContextMenu);
    registerOneSceneClass(engine, ClassId::UiToolbar);
    registerOneSceneClass(engine, ClassId::UiPushTool);
    registerOneSceneClass(engine, ClassId::UiToggleTool);
    registerOneSceneClass(engine, ClassId::UiProgressDialog);

    // Register matlab.ui.control.UIAxes sharing the Axes schema & dispatchers.
    {
        const ClassSchema &axSchema = schemaFor(ClassId::Axes);
        BuiltinClass uiAx;
        uiAx.name = keel::String::from("matlab.ui.control.UIAxes");
        uiAx.isHandle = true;
        uiAx.heterogeneousGroup = keel::String::from("graphics");
        uiAx.superclasses.push_back(keel::String::from("matlab.graphics.axis.Axes"));
        uiAx.superclasses.push_back(keel::String::from("matlab.graphics.Graphics"));
        uiAx.superclasses.push_back(keel::String::from("matlab.mixin.Handle"));
        uiAx.superclasses.push_back(keel::String::from("handle"));
        for (keel::usize i = 0; i < axSchema.propCount; ++i) {
            if (axSchema.props[i].isHidden()) continue;
            uiAx.propNames.push_back(keel::String::from(axSchema.props[i].name));
            PropMeta pm;
            pm.name = keel::String::from(axSchema.props[i].name);
            pm.getAccess = keel::String::from("public");
            pm.setAccess = keel::String::from(axSchema.props[i].isReadOnly() ? "private" : "public");
            uiAx.propMeta.push_back(keel::move(pm));
        }
        uiAx.propGet = &scenePropGet;
        uiAx.propSet = &scenePropSet;
        uiAx.ops.put(keel::String::from("eq"), &sceneEqOp);
        uiAx.ops.put(keel::String::from("ne"), &sceneNeOp);
        uiAx.dispText = [&engine](const Value &self) -> keel::String {
            return sceneDispText(engine, self);
        };
        engine.registerClass(keel::move(uiAx));
    }

    constexpr SceneBuiltinEntry kSceneEntries[] = {
        {"layout", "figure",   &scene_figure},
        {"layout", "gcf",      &scene_gcf},
        {"layout", "clf",      &scene_clf},
        {"layout", "close",    &scene_close},
        {"handle", "groot",    &scene_groot},
        {"handle", "gobjects", &scene_gobjects},
        {"handle", "allchild", &scene_allchild},
        {"handle", "ancestor", &scene_ancestor},
        {"handle", "copyobj",  &scene_copyobj},
        {"handle", "reset",    &scene_reset},
    };
    registerSceneEntries(engine, kSceneEntries);

    registerSceneAxesBuiltins(engine);
    registerSceneChartsBuiltins(engine);
    registerSceneExtraBuiltins(engine);
}

} // namespace numkit::gfx::detail
