// src/graphics/scene_property_get.cpp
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

bool GraphicsScene::Impl::parseDefaultKey(keel::StringRef raw,
                                    bool &isFactoryOut,
                                    ClassId &targetClassOut,
                                    const PropertySpec *&specOut,
                                    keel::String &canonKeyOut) const noexcept
{
    keel::StringRef tail;
    if (asciiStartsWithNoCase(raw, "default")) {
        isFactoryOut = false;
        tail = raw.substr(7);
    } else if (asciiStartsWithNoCase(raw, "factory")) {
        isFactoryOut = true;
        tail = raw.substr(7);
    } else {
        return false;
    }

    // Match longest class prefix first (e.g. "TiledChartLayout" before "Text", "PolarAxes" before "Axes").
    static constexpr ClassId kDefaultTargets[] = {
        ClassId::TiledChartLayout,
        ClassId::NumericRuler,
        ClassId::ConstantLine,
        ClassId::AnimatedLine,
        ClassId::PolarAxes,
        ClassId::Histogram,
        ClassId::ColorBar,
        ClassId::ErrorBar,
        ClassId::Scatter,
        ClassId::Surface,
        ClassId::Contour,
        ClassId::TextBox,
        ClassId::Figure,
        ClassId::Legend,
        ClassId::Quiver,
        ClassId::Theme,
        ClassId::Patch,
        ClassId::Stair,
        ClassId::Image,
        ClassId::Axes,
        ClassId::Root,
        ClassId::Text,
        ClassId::Line,
        ClassId::Stem,
        ClassId::Area,
        ClassId::Bar,
    };
    for (ClassId cid : kDefaultTargets) {
        const ClassSchema &s = schemaFor(cid);
        const keel::StringRef pref(s.defaultPrefix);
        if (pref.empty() || tail.size() <= pref.size())
            continue;
        if (asciiStartsWithNoCase(tail, pref)) {
            const keel::StringRef propPart = tail.substr(pref.size());
            const PropertySpec *spec = s.findProperty(propPart);
            if (spec) {
                targetClassOut = cid;
                specOut = spec;
                canonKeyOut = detail::makeDefaultMapKey(s, *spec);
                return true;
            }
        }
    }
    return false;
}

Value GraphicsScene::Impl::resolveDefault(NodeId startNode, ClassId targetClass,
                                    const PropertySpec &spec, keel::Allocator *mr) const
{
    const ClassSchema &targetSchema = schemaFor(targetClass);
    const keel::String key = detail::makeDefaultMapKey(targetSchema, spec);
    NodeId cur = startNode;
    while (cur != kInvalidNodeId) {
        const GraphicsNode *n = findNode(cur);
        if (!n)
            break;
        if (const Value *dv = n->defaults.get(key))
            return *dv;
        cur = n->parentId;
    }
    return factoryDefaultValue(targetClass, spec.name, mr ? mr : mr_);
}

bool GraphicsScene::hasProperty(NodeId id, keel::StringRef rawProp) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return false;
    // Polar Line/Scatter exposes ThetaData/RData instead of XData/YData (matches reference engine).
    if (n->classId == ClassId::Line || n->classId == ClassId::Scatter) {
        const GraphicsNode *par = impl_->findNode(n->parentId);
        if (par && par->classId == ClassId::PolarAxes
            && (asciiEqualNoCase(rawProp, "XData") || asciiEqualNoCase(rawProp, "YData"))) {
            return false;
        }
    }
    const keel::StringRef eff = detail::resolveHiddenPropAlias(*this, n, rawProp);
    return schemaFor(n->classId).findExactNoCase(eff) != nullptr;
}

keel::f64 GraphicsScene::fontContainerHeightPt(NodeId id, keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return 315.0;
    keel::f64 figH = 420.0;
    const NodeId figId = containingFigure(id);
    if (figId != kInvalidNodeId) {
        const Value fp = getProperty(figId, "Position", res);
        if (fp.isNumeric() && fp.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::f64 h = coerce::viewDouble(fp, scratch)[3];
            if (h > 0.0)
                figH = h;
        }
    }
    NodeId axId = kInvalidNodeId;
    if (n->classId == ClassId::Axes || n->classId == ClassId::PolarAxes) {
        axId = id;
    } else if (n->ownerAxesId != kInvalidNodeId) {
        if (const GraphicsNode *ow = impl_->findNode(n->ownerAxesId);
            ow && (ow->classId == ClassId::Axes || ow->classId == ClassId::PolarAxes)) {
            axId = n->ownerAxesId;
        }
    } else if (n->parentId != kInvalidNodeId) {
        if (const GraphicsNode *par = impl_->findNode(n->parentId);
            par && (par->classId == ClassId::Axes || par->classId == ClassId::PolarAxes)) {
            axId = n->parentId;
        }
    }
    if (axId != kInvalidNodeId) {
        keel::f64 posH = 0.815;
        const Value ap = getProperty(axId, "Position", res);
        if (ap.isNumeric() && ap.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::f64 h = coerce::viewDouble(ap, scratch)[3];
            if (h > 0.0)
                posH = h;
        }
        const keel::f64 axHeightPx = keel::max(1.0, keel::ceil(figH * posH));
        return axHeightPx * (72.0 / 96.0);
    }
    return keel::max(1.0, figH) * (72.0 / 96.0);
}

keel::f64 GraphicsScene::convertFontSizeUnits(keel::f64 val, keel::StringRef fromUnits,
                                              keel::StringRef toUnits, keel::f64 containerHeightPt) noexcept
{
    if (!keel::is_finite(val) || asciiEqualNoCase(fromUnits, toUnits))
        return val;
    const keel::f64 hPt = containerHeightPt > 0.0 ? containerHeightPt : 315.0;
    keel::f64 pt = val;
    if (asciiEqualNoCase(fromUnits, "pixels"))           pt = val * (72.0 / 96.0);
    else if (asciiEqualNoCase(fromUnits, "inches"))      pt = val * 72.0;
    else if (asciiEqualNoCase(fromUnits, "centimeters")) pt = val * (72.0 / 2.54);
    else if (asciiEqualNoCase(fromUnits, "normalized"))  pt = val * hPt;

    if (asciiEqualNoCase(toUnits, "pixels"))             return pt * (96.0 / 72.0);
    if (asciiEqualNoCase(toUnits, "inches"))             return pt / 72.0;
    if (asciiEqualNoCase(toUnits, "centimeters"))        return pt * (2.54 / 72.0);
    if (asciiEqualNoCase(toUnits, "normalized"))         return pt / hPt;
    return pt;
}

keel::f64 GraphicsScene::fontSizeInPoints(NodeId id, keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    if (!hasProperty(id, "FontSize"))
        return 10.0;
    const keel::f64 raw = getProperty(id, "FontSize", res).toScalar();
    if (!keel::is_finite(raw) || !(raw > 0.0))
        return 10.0;
    if (!hasProperty(id, "FontUnits"))
        return raw;
    const keel::String units = getProperty(id, "FontUnits", res).toString();
    return convertFontSizeUnits(raw, units, "points", fontContainerHeightPt(id, res));
}


Value GraphicsScene::getProperty(NodeId id, keel::StringRef rawProp, keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        throw Error("Invalid or deleted object.", 0, 0, "get", "", "numkit:graphics:InvalidHandle");

    // 1. Check `default<Class><Prop>` / `factory<Class><Prop>` query.
    bool isFactory = false;
    ClassId targetCls = ClassId::Placeholder;
    const PropertySpec *defSpec = nullptr;
    keel::String canonKey;
    if (impl_->parseDefaultKey(rawProp, isFactory, targetCls, defSpec, canonKey)) {
        if (isFactory)
            return factoryDefaultValue(targetCls, defSpec->name, res);
        return impl_->resolveDefault(id, targetCls, *defSpec, res);
    }
    // Transitional default queries for Phase 2-3 classes (e.g. defaultAxesFontSize) on Root/Figure.
    if ((n->classId == ClassId::Root || n->classId == ClassId::Figure)
        && (asciiStartsWithNoCase(rawProp, "default") || asciiStartsWithNoCase(rawProp, "factory"))) {
        if (const Value *dv = n->defaults.get(rawProp))
            return *dv;
        keel::String low = keel::String::from(rawProp, res);
        low.to_ascii_lower_in_place();
        if (low.find("fontsize") != keel::kInvalidIndex)   return Value::scalar(10.0, res);
        if (low.find("fontweight") != keel::kInvalidIndex) return Value::fromString("normal", res);
        if (low.find("fontangle") != keel::kInvalidIndex)  return Value::fromString("normal", res);
        if (low.find("fontname") != keel::kInvalidIndex)   return Value::fromString("Helvetica", res);
        if (low.find("linewidth") != keel::kInvalidIndex)  return Value::scalar(0.5, res);
    }

    const ClassSchema &schema = schemaFor(n->classId);
    const keel::StringRef effProp = detail::resolveHiddenPropAlias(*this, n, rawProp);
    const PropertySpec *spec = schema.findProperty(effProp);
    if (!spec) {
        if (detail::isLegacyNoOpProp(n->classId, rawProp)) {
            if (const Value *stored = n->props.get(rawProp))
                return *stored;
            if (asciiEqualNoCase(rawProp, "EraseMode"))
                return Value::fromString("normal", res);
            return Value::fromString("", res);
        }
        auto msg = keel::format("Unrecognized property '{}' for class '{}'.", rawProp, schema.className);
        throw Error(msg.c_str(), 0, 0, "get", "", "numkit:graphics:UnrecognizedProperty");
    }

    const keel::StringRef prop(spec->name);

    // 2. Dynamic / structural properties.
    if (prop == "Type")
        return Value::fromString(schema.typeName, res);
    if (prop == "BeingDeleted")
        return Value::fromString(n->beingDeleted ? "on" : "off", res);
    if (prop == "Parent")
        return makeHandleValue(n->parentId, res);
    if (prop == "Children") {
        auto vis = visibleChildren(id, res);
        return makeHandleColumn(vis.as_ref(), res);
    }
    {
        Value uiDyn;
        if (detail::tryGetUiDynamicProperty(*this, *n, prop, uiDyn, res))
            return uiDyn;
    }

    if (n->classId == ClassId::Root) {
        if (prop == "CurrentFigure")
            return makeHandleValue(impl_->currentFigureId_, res);
        if (prop == "CallbackObject")
            return makeEmptyPlaceholder(res);
    }

    if (n->classId == ClassId::Figure) {
        if (prop == "Number") {
            if (n->figureNumber > 0)
                return Value::scalar(keel::as<keel::f64>(n->figureNumber), res);
            return Value::matrix(0, 0, ValueType::DOUBLE, res);
        }
        if (prop == "CurrentAxes")
            return makeHandleValue(n->currentAxesId, res);
        if (prop == "CurrentObject")
            return makeHandleValue(n->currentObjectId, res);
        if (prop == "ContextMenu")
            return makeEmptyPlaceholder(res);
        if (prop == "Theme")
            return makeHandleValue(n->themeId, res);
    }

    if (n->classId == ClassId::Theme) {
        if (prop == "Name") {
            const Value *style = n->props.get("BaseColorStyle");
            const bool isDark = style && style->isText()
                                && asciiEqualNoCase(style->toString(), "dark");
            return Value::fromString(isDark ? "Dark Theme" : "Light Theme", res);
        }
    }

    if (n->classId == ClassId::Axes) {
        if (prop == "XAxis") return makeHandleValue(n->xAxisId, res);
        if (prop == "YAxis") {
            if (n->yAxisRightId != kInvalidNodeId) {
                const NodeId pairIds[2] = {n->yAxisId, n->yAxisRightId};
                return makeHandleColumn(keel::ArrayRef<NodeId>(pairIds, 2), res);
            }
            return makeHandleValue(n->yAxisId, res);
        }
        if (prop == "ZAxis") return makeHandleValue(n->zAxisId, res);
        if (prop == "Title") return makeHandleValue(n->titleId, res);
        if (prop == "Subtitle") return makeHandleValue(n->subtitleId, res);
        if (prop == "XLabel") return makeHandleValue(n->xLabelId, res);
        if (prop == "YLabel") {
            const NodeId yid = (n->yyRightActive && n->yLabelRightId != kInvalidNodeId)
                                   ? n->yLabelRightId : n->yLabelId;
            return makeHandleValue(yid, res);
        }
        if (prop == "ZLabel") return makeHandleValue(n->zLabelId, res);
        if (prop == "Legend") return makeHandleValue(n->legendId, res);
        if (prop == "TightInset") return impl_->computeAxesTightInsetNormalized(id, res);
        if (prop == "ContextMenu") return makeEmptyPlaceholder(res);

        // When yyaxis right is active, Y-axis scalar properties read from right ruler.
        if (n->yyRightActive && n->yAxisRightId != kInvalidNodeId) {
            keel::StringRef rProp;
            if (prop == "YLim") rProp = "Limits";
            else if (prop == "YLimMode") rProp = "LimitsMode";
            else if (prop == "YScale") rProp = "Scale";
            else if (prop == "YDir") rProp = "Direction";
            else if (prop == "YColor") rProp = "Color";
            else if (prop == "YTick") rProp = "TickValues";
            else if (prop == "YTickMode") rProp = "TickValuesMode";
            else if (prop == "YTickLabel") rProp = "TickLabels";
            else if (prop == "YTickLabelMode") rProp = "TickLabelsMode";
            else if (prop == "YTickLabelRotation") rProp = "TickLabelRotation";
            else if (prop == "YTickLabelRotationMode") rProp = "TickLabelRotationMode";
            else if (prop == "YMinorTick") rProp = "MinorTick";
            if (!rProp.empty())
                return getProperty(n->yAxisRightId, rProp, res);
        }
    }

    if (n->classId == ClassId::PolarAxes) {
        if (prop == "ThetaAxis") return makeHandleValue(n->xAxisId, res);
        if (prop == "RAxis") return makeHandleValue(n->yAxisId, res);
        if (prop == "Title") return makeHandleValue(n->titleId, res);
        if (prop == "Subtitle") return makeHandleValue(n->subtitleId, res);
        if (prop == "Legend") return makeHandleValue(n->legendId, res);
        if (prop == "TightInset") return impl_->computeAxesTightInsetNormalized(id, res);
        if (prop == "ContextMenu") return makeEmptyPlaceholder(res);
    }

    if (n->classId == ClassId::TiledChartLayout) {
        if (prop == "Title") return makeHandleValue(n->titleId, res);
        if (prop == "Subtitle") return makeHandleValue(n->subtitleId, res);
        if (prop == "XLabel") return makeHandleValue(n->xLabelId, res);
        if (prop == "YLabel") return makeHandleValue(n->yLabelId, res);
        if (prop == "ContextMenu") return makeEmptyPlaceholder(res);
    }

    if (n->classId == ClassId::NumericRuler) {
        if (prop == "Label") return makeHandleValue(n->xLabelId, res);
        if (prop == "Parent") return makeHandleValue(n->ownerAxesId, res);
    }

    if (n->classId == ClassId::Legend) {
        if (prop == "Title") return makeHandleValue(n->titleId, res);
        if (prop == "ContextMenu") return makeEmptyPlaceholder(res);
    }

    if (n->classId == ClassId::ColorBar) {
        if (prop == "Label") return makeHandleValue(n->xLabelId, res);
        if (prop == "ContextMenu") return makeEmptyPlaceholder(res);
    }

    if (n->classId == ClassId::Text || n->classId == ClassId::ConstantLine
        || n->classId == ClassId::TextBox || isChartClass(n->classId)) {
        if (prop == "ContextMenu" || prop == "BaseLine")
            return makeEmptyPlaceholder(res);
    }

    // 3. Explicit override on node -> inherited default -> factory default.
    if (const Value *hit = n->props.get(prop))
        return *hit;
    return impl_->resolveDefault(n->parentId, n->classId, *spec, res);
}


const Value *GraphicsScene::peekDefaultProperty(NodeId id, keel::StringRef rawProp) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return nullptr;
    bool isFactory = false;
    ClassId targetCls = ClassId::Placeholder;
    const PropertySpec *defSpec = nullptr;
    keel::String canonKey;
    if (!impl_->parseDefaultKey(rawProp, isFactory, targetCls, defSpec, canonKey) || isFactory)
        return nullptr;
    return n->defaults.get(canonKey);
}

Value GraphicsScene::getAllPropertiesStruct(NodeId id, keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        throw Error("Invalid or deleted object.", 0, 0, "get", "", "numkit:graphics:InvalidHandle");
    const ClassSchema &schema = schemaFor(n->classId);
    Value st = structs::create(res);
    for (keel::usize i = 0; i < schema.propCount; ++i) {
        if (schema.props[i].isHidden())
            continue;
        structs::setField(st, 0, schema.props[i].name, getProperty(id, schema.props[i].name, res));
    }
    return st;
}

Value GraphicsScene::getSettableSpec(NodeId id, keel::StringRef rawProp, bool hasProp,
                                     keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        throw Error("Invalid or deleted object.", 0, 0, "set", "", "numkit:graphics:InvalidHandle");
    const ClassSchema &schema = schemaFor(n->classId);

    auto choicesToCell = [&](const PropertySpec &sp) -> Value {
        if (sp.kind == PropKind::OnOff) {
            Value c = cells::create(2, 1, res);
            cells::atMut(c, 0) = Value::fromString("on", res);
            cells::atMut(c, 1) = Value::fromString("off", res);
            return c;
        }
        if (sp.enumCount > 0 && sp.enumChoices != nullptr) {
            Value c = cells::create(sp.enumCount, 1, res);
            for (keel::usize i = 0; i < sp.enumCount; ++i)
                cells::atMut(c, i) = Value::fromString(sp.enumChoices[i], res);
            return c;
        }
        return cells::create(0, 1, res);
    };

    if (hasProp) {
        const PropertySpec *spec = schema.findProperty(rawProp);
        if (!spec) {
            auto msg = keel::format("Unrecognized property '{}' for class '{}'.", rawProp, schema.className);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:UnrecognizedProperty");
        }
        return choicesToCell(*spec);
    }

    Value st = structs::create(res);
    for (keel::usize i = 0; i < schema.propCount; ++i) {
        const auto &sp = schema.props[i];
        if (sp.isReadOnly() || sp.isHidden())
            continue;
        structs::setField(st, 0, sp.name, choicesToCell(sp));
    }
    return st;
}


} // namespace numkit::gfx
