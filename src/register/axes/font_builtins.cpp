// src/register/scene_axes_font_builtins.cpp
#include "register/axes/axes_common.hpp"

#include <keel/array.h>
#include <keel/math.h>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/error.hpp>

namespace numkit::gfx::detail {

namespace {

void collectFontNodesRec(const GraphicsScene &scene, NodeId id,
                         keel::Array<NodeId> &out, keel::Allocator *mr)
{
    auto appendUnique = [&](NodeId nid) {
        if (!scene.hasNode(nid))
            return;
        for (NodeId ex : out) {
            if (ex == nid)
                return;
        }
        out.push_back(nid);
    };
    if (!scene.hasNode(id))
        return;

    const ClassId cls = scene.classOf(id);
    if (cls == ClassId::Figure) {
        for (NodeId cid : scene.childIds(id))
            collectFontNodesRec(scene, cid, out, mr);
        appendUnique(scene.decorationId(id, DecorationSlot::Title));
        return;
    }
    if (cls == ClassId::TiledChartLayout) {
        for (NodeId cid : scene.childIds(id))
            collectFontNodesRec(scene, cid, out, mr);
        appendUnique(scene.decorationId(id, DecorationSlot::Title));
        appendUnique(scene.decorationId(id, DecorationSlot::Subtitle));
        appendUnique(scene.decorationId(id, DecorationSlot::XLabel));
        appendUnique(scene.decorationId(id, DecorationSlot::YLabel));
        return;
    }
    if (cls == ClassId::Axes || cls == ClassId::PolarAxes) {
        appendUnique(id);
        appendUnique(scene.decorationId(id, DecorationSlot::Title));
        appendUnique(scene.decorationId(id, DecorationSlot::Subtitle));
        appendUnique(scene.decorationId(id, DecorationSlot::XLabel));
        appendUnique(scene.decorationId(id, DecorationSlot::YLabel));
        appendUnique(scene.decorationId(id, DecorationSlot::YLabelRight));
        appendUnique(scene.decorationId(id, DecorationSlot::ZLabel));
        for (NodeId cid : scene.childIds(id)) {
            const ClassId chCls = scene.classOf(cid);
            if (chCls == ClassId::Text || chCls == ClassId::ConstantLine)
                appendUnique(cid);
        }
        return;
    }
    if (cls == ClassId::Legend) {
        appendUnique(id);
        appendUnique(scene.decorationId(id, DecorationSlot::Title));
        return;
    }
    if (cls == ClassId::ColorBar) {
        appendUnique(id);
        appendUnique(scene.decorationId(id, DecorationSlot::XLabel));
        return;
    }
    appendUnique(id);
}

void extractTargetRoots(GraphicsScene &scene, keel::ArrayRef<Value> args,
                        keel::Array<NodeId> &rootsOut, keel::usize &nextIdx)
{
    nextIdx = 0;
    if (!args.empty() && args[0].isObject() && isSceneGraphicsHandle(args[0])) {
        for (keel::usize i = 0; i < numkit::objects::count(args[0]); ++i) {
            keel::i32 hid = -1;
            bool inSc = false;
            if (graphicsHandleAt(args[0], i, hid, inSc) && inSc && scene.hasNode(hid))
                rootsOut.push_back(hid);
        }
        nextIdx = 1;
        return;
    }
    rootsOut.push_back(scene.ensureCurrentFigure());
}

void scene_fontsize(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 3, "fontsize");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::Array<NodeId> roots(mr);
    keel::usize idx = 0;
    extractTargetRoots(scene, args, roots, idx);
    if (idx >= args.size()) {
        throw Error("fontsize: missing font size or scaling argument.",
                    0, 0, "fontsize", "", "numkit:graphics:InvalidArgument");
    }

    keel::Array<NodeId> targets(mr);
    for (NodeId r : roots)
        collectFontNodesRec(scene, r, targets, mr);

    enum class Mode : keel::u8 { Absolute, Scale };
    Mode mode = Mode::Absolute;
    keel::f64 numVal = 0.0;
    keel::String units = keel::String::from("points", mr);

    const Value &a0 = args[idx];
    if (a0.isText()) {
        const keel::String tok = a0.toString();
        if (asciiEqualNoCase(tok, "increase")) {
            mode = Mode::Scale;
            numVal = 1.1;
        } else if (asciiEqualNoCase(tok, "decrease")) {
            mode = Mode::Scale;
            numVal = 1.0 / 1.1;
        } else if (asciiEqualNoCase(tok, "scale")) {
            if (idx + 1 >= args.size() || !args[idx + 1].isNumeric() || args[idx + 1].numel() != 1) {
                throw Error("fontsize: 'scale' requires a positive numeric scale factor.",
                            0, 0, "fontsize", "", "numkit:graphics:InvalidArgument");
            }
            mode = Mode::Scale;
            numVal = args[idx + 1].toScalar();
        } else {
            throw Error("fontsize: expected a positive size, 'scale', 'increase', or 'decrease'.",
                        0, 0, "fontsize", "", "numkit:graphics:InvalidOption");
        }
    } else if (a0.isNumeric() && a0.numel() == 1) {
        numVal = a0.toScalar();
        if (idx + 1 < args.size()) {
            if (!args[idx + 1].isText()) {
                throw Error("fontsize: units argument must be a string.",
                            0, 0, "fontsize", "", "numkit:graphics:InvalidArgument");
            }
            const keel::String uTok = args[idx + 1].toString();
            if (asciiEqualNoCase(uTok, "scale")) {
                mode = Mode::Scale;
            } else if (asciiEqualNoCase(uTok, "points") || asciiEqualNoCase(uTok, "pixels")
                       || asciiEqualNoCase(uTok, "inches") || asciiEqualNoCase(uTok, "centimeters")
                       || asciiEqualNoCase(uTok, "normalized")) {
                mode = Mode::Absolute;
                units = uTok.clone(mr);
                units.to_ascii_lower_in_place();
            } else {
                throw Error("fontsize: invalid font units.",
                            0, 0, "fontsize", "", "numkit:graphics:InvalidOption");
            }
        }
    } else {
        throw Error("fontsize: invalid argument type.",
                    0, 0, "fontsize", "", "numkit:graphics:InvalidArgument");
    }

    if (!keel::is_finite(numVal) || !(numVal > 0.0)) {
        throw Error("fontsize: size or scale factor must be a positive finite scalar.",
                    0, 0, "fontsize", "", "numkit:graphics:InvalidArgument");
    }

    if (mode == Mode::Absolute) {
        for (NodeId nid : targets) {
            if (!scene.hasProperty(nid, "FontSize"))
                continue;
            // Empty owned Axes labels (e.g. unused Subtitle/ZLabel) stay auto-cascaded from Axes.
            if (scene.classOf(nid) == ClassId::Text && scene.ownerAxesOf(nid) != kInvalidNodeId) {
                if (scene.getProperty(nid, "String", mr).toString().empty())
                    continue;
            }
            if (scene.hasProperty(nid, "FontUnits")) {
                scene.setProperty(nid, "FontUnits", Value::fromString(units, mr), mr);
                scene.setProperty(nid, "FontSize", Value::scalar(numVal, mr), mr);
            } else {
                const keel::f64 pt = GraphicsScene::convertFontSizeUnits(
                    numVal, units, "points", scene.fontContainerHeightPt(nid, mr));
                scene.setProperty(nid, "FontSize", Value::scalar(pt, mr), mr);
            }
        }
        outs[0] = Value();
        return;
    }

    // Relative scale / increase / decrease.
    // Snapshot pre-scale FontSize and manual flags before Axes cascading mutates owned labels/decorations.
    struct SavedFont {
        NodeId id = kInvalidNodeId;
        keel::f64 curSize = 10.0;
        bool wasManual = false;
        bool autoOwnedByTargetAxes = false;
    };
    auto inTargets = [&](NodeId q) -> bool {
        for (NodeId t : targets) {
            if (t == q) return true;
        }
        return false;
    };

    keel::Array<SavedFont> snap(mr);
    snap.reserve(targets.size());
    for (NodeId nid : targets) {
        if (!scene.hasNode(nid) || !scene.hasProperty(nid, "FontSize"))
            continue;
        SavedFont sf;
        sf.id = nid;
        sf.curSize = scene.getProperty(nid, "FontSize", mr).toScalar();
        sf.wasManual = scene.isFontSizeManual(nid);
        const NodeId owId = scene.ownerAxesOf(nid);
        if (scene.classOf(nid) == ClassId::Text && owId != kInvalidNodeId && inTargets(owId)) {
            const ClassId owCls = scene.classOf(owId);
            if ((owCls == ClassId::Axes || owCls == ClassId::PolarAxes)
                && (scene.decorationId(owId, DecorationSlot::Title) == nid
                    || scene.decorationId(owId, DecorationSlot::Subtitle) == nid
                    || scene.decorationId(owId, DecorationSlot::XLabel) == nid
                    || scene.decorationId(owId, DecorationSlot::YLabel) == nid
                    || scene.decorationId(owId, DecorationSlot::YLabelRight) == nid
                    || scene.decorationId(owId, DecorationSlot::ZLabel) == nid)) {
                sf.autoOwnedByTargetAxes = !sf.wasManual;
            }
        }
        snap.push_back(sf);
    }

    auto computeScaled = [&](NodeId nid, keel::f64 baseVal) -> keel::f64 {
        keel::f64 scaled = baseVal * numVal;
        bool isPtOrPx = true;
        if (scene.hasProperty(nid, "FontUnits")) {
            const keel::String u = scene.getProperty(nid, "FontUnits", mr).toString();
            isPtOrPx = asciiEqualNoCase(u, "points") || asciiEqualNoCase(u, "pixels");
        }
        if (isPtOrPx)
            return keel::max(1.0, keel::round(scaled));
        return keel::max(1e-4, scaled);
    };

    for (const SavedFont &sf : snap) {
        if (sf.autoOwnedByTargetAxes)
            continue; // Updated automatically via parent Axes cascade (preserves multiplier).
        const keel::f64 nextSz = computeScaled(sf.id, sf.curSize);
        scene.setProperty(sf.id, "FontSize", Value::scalar(nextSz, mr), mr);
        scene.setFontSizeManual(sf.id, sf.wasManual);
    }
    outs[0] = Value();
}

void scene_fontname(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 2, "fontname");
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::Array<NodeId> roots(mr);
    keel::usize idx = 0;
    extractTargetRoots(scene, args, roots, idx);
    if (idx >= args.size() || !args[idx].isText()) {
        throw Error("fontname: font name must be a character vector or string.",
                    0, 0, "fontname", "", "numkit:graphics:InvalidArgument");
    }
    const keel::String fname = args[idx].toString();
    if (fname.empty()) {
        throw Error("fontname: font name cannot be empty.",
                    0, 0, "fontname", "", "numkit:graphics:InvalidArgument");
    }

    keel::Array<NodeId> targets(mr);
    for (NodeId r : roots)
        collectFontNodesRec(scene, r, targets, mr);

    const Value nameVal = Value::fromString(fname, mr);
    for (NodeId nid : targets) {
        if (scene.hasProperty(nid, "FontName"))
            scene.setProperty(nid, "FontName", nameVal, mr);
    }
    outs[0] = Value();
}

constexpr SceneBuiltinEntry kAxesFontEntries[] = {
        {"layout", "fontsize",    &scene_fontsize},
        {"layout", "fontname",    &scene_fontname},
};

} // anonymous namespace

void registerSceneAxesBuiltins(Engine &engine)
{
    registerAxesLayoutBuiltins(engine);
    registerAxesDecorBuiltins(engine);
    registerAxesLimitsBuiltins(engine);
    registerSceneEntries(engine, kAxesFontEntries);
}

} // namespace numkit::gfx::detail
