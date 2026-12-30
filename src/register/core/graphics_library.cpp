// src/builtin/register/graphics/graphics_library.cpp
//
// Engine-coupled install hub for the Model-First GraphicsScene graphics
// service, handle accessors (set/get/findobj/findall/isgraphics/ishandle/isvalid),
// figure export, and miscellaneous utility builtins.

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>
#include <keel/array.h>

#include <numkit/engine/engine.hpp>
#include <numkit/engine/engine_attachment.hpp>
#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/graphics/library.hpp>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>

#include "register/scene_helpers.hpp"

namespace numkit::gfx {

namespace {

class SceneSnapshotImpl final : public EngineAttachmentSnapshot {
public:
    explicit SceneSnapshotImpl(GraphicsScene::SceneCheckpoint &&cp) : cp_(keel::move(cp)) {}
    const GraphicsScene::SceneCheckpoint &get() const noexcept { return cp_; }
private:
    GraphicsScene::SceneCheckpoint cp_;
};

class GraphicsSceneAttachment final : public EngineAttachment {
public:
    explicit GraphicsSceneAttachment(Engine &engine)
        : scene_(engine.allocator())
    {
        scene_.setNodeDeleteHook([&engine](NodeId id, const Value &cb) {
            detail::invokeSceneCallback(engine, id, "ObjectBeingDestroyed", cb);
        });
    }

    GraphicsScene &scene() noexcept { return scene_; }
    const GraphicsScene &scene() const noexcept { return scene_; }

    void onClearAll() override { scene_.closeAllFigures(true, true); }

    keel::UniquePtr<EngineAttachmentSnapshot> checkpoint() const override
    {
        return keel::make_unique<SceneSnapshotImpl>(scene_.checkpoint());
    }

    void restore(const EngineAttachmentSnapshot &snapshot) override
    {
        const auto &impl = static_cast<const SceneSnapshotImpl &>(snapshot);
        scene_.restore(impl.get());
    }

    bool hasObjectProperty(const Value &obj, keel::StringRef propName,
                           bool &handledOut) const override
    {
        keel::i32 sceneId = -1;
        bool inScene = false;
        if (obj.isObject() && objects::count(obj) == 1
            && graphicsHandleAt(obj, 0, sceneId, inScene) && inScene) {
            handledOut = true;
            return scene_.hasProperty(sceneId, propName);
        }
        handledOut = false;
        return false;
    }

    bool deleteObjectHandles(const Value &obj) override
    {
        if (obj.isObject() && objects::count(obj) == 0) {
            const keel::StringRef cn = objects::classNameRef(obj);
            if (cn.starts_with("matlab.graphics.") || cn.starts_with("matlab.ui."))
                return true;
        }
        bool anyHandled = false;
        for (keel::usize k = 0; k < objects::count(obj); ++k) {
            keel::i32 hid = -1;
            bool inScene = false;
            if (!graphicsHandleAt(obj, k, hid, inScene))
                continue;
            anyHandled = true;
            if (inScene && hid != kPlaceholderNodeId)
                scene_.deleteNode(hid, /*force=*/true);
        }
        return anyHandled;
    }

private:
    GraphicsScene scene_;
};

} // namespace

GraphicsScene &scene(Engine &engine)
{
    if (auto *att = engine.findAttachment("graphics"))
        return static_cast<GraphicsSceneAttachment *>(att)->scene();
    auto &created = engine.setAttachment(
        "graphics", keel::make_unique<GraphicsSceneAttachment>(engine));
    return static_cast<GraphicsSceneAttachment &>(created).scene();
}

const GraphicsScene &scene(const Engine &engine)
{
    if (const auto *att = engine.findAttachment("graphics"))
        return static_cast<const GraphicsSceneAttachment *>(att)->scene();
    return scene(const_cast<Engine &>(engine));
}

} // namespace numkit::gfx

namespace numkit::gfx::detail {
void registerSceneGraphics(Engine &engine);
bool trySceneGet(keel::ArrayRef<Value> args, keel::MutArrayRef<Value> outs, CallContext &ctx);
bool trySceneSet(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx);
bool trySceneIsValid(keel::ArrayRef<Value> args, keel::MutArrayRef<Value> outs, CallContext &ctx);
bool trySceneIsGraphics(keel::ArrayRef<Value> args, keel::MutArrayRef<Value> outs, CallContext &ctx);
bool trySceneIsHandle(keel::ArrayRef<Value> args, keel::MutArrayRef<Value> outs, CallContext &ctx);
bool trySceneFind(keel::ArrayRef<Value> args, bool includeHidden,
                  keel::MutArrayRef<Value> outs, CallContext &ctx);
} // namespace numkit::gfx::detail

namespace numkit {

void registerFigureExport(Engine &engine);

namespace {

void builtin_set(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneSet(args, nargout, outs, ctx))
        return;
    if (args.empty()) {
        outs[0] = Value();
        return;
    }
    throw Error("Invalid or deleted object.", 0, 0, "set", "", "numkit:graphics:InvalidHandle");
}

void builtin_get(keel::ArrayRef<Value> args, keel::usize,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneGet(args, outs, ctx))
        return;
    if (args.empty()) {
        outs[0] = Value();
        return;
    }
    throw Error("Invalid or deleted object.", 0, 0, "get", "", "numkit:graphics:InvalidHandle");
}

void builtin_findobj(keel::ArrayRef<Value> args, keel::usize,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneFind(args, /*includeHidden=*/false, outs, ctx))
        return;
    outs[0] = numkit::gfx::scene(coreEngine(ctx)).makeHandleColumn({}, ctx.engine->allocator());
}

void builtin_findall(keel::ArrayRef<Value> args, keel::usize,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneFind(args, /*includeHidden=*/true, outs, ctx))
        return;
    outs[0] = numkit::gfx::scene(coreEngine(ctx)).makeHandleColumn({}, ctx.engine->allocator());
}

void builtin_isgraphics(keel::ArrayRef<Value> args, keel::usize,
                        keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneIsGraphics(args, outs, ctx))
        return;
    outs[0] = args.empty() ? Value() : Value::logicalScalar(false, ctx.engine->allocator());
}

void builtin_ishandle(keel::ArrayRef<Value> args, keel::usize,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneIsHandle(args, outs, ctx))
        return;
    outs[0] = args.empty() ? Value() : Value::logicalScalar(false, ctx.engine->allocator());
}

void builtin_isvalid(keel::ArrayRef<Value> args, keel::usize,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneIsValid(args, outs, ctx))
        return;
    if (!args.empty() && args[0].isObject() && objects::isHandle(args[0])) {
        outs[0] = coreEngine(ctx).isValidHandleObject(args[0]);
        return;
    }
    outs[0] = args.empty() ? Value() : Value::logicalScalar(false, ctx.engine->allocator());
}

void builtin_uicontrol(keel::ArrayRef<Value> args, keel::usize nargout,
                       keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    const gfx::NodeId fid = scene.ensureCurrentFigure();
    const gfx::NodeId id = scene.createChartNode(gfx::ClassId::TextBox, fid, false);
    for (keel::usize i = 0; i + 1 < args.size(); i += 2) {
        if (!args[i].isText()) continue;
        const keel::String nm = args[i].toString();
        if (scene.hasProperty(id, nm))
            scene.setProperty(id, nm, args[i + 1], mr);
    }
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(id, mr) : Value();
}

void builtin_videoWriter(keel::ArrayRef<Value> args, keel::usize,
                         keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    Value s = structs::create(mr);
    const keel::String fn = (!args.empty() && args[0].isText())
                                ? args[0].toString() : keel::String::from("output.avi");
    structs::setFieldAll(s, "Filename", Value::fromString(fn, mr));
    structs::setFieldAll(s, "FrameRate", Value::scalar(30.0, mr));
    structs::setFieldAll(s, "Quality", Value::scalar(75.0, mr));
    outs[0] = keel::move(s);
}

void builtin_open(keel::ArrayRef<Value>, keel::usize nargout,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    outs[0] = (nargout >= 1) ? structs::create(ctx.engine->allocator()) : Value();
}

void builtin_writeVideo(keel::ArrayRef<Value>, keel::usize,
                        keel::MutArrayRef<Value> outs, CallContext &)
{
    outs[0] = Value();
}

void builtin_graphStub(keel::ArrayRef<Value> args, keel::usize,
                       keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    Value s = structs::create(mr);
    if (!args.empty()) structs::setFieldAll(s, "Adj", args[0]);
    outs[0] = keel::move(s);
}

void builtin_datacursormode(keel::ArrayRef<Value> args, keel::usize nargout,
                            keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    keel::String enableStr = keel::String::from("on");
    for (keel::usize i = 0; i < args.size(); ++i) {
        if (args[i].isText()) {
            const keel::String tok = args[i].toString();
            if (tok.equals_ignore_ascii_case("off"))
                enableStr = keel::String::from("off");
            else if (tok.equals_ignore_ascii_case("on"))
                enableStr = keel::String::from("on");
        }
    }
    if (nargout >= 1) {
        Value s = structs::create(mr);
        structs::setFieldAll(s, "Enable", Value::fromString(enableStr, mr));
        structs::setFieldAll(s, "SnapToDataVertex", Value::fromString("on", mr));
        structs::setFieldAll(s, "DisplayStyle", Value::fromString("datatip", mr));
        structs::setFieldAll(s, "UpdateFcn", Value::Empty);
        outs[0] = keel::move(s);
    } else {
        outs[0] = Value();
    }
}

void builtin_listfonts(keel::ArrayRef<Value> args, keel::usize,
                       keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    keel::Array<keel::String> fonts = figrender::listSystemFonts();
    if (!args.empty()) {
        auto &scene = numkit::gfx::scene(coreEngine(ctx));
        keel::i32 hid = -1;
        bool inScene = false;
        if (graphicsHandleAt(args[0], 0, hid, inScene) && inScene && scene.hasProperty(hid, "FontName")) {
            const keel::String cur = scene.getProperty(hid, "FontName", mr).toString();
            if (!cur.empty()) {
                bool found = false;
                for (const auto &f : fonts) {
                    if (f.equals_ignore_ascii_case(cur)) { found = true; break; }
                }
                if (!found)
                    fonts.push_back(cur.clone());
            }
        }
    }
    Value c = cells::create(fonts.size(), 1, mr);
    for (keel::usize i = 0; i < fonts.size(); ++i)
        cells::atMut(c, i) = Value::fromString(fonts[i], mr);
    outs[0] = keel::move(c);
}

void builtin_lsline(keel::ArrayRef<Value>, keel::usize nargout, keel::MutArrayRef<Value> outs,
                    CallContext &ctx)
{
    auto &sc = gfx::scene(coreEngine(ctx));
    const gfx::NodeId axId = sc.ensureCurrentAxes();
    const gfx::NodeId lid = sc.createChartNode(gfx::ClassId::Line, axId, true);
    outs[0] = (nargout >= 1) ? sc.makeHandleValue(lid, ctx.engine->allocator()) : Value();
}

void builtin_shg(keel::ArrayRef<Value> args, keel::usize nargout, keel::MutArrayRef<Value> outs,
                 CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 0u, 0u, "shg");
    argcheck::checkNargout(nargout, 0u, "shg");
    auto &sc = gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    const gfx::NodeId cur = sc.currentFigureId();
    if (cur != gfx::kInvalidNodeId && sc.hasNode(cur)) {
        const Value vis = sc.getProperty(cur, "Visible", mr);
        if (vis.isText() && vis.toString().equals_ignore_ascii_case("off"))
            sc.setProperty(cur, "Visible", Value::fromString("on", mr), mr);
        sc.raiseFigure(cur, /*forceShowWindow=*/true);
    }
    if (!outs.empty()) {
        outs[0] = Value();
    }
}

constexpr BuiltinEntry kHandleAccessorFns[] = {
    {"set",        &builtin_set},
    {"get",        &builtin_get},
    {"findobj",    &builtin_findobj},
    {"findall",    &builtin_findall},
    {"isgraphics", &builtin_isgraphics},
    {"ishandle",   &builtin_ishandle},
    {"isvalid",    &builtin_isvalid},
};

constexpr BuiltinEntry kMiscGfxFns[] = {
    {"shg",            &builtin_shg},
    {"refreshdata",    &gfx::detail::builtinNoop},
    {"datetick",       &gfx::detail::builtinNoop},
    {"uicontrol",      &builtin_uicontrol},
    {"VideoWriter",    &builtin_videoWriter},
    {"open",           &builtin_open},
    {"writeVideo",     &builtin_writeVideo},
    {"digraph",        &builtin_graphStub},
    {"graph",          &builtin_graphStub},
    {"plotmatrix",     &gfx::detail::builtinNoop},
    {"makedatatip",    &gfx::detail::builtinNoop},
    {"sound",          &gfx::detail::builtinNoop},
    {"soundsc",        &gfx::detail::builtinNoop},
    {"zplane",         &gfx::detail::builtinNoop},
    {"datacursormode", &builtin_datacursormode},
    {"createDatatip",  &builtin_datacursormode},
    {"listfonts",      &builtin_listfonts},
    {"lsline",         &builtin_lsline},
};

constexpr HelpItem kGfxHelp[] = {
    {"figure", "figure([N])", "Create or focus figure window"},
    {"axes", "axes(...)", "Create axes in current figure"},
    {"subplot", "subplot(M, N, P)", "Create axes in tiled positions"},
    {"plot", "plot(X, Y, [LINESPEC])", "2-D line plot"},
    {"scatter", "scatter(X, Y, [S, C])", "2-D scatter plot"},
    {"bar", "bar([X], Y)", "Bar graph"},
    {"hist", "hist(Y, [N])", "Histogram"},
    {"imagesc", "imagesc(C)", "Display image with scaled colors"},
    {"surf", "surf(X, Y, Z)", "3-D shaded surface plot"},
    {"xlabel", "xlabel(TXT)", "Label x-axis"},
    {"ylabel", "ylabel(TXT)", "Label y-axis"},
    {"title", "title(TXT)", "Add title to current axes"},
    {"legend", "legend(LABELS)", "Add legend to current axes"},
    {"hold", "hold('on'|'off')", "Retain current plot"},
    {"grid", "grid('on'|'off')", "Display axes grid lines"},
};

} // anonymous namespace

void GraphicsLibrary::install(Engine &engine)
{
    keel::discard(gfx::scene(engine)); // ensure GraphicsSceneAttachment is attached
    gfx::detail::registerSceneGraphics(engine);
    gfx::detail::registerBareEntries(engine, kHandleAccessorFns);
    registerFigureExport(engine);
    gfx::detail::registerBareEntries(engine, kMiscGfxFns);
    engine.registerHelpTopic("graphics", "2-D/3-D plotting, figures, and graphics scene export.",
                             false, keel::ArrayRef<HelpItem>(kGfxHelp));
}

} // namespace numkit
