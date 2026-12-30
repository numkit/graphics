// src/register/scene_axes_decor_builtins.cpp
#include "register/axes/axes_common.hpp"

#include <keel/arena.h>
#include <keel/array.h>
#include <keel/math.h>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/string_ops.hpp>

namespace numkit::gfx::detail {

namespace {

void labelHelper(keel::StringRef slot, keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId targetId = kInvalidNodeId;
    keel::usize idx = 0;
    if (!args.empty()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h) && isLabelOwner(scene, h)) {
            targetId = h;
            idx = 1;
        }
    }
    if (targetId == kInvalidNodeId) {
        // If the figure's most recent child is a HeatmapChart (e.g. heatmap(...); title('...')),
        // target it directly instead of creating a new overlapping Axes.
        const NodeId figId = scene.currentFigureId();
        const keel::ArrayRef<NodeId> figKids = scene.childIds(figId);
        if (!figKids.empty()) {
            const NodeId topId = figKids.back();
            if (scene.classOf(topId) == ClassId::HeatmapChart)
                targetId = topId;
        }
        if (targetId == kInvalidNodeId)
            targetId = scene.ensureCurrentAxes();
    }

    const keel::String txt = (idx < args.size()) ? joinTextArg(args[idx], mr) : keel::String(mr);
    const NodeId textId = scene.setLabelText(targetId, slot, txt);
    keel::usize nvStart = idx + 1;
    NodeId subId = kInvalidNodeId;
    // title(titleText, subtitleText, Name, Value) two-string form.
    if (asciiEqualNoCase(slot, "title") && nvStart < args.size()
        && (args[nvStart].isText() || args[nvStart].isCell())) {
        const ClassSchema &txtSchema = schemaFor(ClassId::Text);
        const bool isPropName = ((args.size() - nvStart) % 2 == 0)
                                && args[nvStart].isText()
                                && txtSchema.findExactNoCase(args[nvStart].toString()) != nullptr;
        if (!isPropName) {
            subId = scene.setLabelText(targetId, "subtitle", joinTextArg(args[nvStart], mr));
            ++nvStart;
        }
    }
    if (textId != kInvalidNodeId && nvStart < args.size())
        applyNameValuePairs(scene, textId, args, nvStart, mr);

    outs[0] = (nargout >= 1) ? scene.makeHandleValue(textId, mr) : Value();
    if (nargout >= 2 && outs.size() >= 2)
        outs[1] = scene.makeHandleValue(subId, mr);
}

void scene_sgtitle(keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    NodeId figId = kInvalidNodeId;
    keel::usize idx = 0;
    if (!args.empty()) {
        NodeId h = kInvalidNodeId;
        if (extractSceneHandle(args[0], h)) {
            const ClassId hCls = scene.classOf(h);
            if (hCls == ClassId::Figure || hCls == ClassId::TiledChartLayout) {
                figId = h;
                idx = 1;
            }
        }
    }
    if (figId == kInvalidNodeId)
        figId = scene.ensureCurrentFigure();

    const keel::String txt = (idx < args.size()) ? joinTextArg(args[idx], mr) : keel::String(mr);
    const NodeId textId = scene.setSuperTitle(figId, txt, mr);
    if (textId != kInvalidNodeId && idx + 1 < args.size())
        applyNameValuePairs(scene, textId, args, idx + 1, mr);
    if (scene.classOf(figId) == ClassId::Figure)
        scene.adjustSubplotsForSuperTitle(figId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(textId, mr) : Value();
}

void scene_title(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ labelHelper("title", a, no, o, c); }
void scene_subtitle(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ labelHelper("subtitle", a, no, o, c); }
void scene_xlabel(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ labelHelper("xlabel", a, no, o, c); }
void scene_ylabel(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ labelHelper("ylabel", a, no, o, c); }
void scene_zlabel(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ labelHelper("zlabel", a, no, o, c); }

void scene_text(keel::ArrayRef<Value> args, keel::usize nargout,
                keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    NodeId explicitParent = kInvalidNodeId;
    const NodeId resolvedAx = resolvePlotTargetAxes(scene, args, idx, &explicitParent);
    const NodeId axId = (resolvedAx != kInvalidNodeId) ? resolvedAx : scene.ensureCurrentAxes();
    const NodeId textParent = (explicitParent != kInvalidNodeId
                               && (scene.classOf(explicitParent) == ClassId::Group
                                   || scene.classOf(explicitParent) == ClassId::HgTransform))
                                  ? explicitParent : axId;

    if (idx + 2 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
        const Value &xv = args[idx];
        const Value &yv = args[idx + 1];
        const Value *zv = nullptr;
        const Value *sv = nullptr;
        if (idx + 3 < args.size() && args[idx + 2].isNumeric()) {
            zv = &args[idx + 2];
            sv = &args[idx + 3];
            idx += 4;
        } else {
            sv = &args[idx + 2];
            idx += 3;
        }

        const keel::usize n = keel::max<keel::usize>(1, keel::max(xv.numel(), yv.numel()));
        auto elemText = [&](const Value &sVal, keel::usize k) -> keel::String {
            if (n == 1)
                return joinTextArg(sVal, mr);
            if (sVal.isCell()) {
                if (sVal.numel() == 0) return keel::String(mr);
                return numkit::cells::at(sVal, k < sVal.numel() ? k : sVal.numel() - 1).toString();
            }
            if (sVal.isString() && sVal.numel() > 1) {
                return numkit::strings::elem(sVal, k < sVal.numel() ? k : sVal.numel() - 1, mr);
            }
            if (sVal.isChar() && sVal.dims().rows() > 1) {
                const keel::usize nr = sVal.dims().rows();
                const keel::usize nc = sVal.dims().cols();
                const keel::usize r = (k < nr) ? k : (nr - 1);
                keel::String row(mr);
                row.reserve(nc);
                for (keel::usize c = 0; c < nc; ++c)
                    row.push_back(sVal.data<char>()[r + c * nr]);
                while (!row.empty() && row[row.size() - 1] == ' ')
                    row.pop_back();
                return row;
            }
            return joinTextArg(sVal, mr);
        };

        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> xvDv = xv.isEmpty() ? keel::ArrayRef<keel::f64>{} : numkit::coerce::viewDouble(xv, scratch);
        const keel::ArrayRef<keel::f64> yvDv = yv.isEmpty() ? keel::ArrayRef<keel::f64>{} : numkit::coerce::viewDouble(yv, scratch);
        const keel::ArrayRef<keel::f64> zvDv = (zv && !zv->isEmpty()) ? numkit::coerce::viewDouble(*zv, scratch) : keel::ArrayRef<keel::f64>{};
        keel::Array<NodeId> created(mr);
        created.reserve(n);
        for (keel::usize k = 0; k < n; ++k) {
            const keel::f64 x = xvDv.empty() ? 0.0 : xvDv[k < xvDv.size() ? k : xvDv.size() - 1];
            const keel::f64 y = yvDv.empty() ? 0.0 : yvDv[k < yvDv.size() ? k : yvDv.size() - 1];
            const keel::f64 z = zvDv.empty() ? 0.0 : zvDv[k < zvDv.size() ? k : zvDv.size() - 1];
            const NodeId tid = scene.createText(textParent, x, y, z, elemText(*sv, k));
            if (idx < args.size())
                applyNameValuePairs(scene, tid, args, idx, mr);
            created.push_back(tid);
        }
        outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
        return;
    }

    const NodeId tid = scene.createText(textParent, 0.0, 0.0, 0.0, {});
    if (idx < args.size())
        applyNameValuePairs(scene, tid, args, idx, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(tid, mr) : Value();
}

void scene_legend(keel::ArrayRef<Value> args, keel::usize nargout,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);

    // Special single-keyword forms: legend('off'|'hide'|'show'|'toggle'|'boxoff'|'boxon')
    if (idx + 1 == args.size() && args[idx].isText()) {
        const keel::String cmd = args[idx].toString();
        const NodeId existingLg = scene.decorationId(axId, DecorationSlot::Legend);
        if (asciiEqualNoCase(cmd, "off")) {
            if (existingLg != kInvalidNodeId)
                scene.deleteNode(existingLg);
            outs[0] = Value();
            return;
        }
        if (asciiEqualNoCase(cmd, "hide")) {
            if (existingLg != kInvalidNodeId)
                scene.setProperty(existingLg, "Visible", Value::fromString("off", mr), mr);
            outs[0] = Value();
            return;
        }
        if (asciiEqualNoCase(cmd, "show")) {
            const NodeId lgId = scene.createOrUpdateLegend(axId, {});
            scene.setProperty(lgId, "Visible", Value::fromString("on", mr), mr);
            outs[0] = (nargout >= 1) ? scene.makeHandleValue(lgId, mr) : Value();
            return;
        }
        if (asciiEqualNoCase(cmd, "toggle")) {
            const NodeId lgId = scene.createOrUpdateLegend(axId, {});
            const bool isOn = asciiEqualNoCase(scene.getProperty(lgId, "Visible", mr).toString(), "on");
            scene.setProperty(lgId, "Visible", Value::fromString(isOn ? "off" : "on", mr), mr);
            outs[0] = (nargout >= 1) ? scene.makeHandleValue(lgId, mr) : Value();
            return;
        }
        if (asciiEqualNoCase(cmd, "boxoff") || asciiEqualNoCase(cmd, "boxon")) {
            const NodeId lgId = scene.createOrUpdateLegend(axId, {});
            scene.setProperty(lgId, "Box", Value::fromString(asciiEqualNoCase(cmd, "boxon") ? "on" : "off", mr), mr);
            outs[0] = (nargout >= 1) ? scene.makeHandleValue(lgId, mr) : Value();
            return;
        }
    }

    // Separate label strings from trailing Legend Name-Value pairs.
    const ClassSchema &lgSchema = schemaFor(ClassId::Legend);
    keel::Array<keel::String> labels(mr);
    keel::usize nvStart = args.size();
    while (idx < args.size()) {
        if (args[idx].isCell()) {
            for (keel::usize k = 0; k < args[idx].numel(); ++k)
                labels.push_back(numkit::cells::at(args[idx], k).toString());
            ++idx;
            nvStart = idx;
            break;
        }
        if (args[idx].isText()) {
            const keel::String tok = args[idx].toString();
            // If an even number of args remain and tok is an exact Legend property name, start NV pairs here.
            if (((args.size() - idx) % 2 == 0) && lgSchema.findExactNoCase(tok) != nullptr) {
                nvStart = idx;
                break;
            }
            labels.push_back(tok.clone(mr));
            ++idx;
            continue;
        }
        if (args[idx].isStruct()) {
            nvStart = idx;
            break;
        }
        ++idx;
    }

    const NodeId lgId = scene.createOrUpdateLegend(axId, labels.as_ref());
    if (nvStart < args.size())
        applyNameValuePairs(scene, lgId, args, nvStart, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(lgId, mr) : Value();
}

void scene_colorbar(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);

    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "off") || asciiEqualNoCase(tok, "hide")) {
            const NodeId cbId = scene.decorationId(axId, DecorationSlot::ColorBar);
            if (cbId != kInvalidNodeId)
                scene.deleteNode(cbId);
            outs[0] = Value();
            return;
        }
    }

    const NodeId cbId = scene.createOrUpdateColorBar(axId);
    if (idx < args.size() && args[idx].isText()) {
        // Positional Location argument (e.g. colorbar('southoutside', ...))
        if ((args.size() - idx) % 2 == 1) {
            scene.setProperty(cbId, "Location", args[idx], mr);
            ++idx;
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, cbId, args, idx, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(cbId, mr) : Value();
}

void constantLineHelper(char axisChar, keel::ArrayRef<Value> args, keel::usize nargout,
                        keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();

    keel::usize idx = 0;
    const NodeId axId = resolveLeadingAxes(scene, args, idx);
    if (idx >= args.size()) {
        throw Error("xline/yline: numeric intercept value is required.",
                    0, 0, axisChar == 'x' ? "xline" : "yline", "", "numkit:graphics:InvalidArgument");
    }
    const bool okCoord = args[idx].isNumeric() || args[idx].isLogical()
        || (args[idx].isObject() && !isSceneGraphicsHandle(args[idx])
            && (numkit::objects::classNameRef(args[idx]) == "datetime" || numkit::objects::classNameRef(args[idx]) == "duration"));
    if (!okCoord) {
        throw Error("xline/yline: numeric intercept value is required.",
                    0, 0, axisChar == 'x' ? "xline" : "yline", "", "numkit:graphics:InvalidArgument");
    }
    const Value &vals = args[idx++];

    keel::String lineSpec(mr);
    keel::String label(mr);
    const ClassSchema &clSchema = schemaFor(ClassId::ConstantLine);
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (!((args.size() - idx) % 2 == 0 && clSchema.findExactNoCase(tok) != nullptr)) {
            lineSpec = tok.clone(mr);
            ++idx;
            if (idx < args.size() && args[idx].isText()) {
                const keel::String tok2 = args[idx].toString();
                if (!((args.size() - idx) % 2 == 0 && clSchema.findExactNoCase(tok2) != nullptr)) {
                    label = tok2.clone(mr);
                    ++idx;
                }
            }
        }
    }

    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> valsDv = numkit::coerce::viewDouble(vals, scratch);
    keel::Array<NodeId> created(mr);
    created.reserve(valsDv.size());
    for (keel::usize k = 0; k < valsDv.size(); ++k) {
        const NodeId clId = scene.createConstantLine(axId, axisChar, valsDv[k], label);
        if (!lineSpec.empty()) {
            // Simple linespec parsing: '--', '-.', ':', '-' and single-letter color.
            keel::String ls(mr);
            if (lineSpec.find("--") != keel::kInvalidIndex) ls = keel::String::from("--", mr);
            else if (lineSpec.find("-.") != keel::kInvalidIndex) ls = keel::String::from("-.", mr);
            else if (lineSpec.find(':') != keel::kInvalidIndex) ls = keel::String::from(":", mr);
            else if (lineSpec.find('-') != keel::kInvalidIndex) ls = keel::String::from("-", mr);
            if (!ls.empty())
                scene.setProperty(clId, "LineStyle", Value::fromString(ls, mr), mr);
            for (keel::usize c = 0; c < lineSpec.size(); ++c) {
                const char ch = lineSpec[c];
                if (ch == 'r' || ch == 'g' || ch == 'b' || ch == 'c' || ch == 'm'
                    || ch == 'y' || ch == 'k' || ch == 'w') {
                    const char cs[2] = {ch, '\0'};
                    scene.setProperty(clId, "Color", Value::fromString(cs, mr), mr);
                    break;
                }
            }
        }
        if (idx < args.size())
            applyNameValuePairs(scene, clId, args, idx, mr);
        created.push_back(clId);
    }

    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void scene_xline(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ constantLineHelper('x', a, no, o, c); }
void scene_yline(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ constantLineHelper('y', a, no, o, c); }

constexpr SceneBuiltinEntry kAxesDecorEntries[] = {
        {"layout", "title",       &scene_title},
        {"layout", "subtitle",    &scene_subtitle},
        {"layout", "sgtitle",     &scene_sgtitle},
        {"layout", "xlabel",      &scene_xlabel},
        {"layout", "ylabel",      &scene_ylabel},
        {"layout", "zlabel",      &scene_zlabel},
        {"layout", "text",        &scene_text},
        {"layout", "legend",      &scene_legend},
        {"layout", "colorbar",    &scene_colorbar},
        {"line",   "xline",       &scene_xline},
        {"line",   "yline",       &scene_yline},
};

} // anonymous namespace

void registerAxesDecorBuiltins(Engine &engine)
{
    registerSceneEntries(engine, kAxesDecorEntries);
}

} // namespace numkit::gfx::detail
