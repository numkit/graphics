// src/graphics/scene_property_set.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_internal.hpp"
#include <numkit/value/error.hpp>
#include <numkit/value/object.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx {

void GraphicsScene::seedProperty(NodeId id, keel::StringRef canonicalProp, Value val, keel::Allocator *mr)
{
    GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return;
    auto *res = mr ? mr : impl_->mr_;
    if (n->classId == ClassId::Axes && canonicalProp == "Position") {
        n->autoFittedPos = true;
        n->hasBasePos = false;
        n->props.put(keel::String::from("InnerPosition", res), val);
        n->props.put(keel::String::from("OuterPosition", res), val);
        n->version = impl_->generation_ + 1;
    }
    n->props.put(keel::String::from(canonicalProp, res), keel::move(val));
}

const Value *GraphicsScene::peekExplicitProperty(NodeId id, keel::StringRef canonicalProp) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    return n ? n->props.get(canonicalProp) : nullptr;
}


void GraphicsScene::setProperty(NodeId id, keel::StringRef rawProp, const Value &val, keel::Allocator *mr)
{
    auto *res = mr ? mr : impl_->mr_;
    GraphicsNode *n = impl_->findNode(id);
    if (!n)
        throw Error("Invalid or deleted object.", 0, 0, "set", "", "numkit:graphics:InvalidHandle");

    // 1. Check `default<Class><Prop>` assignment (or 'remove').
    bool isFactory = false;
    ClassId targetCls = ClassId::Placeholder;
    const PropertySpec *defSpec = nullptr;
    keel::String canonKey;
    if (impl_->parseDefaultKey(rawProp, isFactory, targetCls, defSpec, canonKey)) {
        if (isFactory) {
            auto msg = keel::format("Factory default '{}' is read-only.", rawProp);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:ReadOnlyProperty");
        }
        if (val.isText() && asciiEqualNoCase(val.toString(), "remove")) {
            n->defaults.remove(canonKey);
        } else {
            Value validated = validatePropValue(*defSpec, val, res);
            n->defaults.put(keel::move(canonKey), keel::move(validated));
        }
        n->version = impl_->generation_ + 1;
        impl_->emitEvent(SceneEventKind::PropertyChanged, id, kInvalidNodeId, rawProp);
        return;
    }

    const ClassSchema &schema = schemaFor(n->classId);
    const keel::StringRef effProp = detail::resolveHiddenPropAlias(*this, n, rawProp);
    const PropertySpec *spec = schema.findProperty(effProp);
    if (!spec) {
        if (detail::isLegacyNoOpProp(n->classId, rawProp)) {
            n->props.put(keel::String::from(rawProp, impl_->mr_), val);
            n->version = impl_->generation_ + 1;
            return;
        }
        auto msg = keel::format("Unrecognized property '{}' for class '{}'.", rawProp, schema.className);
        throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:UnrecognizedProperty");
    }
    if (spec->isReadOnly()) {
        // Allow no-op write-back from chained handle mutation (e.g. `lg.Title.String = 'x'`
        // or `cb.Label.String = 'y'`), where the runtime writes back the identical handle.
        if (spec->kind == PropKind::Handle && val.isObject() && isSceneGraphicsHandle(val)) {
            const Value cur = getProperty(id, spec->name, res);
            if (cur.isObject() && objects::count(cur) == objects::count(val) && objects::count(cur) > 0) {
                bool same = true;
                for (keel::usize i = 0; i < objects::count(cur); ++i) {
                    keel::i32 idA = -1, idB = -1;
                    bool scA = false, scB = false;
                    if (!graphicsHandleAt(cur, i, idA, scA) || !graphicsHandleAt(val, i, idB, scB)
                        || !scA || !scB || idA != idB) {
                        same = false;
                        break;
                    }
                }
                if (same)
                    return;
            }
        }
        auto msg = keel::format("You cannot set the read-only property '{}' of '{}'.",
                                spec->name, schema.className);
        throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:ReadOnlyProperty");
    }

    const keel::StringRef prop(spec->name);

    // 2. Special 'default' / 'factory' reset keywords (for non-String/Any properties, or non-enum matches).
    if (val.isText()
        && spec->kind != PropKind::String && spec->kind != PropKind::StringOrCellStr
        && spec->kind != PropKind::Callback && spec->kind != PropKind::Any) {
        const keel::String s = val.toString();
        if (asciiEqualNoCase(s, "default")) {
            n->props.remove(prop);
            if (prop == "FontSize") n->fontSizeManual = false;
            if (prop == "FontWeight") n->fontWeightManual = false;
            n->version = impl_->generation_ + 1;
            impl_->emitEvent(SceneEventKind::PropertyChanged, id, kInvalidNodeId, prop);
            return;
        }
        if (asciiEqualNoCase(s, "factory")) {
            n->props.put(keel::String::from(prop, impl_->mr_), factoryDefaultValue(n->classId, prop, res));
            n->version = impl_->generation_ + 1;
            impl_->emitEvent(SceneEventKind::PropertyChanged, id, kInvalidNodeId, prop);
            return;
        }
    }

    // 3. Structural / relational setters.
    if (prop == "Parent") {
        const NodeId pid = graphicsHandleIdOf(val);
        if (pid < 0)
            throw Error("Parent must be a valid graphics handle.", 0, 0, "set", "", "numkit:graphics:InvalidParent");
        reparentNode(id, pid);
        return;
    }
    if (detail::trySetUiDynamicProperty(*this, *n, prop, val, res))
        return;

    if (n->classId == ClassId::Root && prop == "CurrentFigure") {
        if (val.isEmpty() || graphicsHandleIdOf(val) == kPlaceholderNodeId) {
            setCurrentFigure(kInvalidNodeId);
            return;
        }
        NodeId fid = graphicsHandleIdOf(val);
        if (fid < 0 && val.isNumeric() && val.numel() == 1)
            fid = findFigureByNumber(keel::as<keel::i32>(val.toScalar()));
        setCurrentFigure(fid);
        return;
    }

    if (n->classId == ClassId::Figure && prop == "CurrentAxes") {
        if (val.isEmpty() || graphicsHandleIdOf(val) == kPlaceholderNodeId) {
            n->currentAxesId = kInvalidNodeId;
            n->version = impl_->generation_ + 1;
            impl_->emitEvent(SceneEventKind::CurrentChanged, id, kInvalidNodeId, "CurrentAxes");
            return;
        }
        setCurrentAxes(graphicsHandleIdOf(val));
        return;
    }

    if (n->classId == ClassId::Figure && prop == "Theme") {
        keel::String styleStr;
        if (val.isText()) {
            static constexpr keel::StringRef kStyleChoices[] = {"light", "dark"};
            styleStr = matchEnumChoice(val, kStyleChoices, "Theme");
        } else {
            const NodeId tid = graphicsHandleIdOf(val);
            const GraphicsNode *srcTheme = impl_->findNode(tid);
            if (!srcTheme || srcTheme->classId != ClassId::Theme)
                throw Error("Theme must be 'light', 'dark', or a GraphicsTheme object.",
                            0, 0, "set", "", "numkit:graphics:InvalidTheme");
            styleStr = getProperty(tid, "BaseColorStyle", res).toString();
        }
        if (n->themeId != kInvalidNodeId)
            setProperty(n->themeId, "BaseColorStyle", Value::fromString(styleStr, res), res);
        n->props.put(keel::String::from("ThemeMode", impl_->mr_), Value::fromString("manual", res));
        n->version = impl_->generation_ + 1;
        impl_->emitEvent(SceneEventKind::PropertyChanged, id, kInvalidNodeId, "Theme");
        return;
    }

    // 4. Validate and store value.
    Value validated = validatePropValue(*spec, val, res);

    // Special validation: Limits vectors must be strictly increasing [lo, hi] (non-NaN; -Inf/Inf allowed).
    const bool isLimVec = (prop == "XLim" || prop == "YLim" || prop == "ZLim"
                           || prop == "CLim" || prop == "ALim" || prop == "RLim"
                           || prop == "ThetaLim" || prop == "Limits");
    if (isLimVec && validated.isNumeric() && validated.numel() == 2) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> lv = coerce::viewDouble(validated, scratch);
        const keel::f64 lo = lv[0];
        const keel::f64 hi = lv[1];
        if (keel::is_nan(lo) || keel::is_nan(hi) || !(lo < hi)) {
            auto msg = keel::format("Property '{}' must be a 2-element increasing numeric vector.", prop);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidLimits");
        }
    }

    // Text.Position accepts [x y] (promoted to [x y 0]) or [x y z].
    if (n->classId == ClassId::Text && prop == "Position") {
        if (!validated.isNumeric() || (validated.numel() != 2 && validated.numel() != 3)) {
            throw Error("Text Position must be a 2- or 3-element numeric vector.",
                        0, 0, "set", "", "numkit:graphics:InvalidPosition");
        }
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> pv = coerce::viewDouble(validated, scratch);
        Value p3 = Value::matrix(1, 3, ValueType::DOUBLE, res);
        p3.dataMut<keel::f64>()[0] = pv[0];
        p3.dataMut<keel::f64>()[1] = pv[1];
        p3.dataMut<keel::f64>()[2] = (validated.numel() == 3) ? pv[2] : 0.0;
        validated = keel::move(p3);
    }

    // Axes yyaxis right: route Y-side properties directly to right ruler without clobbering left.
    bool routedToRightRuler = false;
    if (n->classId == ClassId::Axes && n->yyRightActive && n->yAxisRightId != kInvalidNodeId) {
        if (prop == "YLim" || prop == "YLimMode" || prop == "YScale" || prop == "YDir"
            || prop == "YColor" || prop == "YColorMode" || prop == "YTick" || prop == "YTickMode"
            || prop == "YTickLabel" || prop == "YTickLabelMode" || prop == "YTickLabelRotation"
            || prop == "YTickLabelRotationMode" || prop == "YMinorTick") {
            impl_->syncAxesToRuler(id, 'y', prop, validated, res);
            if (prop == "YLim" || prop == "YScale"
                || (prop == "YTickMode" && asciiEqualNoCase(validated.toString(), "auto"))) {
                impl_->recomputeAutoTicksForAxis(id, 'y', res);
            }
            if (prop == "YLim")
                impl_->propagateLinkedLimits(id, false, validated, res);
            routedToRightRuler = true;
        }
    }

    keel::String prevFontUnits(res);
    keel::f64 prevFontSize = 0.0;
    const bool convertingFontUnits = (prop == "FontUnits" && hasProperty(id, "FontSize"));
    if (convertingFontUnits) {
        prevFontUnits = getProperty(id, "FontUnits", res).toString();
        prevFontSize = getProperty(id, "FontSize", res).toScalar();
    }

    if (!routedToRightRuler) {
        n->props.put(keel::String::from(prop, impl_->mr_), validated);

        // 5. Paired Mode property automation (e.g. Renderer -> RendererMode = 'manual').
        if (!spec->pairedMode.empty()) {
            n->props.put(keel::String::from(spec->pairedMode, impl_->mr_), Value::fromString("manual", res));
        }

        if (convertingFontUnits) {
            const keel::String nextUnits = validated.toString();
            if (!asciiEqualNoCase(prevFontUnits, nextUnits) && keel::is_finite(prevFontSize) && prevFontSize > 0.0) {
                const keel::f64 converted = convertFontSizeUnits(
                    prevFontSize, prevFontUnits, nextUnits, fontContainerHeightPt(id, res));
                n->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(converted, impl_->mr_));
            }
        }
        if (n->classId == ClassId::Text || n->classId == ClassId::Legend || n->classId == ClassId::ColorBar) {
            if (prop == "FontSize")
                n->fontSizeManual = true;
            else if (prop == "FontWeight")
                n->fontWeightManual = true;
            else if (prop == "FontName")
                n->fontNameManual = true;
            else if (prop == "FontAngle")
                n->fontAngleManual = true;
        }
    }

    auto setNodeFontSizePt = [&](NodeId tid, keel::f64 ptVal, bool resetManual) {
        GraphicsNode *tn = impl_->findNode(tid);
        if (!tn || !keel::is_finite(ptVal) || !(ptVal > 0.0))
            return;
        keel::f64 stored = ptVal;
        if (hasProperty(tid, "FontUnits")) {
            const keel::String u = getProperty(tid, "FontUnits", res).toString();
            stored = convertFontSizeUnits(ptVal, "points", u, fontContainerHeightPt(tid, res));
        }
        tn->props.put(keel::String::from("FontSize", impl_->mr_), Value::scalar(stored, impl_->mr_));
        if (resetManual)
            tn->fontSizeManual = false;
    };

    // 6. Class-specific synchronized property groups.
    if (n->classId == ClassId::Figure) {
        if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition") {
            n->props.put(keel::String::from("Position", impl_->mr_), validated);
            n->props.put(keel::String::from("InnerPosition", impl_->mr_), validated);
            n->props.put(keel::String::from("OuterPosition", impl_->mr_), validated);
            for (NodeId cid : n->children) {
                const GraphicsNode *cn = impl_->findNode(cid);
                if (!cn) continue;
                if (cn->classId == ClassId::Axes) {
                    impl_->recomputeAutoTicksForAxis(cid, 'x', res);
                    impl_->recomputeAutoTicksForAxis(cid, 'y', res);
                } else if (cn->classId == ClassId::TiledChartLayout) {
                    impl_->relayoutTiledLayout(cid, res);
                }
            }
        } else if (prop == "IntegerHandle") {
            const bool isOn = asciiEqualNoCase(validated.toString(), "on");
            if (!isOn) {
                n->figureNumber = 0;
            } else if (n->figureNumber == 0) {
                n->figureNumber = impl_->allocateLowestFigureNumber();
            }
        } else if (prop == "PaperType") {
            keel::f64 w = 8.5, h = 11.0;
            if (lookupPaperSizeInches(validated.toString(), w, h)) {
                const keel::String orient = getProperty(id, "PaperOrientation", res).toString();
                if (!asciiEqualNoCase(orient, "portrait"))
                    keel::swap(w, h);
                Value ps = Value::matrix(1, 2, ValueType::DOUBLE, res);
                ps.dataMut<keel::f64>()[0] = w;
                ps.dataMut<keel::f64>()[1] = h;
                n->props.put(keel::String::from("PaperSize", impl_->mr_), keel::move(ps));
            }
        } else if (prop == "PaperOrientation") {
            const Value curPs = getProperty(id, "PaperSize", res);
            if (curPs.numel() == 2) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> psv = coerce::viewDouble(curPs, scratch);
                keel::f64 w = psv[0];
                keel::f64 h = psv[1];
                const bool wantPortrait = asciiEqualNoCase(validated.toString(), "portrait");
                if ((wantPortrait && w > h) || (!wantPortrait && w < h)) {
                    Value ps = Value::matrix(1, 2, ValueType::DOUBLE, res);
                    ps.dataMut<keel::f64>()[0] = h;
                    ps.dataMut<keel::f64>()[1] = w;
                    n->props.put(keel::String::from("PaperSize", impl_->mr_), keel::move(ps));
                }
            }
        } else if (prop == "PaperSize") {
            n->props.put(keel::String::from("PaperType", impl_->mr_), Value::fromString("<custom>", res));
        }
    } else if (n->classId == ClassId::Axes && !routedToRightRuler) {
        if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition") {
            n->hasBasePos = false;
            n->autoFittedPos = false;
            n->props.put(keel::String::from("Position", impl_->mr_), validated);
            n->props.put(keel::String::from("InnerPosition", impl_->mr_), validated);
            n->props.put(keel::String::from("OuterPosition", impl_->mr_), validated);
            impl_->recomputeAutoTicksForAxis(id, 'x', res);
            impl_->recomputeAutoTicksForAxis(id, 'y', res);
        } else if (prop == "PlotBoxAspectRatio" || prop == "PlotBoxAspectRatioMode"
                   || prop == "DataAspectRatio" || prop == "DataAspectRatioMode") {
            impl_->recomputeAutoTicksForAxis(id, 'x', res);
            impl_->recomputeAutoTicksForAxis(id, 'y', res);
        } else if (prop == "FontSize" && validated.isNumeric() && validated.numel() == 1) {
            const keel::f64 fsPt = fontSizeInPoints(id, res);
            const keel::f64 tMult = getProperty(id, "TitleFontSizeMultiplier", res).toScalar();
            const keel::f64 lMult = getProperty(id, "LabelFontSizeMultiplier", res).toScalar();
            setNodeFontSizePt(n->titleId, fsPt * (tMult > 0.0 ? tMult : 1.1), true);
            setNodeFontSizePt(n->subtitleId, fsPt * (tMult > 0.0 ? tMult : 1.1), true);
            for (NodeId lid : {n->xLabelId, n->yLabelId, n->yLabelRightId, n->zLabelId})
                setNodeFontSizePt(lid, fsPt * (lMult > 0.0 ? lMult : 1.1), true);
            for (NodeId rid : {n->xAxisId, n->yAxisId, n->yAxisRightId, n->zAxisId})
                setNodeFontSizePt(rid, fsPt, false);
            bool needDecorAdj = false;
            if (GraphicsNode *lg = impl_->findNode(n->legendId); lg && !lg->fontSizeManual) {
                setNodeFontSizePt(n->legendId, 0.9 * fsPt, false);
                needDecorAdj = true;
            }
            if (GraphicsNode *cb = impl_->findNode(n->colorBarId); cb && !cb->fontSizeManual) {
                setNodeFontSizePt(n->colorBarId, 0.9 * fsPt, false);
                needDecorAdj = true;
            }
            if (needDecorAdj)
                impl_->adjustAxesPositionForDecorations(id, res);
            if (!n->children.empty())
                recomputeAxesAutoLimits(id, res);
            else {
                impl_->recomputeAutoTicksForAxis(id, 'x', res);
                impl_->recomputeAutoTicksForAxis(id, 'y', res);
            }
        } else if (prop == "TitleFontSizeMultiplier" && validated.isNumeric() && validated.numel() == 1) {
            const keel::f64 m = validated.toScalar();
            if (m > 0.0) {
                const keel::f64 fsPt = fontSizeInPoints(id, res);
                if (GraphicsNode *tn = impl_->findNode(n->titleId); tn && !tn->fontSizeManual)
                    setNodeFontSizePt(n->titleId, fsPt * m, false);
                if (GraphicsNode *sn = impl_->findNode(n->subtitleId); sn && !sn->fontSizeManual)
                    setNodeFontSizePt(n->subtitleId, fsPt * m, false);
            }
        } else if (prop == "LabelFontSizeMultiplier" && validated.isNumeric() && validated.numel() == 1) {
            const keel::f64 m = validated.toScalar();
            if (m > 0.0) {
                const keel::f64 fsPt = fontSizeInPoints(id, res);
                for (NodeId lid : {n->xLabelId, n->yLabelId, n->yLabelRightId, n->zLabelId}) {
                    if (GraphicsNode *ln = impl_->findNode(lid); ln && !ln->fontSizeManual)
                        setNodeFontSizePt(lid, fsPt * m, false);
                }
            }
        } else if (prop == "TitleFontWeight") {
            if (GraphicsNode *tn = impl_->findNode(n->titleId)) {
                tn->props.put(keel::String::from("FontWeight", impl_->mr_), validated);
                tn->fontWeightManual = false;
            }
        } else if (prop == "SubtitleFontWeight") {
            if (GraphicsNode *sn = impl_->findNode(n->subtitleId)) {
                sn->props.put(keel::String::from("FontWeight", impl_->mr_), validated);
                sn->fontWeightManual = false;
            }
        } else if (prop == "FontName" || prop == "FontAngle") {
            for (NodeId lid : {n->titleId, n->subtitleId, n->xLabelId, n->yLabelId, n->yLabelRightId, n->zLabelId,
                               n->xAxisId, n->yAxisId, n->yAxisRightId, n->zAxisId}) {
                if (GraphicsNode *ln = impl_->findNode(lid))
                    ln->props.put(keel::String::from(prop, impl_->mr_), validated);
            }
            for (NodeId did : {n->legendId, n->colorBarId}) {
                if (GraphicsNode *dn = impl_->findNode(did)) {
                    const bool isMan = (prop == "FontName") ? dn->fontNameManual : dn->fontAngleManual;
                    if (!isMan)
                        dn->props.put(keel::String::from(prop, impl_->mr_), validated);
                }
            }
            if (prop == "FontName") {
                if (!n->children.empty())
                    recomputeAxesAutoLimits(id, res);
                else {
                    impl_->recomputeAutoTicksForAxis(id, 'x', res);
                    impl_->recomputeAutoTicksForAxis(id, 'y', res);
                }
            }
        } else if (prop == "FontWeight") {
            for (NodeId lid : {n->xLabelId, n->yLabelId, n->yLabelRightId, n->zLabelId,
                               n->xAxisId, n->yAxisId, n->yAxisRightId, n->zAxisId}) {
                if (GraphicsNode *ln = impl_->findNode(lid))
                    ln->props.put(keel::String::from(prop, impl_->mr_), validated);
            }
            for (NodeId did : {n->legendId, n->colorBarId}) {
                if (GraphicsNode *dn = impl_->findNode(did); dn && !dn->fontWeightManual)
                    dn->props.put(keel::String::from(prop, impl_->mr_), validated);
            }
        } else if (prop == "CLim" && n->colorBarId != kInvalidNodeId) {
            if (GraphicsNode *cb = impl_->findNode(n->colorBarId))
                cb->props.put(keel::String::from("Limits", impl_->mr_), validated);
        } else if (prop == "CLimMode" && asciiEqualNoCase(validated.toString(), "auto")) {
            recomputeAxesAutoLimits(id, res);
        }

        if (prop == "View") {
            n->boundsValid = false;
            n->boundsCValid = false;
            n->boundsScannedCount = 0;
            if (!n->children.empty())
                recomputeAxesAutoLimits(id, res);
            impl_->recomputeAutoTicksForAxis(id, 'x', res);
            impl_->recomputeAutoTicksForAxis(id, 'y', res);
            impl_->recomputeAutoTicksForAxis(id, 'z', res);
        }
        // Sync Axes X/Y/Z properties to owned NumericRuler + auto-ticks + linked axes.
        const char axCh = (!prop.empty() && (prop[0] == 'X' || prop[0] == 'Y' || prop[0] == 'Z'))
                              ? static_cast<char>(prop[0] - 'A' + 'a') : '\0';
        if (axCh != '\0') {
            impl_->syncAxesToRuler(id, axCh, prop, validated, res);
            if (prop == "XScale" || prop == "YScale" || prop == "ZScale") {
                n->boundsValid = false;
                n->boundsCValid = false;
                n->boundsScannedCount = 0;
                recomputeAxesAutoLimits(id, res);
            }
            if (prop == "XLim" || prop == "YLim" || prop == "ZLim"
                || prop == "XScale" || prop == "YScale" || prop == "ZScale"
                || ((prop == "XTickMode" || prop == "YTickMode" || prop == "ZTickMode")
                    && asciiEqualNoCase(validated.toString(), "auto"))) {
                impl_->recomputeAutoTicksForAxis(id, axCh, res);
            }
            if (prop == "XLimitMethod" || prop == "YLimitMethod" || prop == "ZLimitMethod"
                || ((prop == "XLimMode" || prop == "YLimMode" || prop == "ZLimMode")
                    && asciiEqualNoCase(validated.toString(), "auto"))) {
                recomputeAxesAutoLimits(id, res);
            }
            if (prop == "XLim" || prop == "YLim")
                impl_->propagateLinkedLimits(id, prop == "XLim", validated, res);
        }
        if (!impl_->inTiledRelayout_ && n->parentId != kInvalidNodeId) {
            if (const GraphicsNode *pn = impl_->findNode(n->parentId);
                pn && pn->classId == ClassId::TiledChartLayout
                && (prop == "FontSize" || prop == "FontName" || prop == "FontUnits"
                    || prop == "XLim" || prop == "XTick" || prop == "XTickLabel" || prop == "XDir"
                    || prop == "YLim" || prop == "YTick" || prop == "YTickLabel"
                    || prop == "CLim" || prop == "XTickLabelRotation")) {
                impl_->relayoutTiledLayout(n->parentId, res);
            }
        }
    } else if (n->classId == ClassId::NumericRuler) {
        impl_->syncRulerToAxes(id, prop, validated, res);
    } else if (n->classId == ClassId::PolarAxes || n->classId == ClassId::TiledChartLayout) {
        if (prop == "Position" || prop == "InnerPosition" || prop == "OuterPosition") {
            n->props.put(keel::String::from("Position", impl_->mr_), validated);
            n->props.put(keel::String::from("InnerPosition", impl_->mr_), validated);
            n->props.put(keel::String::from("OuterPosition", impl_->mr_), validated);
        } else if (n->classId == ClassId::PolarAxes) {
            if (prop == "FontSize" && validated.isNumeric() && validated.numel() == 1) {
                const keel::f64 fsPt = fontSizeInPoints(id, res);
                const keel::f64 tMult = getProperty(id, "TitleFontSizeMultiplier", res).toScalar();
                setNodeFontSizePt(n->titleId, fsPt * (tMult > 0.0 ? tMult : 1.1), true);
                setNodeFontSizePt(n->subtitleId, fsPt * (tMult > 0.0 ? tMult : 1.1), true);
                setNodeFontSizePt(n->xAxisId, fsPt, false);
                setNodeFontSizePt(n->yAxisId, fsPt, false);
                if (GraphicsNode *lg = impl_->findNode(n->legendId); lg && !lg->fontSizeManual)
                    setNodeFontSizePt(n->legendId, 0.9 * fsPt, false);
            } else if (prop == "TitleFontSizeMultiplier" && validated.isNumeric() && validated.numel() == 1) {
                const keel::f64 m = validated.toScalar();
                if (m > 0.0) {
                    const keel::f64 fsPt = fontSizeInPoints(id, res);
                    if (GraphicsNode *tn = impl_->findNode(n->titleId); tn && !tn->fontSizeManual)
                        setNodeFontSizePt(n->titleId, fsPt * m, false);
                    if (GraphicsNode *sn = impl_->findNode(n->subtitleId); sn && !sn->fontSizeManual)
                        setNodeFontSizePt(n->subtitleId, fsPt * m, false);
                }
            } else if (prop == "TitleFontWeight") {
                if (GraphicsNode *tn = impl_->findNode(n->titleId)) {
                    tn->props.put(keel::String::from("FontWeight", impl_->mr_), validated);
                    tn->fontWeightManual = false;
                }
            } else if (prop == "SubtitleFontWeight") {
                if (GraphicsNode *sn = impl_->findNode(n->subtitleId)) {
                    sn->props.put(keel::String::from("FontWeight", impl_->mr_), validated);
                    sn->fontWeightManual = false;
                }
            } else if (prop == "FontName" || prop == "FontAngle") {
                for (NodeId lid : {n->titleId, n->subtitleId, n->xAxisId, n->yAxisId}) {
                    if (GraphicsNode *ln = impl_->findNode(lid))
                        ln->props.put(keel::String::from(prop, impl_->mr_), validated);
                }
                if (GraphicsNode *lg = impl_->findNode(n->legendId)) {
                    const bool isMan = (prop == "FontName") ? lg->fontNameManual : lg->fontAngleManual;
                    if (!isMan)
                        lg->props.put(keel::String::from(prop, impl_->mr_), validated);
                }
            } else if (prop == "FontWeight") {
                for (NodeId lid : {n->xAxisId, n->yAxisId}) {
                    if (GraphicsNode *ln = impl_->findNode(lid))
                        ln->props.put(keel::String::from(prop, impl_->mr_), validated);
                }
                if (GraphicsNode *lg = impl_->findNode(n->legendId); lg && !lg->fontWeightManual)
                    lg->props.put(keel::String::from(prop, impl_->mr_), validated);
            }
        } else if (n->classId == ClassId::TiledChartLayout
                   && (prop == "TileSpacing" || prop == "Padding" || prop == "GridSize")) {
            impl_->relayoutTiledLayout(id, res);
        }
    } else if (n->classId == ClassId::Legend) {
        if (prop == "String")
            n->legendAutoString = false;
        if (prop == "Location" || prop == "Visible" || prop == "String"
            || prop == "FontSize" || prop == "FontName" || prop == "FontUnits")
            impl_->adjustAxesPositionForDecorations(n->ownerAxesId, res);
    } else if (n->classId == ClassId::ColorBar) {
        if (prop == "Location" && n->xLabelId != kInvalidNodeId) {
            if (GraphicsNode *ln = impl_->findNode(n->xLabelId)) {
                keel::String loc = validated.toString();
                loc.to_ascii_lower_in_place();
                const bool horiz = (loc == "north" || loc == "south"
                                    || loc == "northoutside" || loc == "southoutside");
                ln->props.put(keel::String::from("Rotation", impl_->mr_),
                              Value::scalar(horiz ? 0.0 : 90.0, impl_->mr_));
            }
        }
        if (prop == "FontSize" && n->xLabelId != kInvalidNodeId) {
            if (GraphicsNode *ln = impl_->findNode(n->xLabelId); ln && !ln->fontSizeManual)
                ln->props.put(keel::String::from("FontSize", impl_->mr_), validated);
        } else if ((prop == "FontName" || prop == "FontWeight" || prop == "FontAngle")
                   && n->xLabelId != kInvalidNodeId) {
            if (GraphicsNode *ln = impl_->findNode(n->xLabelId)) {
                const bool isMan = (prop == "FontName") ? ln->fontNameManual
                                   : ((prop == "FontWeight") ? ln->fontWeightManual : ln->fontAngleManual);
                if (!isMan)
                    ln->props.put(keel::String::from(prop, impl_->mr_), validated);
            }
        }
        if (prop == "Location" || prop == "Visible"
            || prop == "FontSize" || prop == "FontName" || prop == "FontUnits"
            || prop == "Limits" || prop == "Ticks" || prop == "TicksMode"
            || prop == "TickLabels" || prop == "TickLabelsMode" || prop == "TickDirection")
            impl_->adjustAxesPositionForDecorations(n->ownerAxesId, res);
    } else if (n->classId == ClassId::Text) {
        if ((prop == "String" || prop == "FontSize" || prop == "FontUnits")
            && n->ownerAxesId != kInvalidNodeId) {
            if (const GraphicsNode *ow = impl_->findNode(n->ownerAxesId)) {
                if (ow->classId == ClassId::TiledChartLayout) {
                    impl_->relayoutTiledLayout(n->ownerAxesId, res);
                } else if (ow->classId == ClassId::Axes) {
                    if (ow->parentId != kInvalidNodeId) {
                        if (const GraphicsNode *tlp = impl_->findNode(ow->parentId);
                            tlp && tlp->classId == ClassId::TiledChartLayout) {
                            impl_->relayoutTiledLayout(ow->parentId, res);
                        }
                    }
                    if (prop == "String" && ow->titleId == id && ow->legendId != kInvalidNodeId)
                        impl_->adjustAxesPositionForDecorations(n->ownerAxesId, res);
                } else if (ow->classId == ClassId::ColorBar && ow->ownerAxesId != kInvalidNodeId) {
                    impl_->adjustAxesPositionForDecorations(ow->ownerAxesId, res);
                }
            }
        }
    } else if (isChartClass(n->classId)) {
        if (n->classId == ClassId::Histogram) {
            if (prop == "BinEdges") {
                n->props.put(keel::String::from("_EdgesExplicit", impl_->mr_), Value::logicalScalar(true, impl_->mr_));
                n->props.remove("_NumBinsExplicit");
                n->props.remove("_BinWidthExplicit");
                recomputeHistogramBins(id, res);
            } else if (prop == "NumBins") {
                n->props.put(keel::String::from("_NumBinsExplicit", impl_->mr_), Value::logicalScalar(true, impl_->mr_));
                n->props.remove("_EdgesExplicit");
                n->props.remove("_BinWidthExplicit");
                recomputeHistogramBins(id, res);
            } else if (prop == "BinWidth") {
                n->props.put(keel::String::from("_BinWidthExplicit", impl_->mr_), Value::logicalScalar(true, impl_->mr_));
                n->props.remove("_EdgesExplicit");
                n->props.remove("_NumBinsExplicit");
                recomputeHistogramBins(id, res);
            } else if (prop == "Data" || prop == "Normalization" || prop == "BinLimits" || prop == "BinMethod") {
                recomputeHistogramBins(id, res);
            }
        } else if (n->classId == ClassId::Bar) {
            if (prop == "XData" || prop == "YData" || prop == "BarWidth" || prop == "BarLayout")
                recomputeBarEndPoints(n->parentId, res);
        } else if (n->classId == ClassId::Patch) {
            if (prop == "XData" || prop == "YData" || prop == "ZData"
                || prop == "Vertices" || prop == "Faces") {
                syncPatchVerticesAndData(id, prop, res);
            }
        }
        const NodeId axAnc = impl_->enclosingAxesOf(n->parentId);
        if ((spec->flags & PropFlag::AffectsLimits) != 0u || prop == "Visible" || prop == "BaseValue") {
            if (GraphicsNode *par = impl_->findNode(axAnc)) {
                par->boundsValid = false;
                par->boundsCValid = false;
                par->boundsScannedCount = 0;
            }
            if (axAnc != kInvalidNodeId)
                recomputeAxesAutoLimits(axAnc, res);
        }
        if (axAnc != kInvalidNodeId
            && (prop == "DisplayName" || prop == "HandleVisibility" || prop == "Visible")) {
            impl_->refreshAutoLegendString(axAnc, res);
            impl_->adjustAxesPositionForDecorations(axAnc, res);
        }
    }

    n->version = impl_->generation_ + 1;
    impl_->emitEvent(SceneEventKind::PropertyChanged, id, kInvalidNodeId, prop);
}


} // namespace numkit::gfx
