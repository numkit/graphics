// src/builtin/register/graphics/graphics_library.cpp
//
// Engine-coupled install hub for the Model-First GraphicsScene graphics
// service, handle accessors (set/get/findobj/findall/isgraphics/ishandle/isvalid),
// figure export, and miscellaneous utility builtins.

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/core/engine.hpp>
#include <numkit/core/engine_attachment.hpp>
#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/graphics/library.hpp>
#include <numkit/value/error.hpp>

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
    explicit GraphicsSceneAttachment(keel::Allocator *mr) : scene_(mr) {}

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
        if (obj.isObject() && obj.objectCount() == 1
            && graphicsHandleAt(obj, 0, sceneId, inScene) && inScene) {
            handledOut = true;
            return scene_.hasProperty(sceneId, propName);
        }
        handledOut = false;
        return false;
    }

    bool deleteObjectHandles(const Value &obj) override
    {
        bool anyHandled = false;
        for (keel::usize k = 0; k < obj.objectCount(); ++k) {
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
        "graphics", keel::make_unique<GraphicsSceneAttachment>(engine.allocator()));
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

void set_reg(keel::ArrayRef<Value> args, keel::usize nargout,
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

void get_reg(keel::ArrayRef<Value> args, keel::usize,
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

void findobj_reg(keel::ArrayRef<Value> args, keel::usize,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneFind(args, /*includeHidden=*/false, outs, ctx))
        return;
    outs[0] = numkit::gfx::scene(coreEngine(ctx)).makeHandleColumn({}, ctx.engine->allocator());
}

void findall_reg(keel::ArrayRef<Value> args, keel::usize,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneFind(args, /*includeHidden=*/true, outs, ctx))
        return;
    outs[0] = numkit::gfx::scene(coreEngine(ctx)).makeHandleColumn({}, ctx.engine->allocator());
}

void isgraphics_reg(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneIsGraphics(args, outs, ctx))
        return;
    outs[0] = args.empty() ? Value() : Value::logicalScalar(false, ctx.engine->allocator());
}

void ishandle_reg(keel::ArrayRef<Value> args, keel::usize,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneIsHandle(args, outs, ctx))
        return;
    outs[0] = args.empty() ? Value() : Value::logicalScalar(false, ctx.engine->allocator());
}

void isvalid_reg(keel::ArrayRef<Value> args, keel::usize,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    if (gfx::detail::trySceneIsValid(args, outs, ctx))
        return;
    if (!args.empty() && args[0].isObject() && args[0].objectIsHandle()) {
        outs[0] = coreEngine(ctx).isValidHandleObject(args[0]);
        return;
    }
    outs[0] = args.empty() ? Value() : Value::logicalScalar(false, ctx.engine->allocator());
}

void graphicsNoop_reg(keel::ArrayRef<Value>, keel::usize nargout,
                      keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    outs[0] = (nargout >= 1) ? Value::scalar(1.0, ctx.engine->allocator()) : Value();
}

void uicontrol_reg(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    const gfx::NodeId fid = scene.ensureCurrentFigure();
    const gfx::NodeId id = scene.createChartNode(gfx::ClassId::TextBox, fid, false);
    for (keel::usize i = 0; i + 1 < args.size(); i += 2) {
        if (!args[i].isChar() && !args[i].isString()) continue;
        const keel::String nm = args[i].toString();
        if (scene.hasProperty(id, nm))
            scene.setProperty(id, nm, args[i + 1], mr);
    }
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(id, mr) : Value();
}

void videoWriter_reg(keel::ArrayRef<Value> args, keel::usize,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    Value s = Value::structure(mr);
    const keel::String fn = (!args.empty() && (args[0].isChar() || args[0].isString()))
                                ? args[0].toString() : keel::String::from("output.avi");
    s.setFieldAll("Filename", Value::fromString(fn, mr));
    s.setFieldAll("FrameRate", Value::scalar(30.0, mr));
    s.setFieldAll("Quality", Value::scalar(75.0, mr));
    outs[0] = keel::move(s);
}

void open_reg(keel::ArrayRef<Value>, keel::usize nargout,
              keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    outs[0] = (nargout >= 1) ? Value::structure(ctx.engine->allocator()) : Value();
}

void writeVideo_reg(keel::ArrayRef<Value>, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &)
{
    outs[0] = Value();
}

void graphStub_reg(keel::ArrayRef<Value> args, keel::usize,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    Value s = Value::structure(mr);
    if (!args.empty()) s.setFieldAll("Adj", args[0]);
    outs[0] = keel::move(s);
}

void datacursormode_reg(keel::ArrayRef<Value> args, keel::usize nargout,
                        keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto *mr = ctx.engine->allocator();
    keel::String enableStr = keel::String::from("on");
    for (keel::usize i = 0; i < args.size(); ++i) {
        if (args[i].isChar() || args[i].isString()) {
            const keel::String tok = args[i].toString();
            if (tok.equals_ignore_ascii_case("off"))
                enableStr = keel::String::from("off");
            else if (tok.equals_ignore_ascii_case("on"))
                enableStr = keel::String::from("on");
        }
    }
    if (nargout >= 1) {
        Value s = Value::structure(mr);
        s.setFieldAll("Enable", Value::fromString(enableStr, mr));
        s.setFieldAll("SnapToDataVertex", Value::fromString("on", mr));
        s.setFieldAll("DisplayStyle", Value::fromString("datatip", mr));
        s.setFieldAll("UpdateFcn", Value::Empty);
        outs[0] = keel::move(s);
    } else {
        outs[0] = Value();
    }
}

void listfonts_reg(keel::ArrayRef<Value> args, keel::usize,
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
    Value c = Value::cell(fonts.size(), 1, mr);
    for (keel::usize i = 0; i < fonts.size(); ++i)
        c.cellAt(i) = Value::fromString(fonts[i], mr);
    outs[0] = keel::move(c);
}

void lsline_reg(keel::ArrayRef<Value>, keel::usize nargout, keel::MutArrayRef<Value> outs,
                CallContext &ctx)
{
    auto &sc = gfx::scene(coreEngine(ctx));
    const gfx::NodeId axId = sc.ensureCurrentAxes();
    const gfx::NodeId lid = sc.createChartNode(gfx::ClassId::Line, axId, true);
    outs[0] = (nargout >= 1) ? sc.makeHandleValue(lid, ctx.engine->allocator()) : Value();
}

struct GfxRegEntry {
    const char *name;
    void (*fn)(keel::ArrayRef<Value>, keel::usize, keel::MutArrayRef<Value>, CallContext &);
};

constexpr GfxRegEntry kHandleAccessorFns[] = {
    {"set",        &set_reg},
    {"get",        &get_reg},
    {"findobj",    &findobj_reg},
    {"findall",    &findall_reg},
    {"isgraphics", &isgraphics_reg},
    {"ishandle",   &ishandle_reg},
    {"isvalid",    &isvalid_reg},
};

constexpr GfxRegEntry kMiscGfxFns[] = {
    {"shg",         &graphicsNoop_reg},
    {"refreshdata", &graphicsNoop_reg},
    {"datetick",    &graphicsNoop_reg},
    {"uicontrol",   &uicontrol_reg},
    {"VideoWriter", &videoWriter_reg},
    {"open",        &open_reg},
    {"writeVideo",  &writeVideo_reg},
    {"digraph",     &graphStub_reg},
    {"graph",       &graphStub_reg},
    {"plotmatrix",  &graphicsNoop_reg},
    {"makedatatip", &graphicsNoop_reg},
    {"sound",       &graphicsNoop_reg},
    {"soundsc",     &graphicsNoop_reg},
    {"zplane",         &graphicsNoop_reg},
    {"datacursormode", &datacursormode_reg},
    {"createDatatip",  &datacursormode_reg},
    {"listfonts",      &listfonts_reg},
    {"lsline",         &lsline_reg},
};

} // anonymous namespace

void GraphicsLibrary::install(Engine &engine)
{
    (void)gfx::scene(engine); // ensure GraphicsSceneAttachment is attached
    gfx::detail::registerSceneGraphics(engine);
    for (const auto &entry : kHandleAccessorFns)
        engine.registerFunction("", entry.name, entry.fn);
    registerFigureExport(engine);
    for (const auto &entry : kMiscGfxFns)
        engine.registerFunction("", entry.name, entry.fn);
}

} // namespace numkit
