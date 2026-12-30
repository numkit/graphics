// src/graphics/scene_core.cpp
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

namespace detail {

keel::String makeDefaultMapKey(const ClassSchema &target, const PropertySpec &spec)
{
    keel::String k;
    k.append(target.defaultPrefix);
    k.append(spec.name);
    return k;
}

Value makeHandleWithScene(keel::StringRef className, NodeId id, keel::i32 numericVal,
                          bool isHandle, keel::Allocator *mr)
{
    auto *res = mr ? mr : keel::default_allocator();
    auto st = keel::make_arc_in<ObjectState>(res, res);
    auto payload = keel::make_arc_in<GraphicsHandlePayload>(res);
    payload->handleId = id;
    payload->numericValue = numericVal;
    payload->inScene = true;
    payload->className = keel::String::from(className, res);
    st->native = keel::move(payload);
    return objects::create(className, keel::move(st), isHandle, res);
}

keel::StringRef resolveHiddenPropAlias(const GraphicsScene &scene,
                                       const GraphicsNode *n,
                                       keel::StringRef rawProp) noexcept
{
    if (!n)
        return rawProp;
    if (n->classId == ClassId::Axes) {
        if (asciiEqualNoCase(rawProp, "XTickLabels"))
            return "XTickLabel";
        if (asciiEqualNoCase(rawProp, "YTickLabels"))
            return "YTickLabel";
        if (asciiEqualNoCase(rawProp, "ZTickLabels"))
            return "ZTickLabel";
    }
    if (n->classId == ClassId::Contour && asciiEqualNoCase(rawProp, "LineColor"))
        return "EdgeColor";
    if (n->classId == ClassId::ErrorBar) {
        if (asciiEqualNoCase(rawProp, "UData"))
            return "YPositiveDelta";
        if (asciiEqualNoCase(rawProp, "LData"))
            return "YNegativeDelta";
    }
    if (n->classId == ClassId::TextBox) {
        if (asciiEqualNoCase(rawProp, "TextEdgeColor"))
            return "EdgeColor";
        if (asciiEqualNoCase(rawProp, "TextBackgroundColor"))
            return "BackgroundColor";
        if (asciiEqualNoCase(rawProp, "TextColor"))
            return "Color";
        if (asciiEqualNoCase(rawProp, "TextLineWidth"))
            return "LineWidth";
        if (asciiEqualNoCase(rawProp, "TextMargin"))
            return "Margin";
        if (asciiEqualNoCase(rawProp, "TextRotation"))
            return "Rotation";
    }
    if (n->classId == ClassId::Line || n->classId == ClassId::Scatter) {
        if (scene.classOf(n->parentId) == ClassId::PolarAxes) {
            if (asciiEqualNoCase(rawProp, "ThetaData"))
                return "XData";
            if (asciiEqualNoCase(rawProp, "RData"))
                return "YData";
        }
    }
    if (n->classId == ClassId::UiMenu) {
        if (asciiEqualNoCase(rawProp, "Label"))
            return "Text";
        if (asciiEqualNoCase(rawProp, "Callback"))
            return "MenuSelectedFcn";
    }
    if (n->classId == ClassId::UiContextMenu && asciiEqualNoCase(rawProp, "Callback"))
        return "ContextMenuOpeningFcn";
    if ((n->classId == ClassId::UiPushTool || n->classId == ClassId::UiToggleTool)
        && asciiEqualNoCase(rawProp, "CData")) {
        return "Icon";
    }
    return rawProp;
}

bool isLegacyNoOpProp(ClassId cls, keel::StringRef rawProp) noexcept
{
    if (asciiEqualNoCase(rawProp, "EraseMode")) {
        return cls == ClassId::Image || cls == ClassId::Line || cls == ClassId::Patch
            || cls == ClassId::Surface || cls == ClassId::Text || cls == ClassId::Scatter
            || cls == ClassId::Bar || cls == ClassId::Stair || cls == ClassId::Area
            || cls == ClassId::Stem || cls == ClassId::Quiver || cls == ClassId::Contour
            || cls == ClassId::ErrorBar;
    }
    if (cls == ClassId::TextBox) {
        return asciiEqualNoCase(rawProp, "HeadStyle") || asciiEqualNoCase(rawProp, "HeadWidth")
            || asciiEqualNoCase(rawProp, "HeadLength") || asciiEqualNoCase(rawProp, "Head1Style")
            || asciiEqualNoCase(rawProp, "Head2Style") || asciiEqualNoCase(rawProp, "Head1Width")
            || asciiEqualNoCase(rawProp, "Head2Width") || asciiEqualNoCase(rawProp, "Head1Length")
            || asciiEqualNoCase(rawProp, "Head2Length") || asciiEqualNoCase(rawProp, "X")
            || asciiEqualNoCase(rawProp, "Y");
    }
    return false;
}

} // namespace detail

GraphicsScene::GraphicsScene(keel::Allocator *mr)
    : impl_(keel::make_unique<Impl>(*this, mr))
{
    GraphicsNode root;
    root.id = kRootNodeId;
    root.classId = ClassId::Root;
    root.parentId = kInvalidNodeId;
    root.version = 1;
    impl_->nodes_.put(kRootNodeId, keel::move(root));
}

GraphicsScene::~GraphicsScene() = default;

keel::Allocator *GraphicsScene::allocator() const noexcept
{
    return impl_->mr_;
}

bool GraphicsScene::hasNode(NodeId id) const noexcept
{
    return impl_->findNode(id) != nullptr;
}

NodeId GraphicsScene::parentOf(NodeId id) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    return n ? n->parentId : kInvalidNodeId;
}

keel::ArrayRef<NodeId> GraphicsScene::childIds(NodeId id) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    return n ? n->children.as_ref() : keel::ArrayRef<NodeId>{};
}

keel::i32 GraphicsScene::figureNumber(NodeId figId) const noexcept
{
    const GraphicsNode *n = impl_->findNode(figId);
    return n ? n->figureNumber : 0;
}

keel::u64 GraphicsScene::nodeVersion(NodeId id) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    return n ? n->version : 0;
}

NodeId GraphicsScene::decorationId(NodeId ownerId, DecorationSlot slot) const noexcept
{
    const GraphicsNode *n = impl_->findNode(ownerId);
    if (!n)
        return kInvalidNodeId;
    NodeId subId = kInvalidNodeId;
    switch (slot) {
    case DecorationSlot::Title:       subId = n->titleId; break;
    case DecorationSlot::Subtitle:    subId = n->subtitleId; break;
    case DecorationSlot::XLabel:      subId = n->xLabelId; break;
    case DecorationSlot::YLabel:      subId = n->yLabelId; break;
    case DecorationSlot::YLabelRight: subId = n->yLabelRightId; break;
    case DecorationSlot::ZLabel:      subId = n->zLabelId; break;
    case DecorationSlot::Legend:      subId = n->legendId; break;
    case DecorationSlot::ColorBar:    subId = n->colorBarId; break;
    }
    return (subId != kInvalidNodeId && impl_->findNode(subId) != nullptr) ? subId : kInvalidNodeId;
}

NodeId GraphicsScene::setSuperTitle(NodeId ownerId, keel::StringRef text, keel::Allocator *mr)
{
    auto *res = mr ? mr : impl_->mr_;
    GraphicsNode *ownerNode = impl_->findNode(ownerId);
    if (!ownerNode)
        return kInvalidNodeId;
    NodeId textId = ownerNode->titleId;
    if (textId == kInvalidNodeId || impl_->findNode(textId) == nullptr) {
        textId = createText(ownerId, 0.5, 0.96, 0.0, text);
        if (GraphicsNode *refreshed = impl_->findNode(ownerId))
            refreshed->titleId = textId;
        if (GraphicsNode *tn = impl_->findNode(textId)) {
            tn->props.put(keel::String::from("HandleVisibility", res), Value::fromString("off", res));
            tn->props.put(keel::String::from("FontSize", res), Value::scalar(14.0, res));
            tn->props.put(keel::String::from("FontWeight", res), Value::fromString("normal", res));
        }
    } else {
        setProperty(textId, "String", Value::fromString(text, res), res);
    }
    return textId;
}

NodeId GraphicsScene::rulerId(NodeId axId, char axisChar) const noexcept
{
    const GraphicsNode *ax = impl_->findNode(axId);
    if (!ax)
        return kInvalidNodeId;
    NodeId subId = kInvalidNodeId;
    if (axisChar == 'x')      subId = ax->xAxisId;
    else if (axisChar == 'y') subId = ax->yAxisId;
    else if (axisChar == 'Y') subId = ax->yAxisRightId;
    else if (axisChar == 'z') subId = ax->zAxisId;
    return (subId != kInvalidNodeId && impl_->findNode(subId) != nullptr) ? subId : kInvalidNodeId;
}

char GraphicsScene::rulerAxisOf(NodeId id) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    return n ? n->rulerAxis : '\0';
}

NodeId GraphicsScene::ownerAxesOf(NodeId id) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    return n ? n->ownerAxesId : kInvalidNodeId;
}

SubplotSlot GraphicsScene::subplotSlotOf(NodeId id) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return {};
    return SubplotSlot{n->subplotRows, n->subplotCols, n->subplotIdx};
}

void GraphicsScene::setSubplotSlot(NodeId id, SubplotSlot slot) noexcept
{
    GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return;
    n->subplotRows = slot.rows;
    n->subplotCols = slot.cols;
    n->subplotIdx = slot.index;
}

bool GraphicsScene::isFontSizeManual(NodeId id) const noexcept
{
    const GraphicsNode *n = impl_->findNode(id);
    return n ? n->fontSizeManual : false;
}

void GraphicsScene::setFontSizeManual(NodeId id, bool manual) noexcept
{
    if (GraphicsNode *n = impl_->findNode(id))
        n->fontSizeManual = manual;
}

AxesBoundsFlags GraphicsScene::axesBoundsFlags(NodeId axId) const noexcept
{
    const GraphicsNode *ax = impl_->findNode(axId);
    if (!ax)
        return {};
    return AxesBoundsFlags{ax->boundsHasImage, ax->boundsHasNonImage,
                           ax->boundsAnyX,     ax->boundsAnyY,
                           ax->boundsAnyZ,     ax->boundsAnyC,
                           ax->boundsXMin,     ax->boundsXMax,
                           ax->boundsYMin,     ax->boundsYMax,
                           ax->boundsZMin,     ax->boundsZMax};
}

AnimatedLineView GraphicsScene::animatedLinePointsView(NodeId alId) const noexcept
{
    const GraphicsNode *n = impl_->findNode(alId);
    if (!n)
        return {};
    return AnimatedLineView{n->animX.as_ref(), n->animY.as_ref(), n->animZ.as_ref(), n->animHasZ};
}


NodeId GraphicsScene::currentFigureId() const noexcept
{
    return impl_->currentFigureId_;
}

GraphicsNode *GraphicsScene::Impl::findNode(NodeId id) noexcept
{
    if (id <= kPlaceholderNodeId)
        return nullptr;
    GraphicsNode *n = nodes_.get(id);
    if (!n || n->deleted)
        return nullptr;
    return n;
}

const GraphicsNode *GraphicsScene::Impl::findNode(NodeId id) const noexcept
{
    if (id <= kPlaceholderNodeId)
        return nullptr;
    const GraphicsNode *n = nodes_.get(id);
    if (!n || n->deleted)
        return nullptr;
    return n;
}

bool GraphicsScene::isValidNode(NodeId id) const noexcept
{
    if (id == kPlaceholderNodeId)
        return true; // GraphicsPlaceholder is valid (isvalid==true, isgraphics==false)
    return impl_->findNode(id) != nullptr;
}

ClassId GraphicsScene::classOf(NodeId id) const noexcept
{
    if (id == kPlaceholderNodeId)
        return ClassId::Placeholder;
    const GraphicsNode *n = impl_->findNode(id);
    return n ? n->classId : ClassId::Placeholder;
}


NodeId GraphicsScene::Impl::allocateNode(ClassId cls, NodeId parentId)
{
    const NodeId id = nextId_++;
    GraphicsNode node;
    node.id = id;
    node.classId = cls;
    node.parentId = parentId;
    node.version = generation_ + 1;
    if (const GraphicsNode *pn = findNode(parentId);
        pn && pn->classId == ClassId::Axes && pn->yyRightActive) {
        node.rulerAxis = 'Y';
    }

    // Snapshot any active ancestor defaults for this class at creation time
    // (matches reference engine: removing a default later does not retroactively
    // alter already-created objects).
    const ClassSchema &schema = schemaFor(cls);
    const keel::StringRef pref(schema.defaultPrefix);
    if (!pref.empty() && parentId != kInvalidNodeId) {
        NodeId cur = parentId;
        while (cur != kInvalidNodeId) {
            const GraphicsNode *anc = findNode(cur);
            if (!anc)
                break;
            for (const auto &kv : anc->defaults) {
                const keel::StringRef kref = kv.key.as_ref();
                if (kref.size() > pref.size() && asciiStartsWithNoCase(kref, pref)) {
                    const keel::StringRef pName = kref.substr(pref.size());
                    if (const PropertySpec *sp = schema.findExact(pName)) {
                        if (!node.props.contains(sp->name))
                            node.props.put(keel::String::from(sp->name, mr_), kv.value);
                    }
                }
            }
            cur = anc->parentId;
        }
    }

    nodes_.put(id, keel::move(node));
    if (parentId != kInvalidNodeId)
        attachChildFront(parentId, id);
    emitEvent(SceneEventKind::NodeCreated, id, parentId);
    return id;
}

void GraphicsScene::Impl::attachChildFront(NodeId parentId, NodeId childId)
{
    GraphicsNode *p = findNode(parentId);
    if (!p)
        return;
    // Stored in creation order (oldest-first) for O(1) append;
    // visibleChildren()/allChildren() yield newest-first order.
    p->children.push_back(childId);
    p->version = generation_ + 1;
}

void GraphicsScene::Impl::detachChild(NodeId parentId, NodeId childId)
{
    GraphicsNode *p = findNode(parentId);
    if (!p)
        return;
    for (keel::usize i = 0; i < p->children.size(); ++i) {
        if (p->children[i] == childId) {
            p->children.erase(i);
            p->boundsValid = false;
            p->boundsCValid = false;
            p->boundsScannedCount = 0;
            p->version = generation_ + 1;
            return;
        }
    }
}

void GraphicsScene::Impl::promoteChildToFront(NodeId parentId, NodeId childId)
{
    GraphicsNode *p = findNode(parentId);
    if (!p)
        return;
    const keel::usize n = p->children.size();
    for (keel::usize i = 0; i < n; ++i) {
        if (p->children[i] == childId) {
            if (i + 1 == n)
                return;
            for (keel::usize j = i; j + 1 < n; ++j)
                p->children[j] = p->children[j + 1];
            p->children[n - 1] = childId;
            p->version = generation_ + 1;
            return;
        }
    }
}

keel::i32 GraphicsScene::Impl::allocateLowestFigureNumber() const noexcept
{
    const GraphicsNode *root = findNode(kRootNodeId);
    if (!root)
        return 1;
    keel::i32 cand = 1;
    for (;;) {
        bool used = false;
        for (NodeId cid : root->children) {
            const GraphicsNode *fn = findNode(cid);
            if (fn && fn->classId == ClassId::Figure && fn->figureNumber == cand) {
                used = true;
                break;
            }
        }
        if (!used)
            return cand;
        ++cand;
    }
}

NodeId GraphicsScene::findFigureByNumber(keel::i32 number) const noexcept
{
    if (number <= 0)
        return kInvalidNodeId;
    const GraphicsNode *root = impl_->findNode(kRootNodeId);
    if (!root)
        return kInvalidNodeId;
    for (NodeId cid : root->children) {
        const GraphicsNode *fn = impl_->findNode(cid);
        if (fn && fn->classId == ClassId::Figure && fn->figureNumber == number)
            return cid;
    }
    return kInvalidNodeId;
}

NodeId GraphicsScene::createOrActivateFigure(keel::i32 requestedNumber, bool *createdOut)
{
    if (requestedNumber < 0) {
        throw Error("figure: figure number must be a positive integer",
                    0, 0, "figure", "", "numkit:graphics:InvalidFigureNumber");
    }
    if (requestedNumber > 0) {
        const NodeId existing = findFigureByNumber(requestedNumber);
        if (existing != kInvalidNodeId) {
            if (createdOut) *createdOut = false;
            setCurrentFigure(existing);
            return existing;
        }
    }
    const keel::i32 figNum = (requestedNumber > 0) ? requestedNumber : impl_->allocateLowestFigureNumber();
    const NodeId figId = impl_->allocateNode(ClassId::Figure, kRootNodeId);
    // Create owned GraphicsTheme node (not a visible child of Figure).
    const NodeId themeId = impl_->allocateNode(ClassId::Theme, kInvalidNodeId);
    if (GraphicsNode *fn = impl_->findNode(figId)) {
        fn->figureNumber = figNum;
        fn->themeId = themeId;
        // Apply inherited IntegerHandle default if user changed defaultFigureIntegerHandle.
        const PropertySpec *ihSpec = schemaFor(ClassId::Figure).findExact("IntegerHandle");
        if (ihSpec) {
            Value ihVal = impl_->resolveDefault(kRootNodeId, ClassId::Figure, *ihSpec, impl_->mr_);
            if (ihVal.isText() && asciiEqualNoCase(ihVal.toString(), "off") && requestedNumber == 0)
                fn->figureNumber = 0;
        }
    }
    if (createdOut) *createdOut = true;
    setCurrentFigure(figId);
    return figId;
}

NodeId GraphicsScene::createFigure()
{
    return createOrActivateFigure(0, nullptr);
}

NodeId GraphicsScene::ensureCurrentFigure()
{
    if (impl_->findNode(impl_->currentFigureId_) != nullptr)
        return impl_->currentFigureId_;
    const NodeId fid = createFigure();
    raiseFigure(fid);
    return fid;
}

void GraphicsScene::raiseFigure(NodeId figId, bool forceShowWindow)
{
    GraphicsNode *fn = impl_->findNode(figId);
    if (!fn || fn->classId != ClassId::Figure)
        return;
    const Value vis = getProperty(figId, "Visible", impl_->mr_);
    if (vis.isText() && asciiEqualNoCase(vis.toString(), "off"))
        return;
    ++impl_->figureRaiseSerial_;
    impl_->lastRaisedFigureId_ = figId;
    impl_->lastRaiseForcedShow_ = forceShowWindow;
    impl_->emitEvent(SceneEventKind::CurrentChanged, kRootNodeId, figId, "RaiseFigure");
}

keel::u64 GraphicsScene::figureRaiseSerial() const noexcept
{
    return impl_->figureRaiseSerial_;
}

NodeId GraphicsScene::lastRaisedFigureId() const noexcept
{
    return (impl_->findNode(impl_->lastRaisedFigureId_) != nullptr)
               ? impl_->lastRaisedFigureId_
               : kInvalidNodeId;
}

bool GraphicsScene::lastRaisedForceShow() const noexcept
{
    return (impl_->findNode(impl_->lastRaisedFigureId_) != nullptr)
               ? impl_->lastRaiseForcedShow_
               : false;
}

void GraphicsScene::setCurrentFigure(NodeId figId)
{
    if (figId == kInvalidNodeId) {
        if (impl_->currentFigureId_ != kInvalidNodeId) {
            impl_->currentFigureId_ = kInvalidNodeId;
            impl_->emitEvent(SceneEventKind::CurrentChanged, kRootNodeId, kInvalidNodeId, "CurrentFigure");
        }
        return;
    }
    GraphicsNode *fn = impl_->findNode(figId);
    if (!fn || fn->classId != ClassId::Figure) {
        throw Error("CurrentFigure must be a valid Figure handle.",
                    0, 0, "set", "", "numkit:graphics:InvalidFigureHandle");
    }
    impl_->promoteChildToFront(kRootNodeId, figId);
    if (impl_->currentFigureId_ != figId) {
        impl_->currentFigureId_ = figId;
        impl_->emitEvent(SceneEventKind::CurrentChanged, kRootNodeId, figId, "CurrentFigure");
    }
}

void GraphicsScene::Impl::updateCurrentFigureAfterRemoval()
{
    if (findNode(currentFigureId_) != nullptr)
        return;
    const GraphicsNode *root = findNode(kRootNodeId);
    NodeId nextFig = kInvalidNodeId;
    if (root) {
        for (keel::usize i = root->children.size(); i > 0; --i) {
            const NodeId cid = root->children[i - 1];
            const GraphicsNode *fn = findNode(cid);
            if (fn && fn->classId == ClassId::Figure && owner.isHandleVisible(cid)) {
                nextFig = cid;
                break;
            }
        }
    }
    currentFigureId_ = nextFig;
    emitEvent(SceneEventKind::CurrentChanged, kRootNodeId, nextFig, "CurrentFigure");
}


Value GraphicsScene::makeEmptyPlaceholder(keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    keel::Array<keel::Arc<ObjectState>> emptyStates(res);
    return objects::createArray(detail::kPlaceholderClass, Dims(keel::usize(0), keel::usize(0)),
                              keel::move(emptyStates), /*isHandle=*/true, res);
}

Value GraphicsScene::makeHandleValue(NodeId id, keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    if (id == kInvalidNodeId)
        return makeEmptyPlaceholder(res);
    if (id == kPlaceholderNodeId)
        return detail::makeHandleWithScene(detail::kPlaceholderClass, kPlaceholderNodeId, 0, true, res);
    const GraphicsNode *n = impl_->findNode(id);
    if (!n) {
        // Deleted handle preserves class name if known, or GraphicsPlaceholder.
        const GraphicsNode *dead = impl_->nodes_.get(id);
        const keel::StringRef cls = dead ? detail::effectiveNodeClassName(*dead) : detail::kPlaceholderClass;
        return detail::makeHandleWithScene(cls, id, 0, true, res);
    }
    const keel::StringRef clsName = detail::effectiveNodeClassName(*n);
    const keel::i32 numVal = (n->classId == ClassId::Figure) ? n->figureNumber : 0;
    return detail::makeHandleWithScene(clsName, id, numVal, true, res);
}

Value GraphicsScene::makeHandleColumn(keel::ArrayRef<NodeId> ids, keel::Allocator *mr) const
{
    auto *res = mr ? mr : impl_->mr_;
    if (ids.empty())
        return makeEmptyPlaceholder(res);
    if (ids.size() == 1)
        return makeHandleValue(ids[0], res);

    // Determine common class name (homogeneous if all match, else matlab.graphics.Graphics).
    keel::StringRef commonCls;
    for (NodeId id : ids) {
        const GraphicsNode *n = impl_->findNode(id);
        const keel::StringRef c = n ? detail::effectiveNodeClassName(*n) : detail::kPlaceholderClass;
        if (commonCls.empty())
            commonCls = c;
        else if (commonCls != c)
            commonCls = "matlab.graphics.Graphics";
    }

    keel::Array<keel::Arc<ObjectState>> states(res);
    states.reserve(ids.size());
    for (NodeId id : ids) {
        const GraphicsNode *n = impl_->findNode(id);
        const keel::StringRef cls = n ? detail::effectiveNodeClassName(*n) : detail::kPlaceholderClass;
        auto payload = keel::make_arc_in<GraphicsHandlePayload>(res);
        payload->handleId = id;
        payload->numericValue = (n && n->classId == ClassId::Figure) ? n->figureNumber : 0;
        payload->inScene = true;
        payload->className = keel::String::from(cls, res);
        auto st = keel::make_arc_in<ObjectState>(res, res);
        st->native = keel::move(payload);
        states.push_back(keel::move(st));
    }
    return objects::createArray(!commonCls.empty() ? commonCls : detail::kPlaceholderClass,
                              Dims(ids.size(), 1), keel::move(states),
                              /*isHandle=*/true, res);
}


} // namespace numkit::gfx
