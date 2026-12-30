// src/graphics/scene_tree_ops.cpp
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

NodeId GraphicsScene::Impl::enclosingAxesOf(NodeId id) const noexcept
{
    NodeId cur = id;
    keel::i32 guard = 0;
    while (cur != kInvalidNodeId && guard++ < 64) {
        const GraphicsNode *n = findNode(cur);
        if (!n)
            return kInvalidNodeId;
        if (n->classId == ClassId::Axes || n->classId == ClassId::PolarAxes)
            return cur;
        cur = n->parentId;
    }
    return kInvalidNodeId;
}

void GraphicsScene::setNodeDeleteHook(NodeDeleteHookFn hook)
{
    impl_->deleteHook_ = keel::move(hook);
}

void GraphicsScene::deleteNode(NodeId id, bool force)
{
    keel::unused(force);
    if (id == kPlaceholderNodeId)
        return;
    if (id == kRootNodeId) {
        throw Error("Root object cannot be deleted.",
                    0, 0, "delete", "", "numkit:graphics:CannotDeleteRoot");
    }
    GraphicsNode *n = impl_->findNode(id);
    if (!n || n->beingDeleted)
        return; // already deleted or mid-teardown — idempotent
    n->beingDeleted = true;

    if (impl_->deleteHook_) {
        if (const Value *df = n->props.get("DeleteFcn");
            df && !df->isEmpty() && !(df->isText() && df->toString().empty())) {
            Value cb = *df;
            impl_->deleteHook_(id, cb);
            n = impl_->findNode(id);
            if (!n || n->deleted)
                return;
        }
    }

    // Delete all children first (copy ids because recursive delete mutates n->children).
    keel::Array<NodeId> childCopy = n->children.clone(impl_->mr_);
    for (NodeId cid : childCopy)
        deleteNode(cid, force);

    const NodeId ownedSub[] = {
        n->themeId, n->layoutOptsId, n->xAxisId, n->yAxisId, n->yAxisRightId, n->zAxisId,
        n->titleId, n->subtitleId, n->xLabelId, n->yLabelId, n->yLabelRightId, n->zLabelId
    };
    const NodeId attachedLegend = n->legendId;
    const NodeId attachedColorBar = n->colorBarId;
    const NodeId ownerAxesId = n->ownerAxesId;
    const NodeId parentId = n->parentId;
    const NodeId enclosingAxId = impl_->enclosingAxesOf(parentId);
    const NodeId figId = containingFigure(id);
    const ClassId cls = n->classId;

    if (parentId != kInvalidNodeId) {
        impl_->detachChild(parentId, id);
        detail::onUiChildDetached(*this, parentId, id, impl_->mr_);
    }

    // Re-fetch after recursion in case HashMap rehashed (no insertions here, safe).
    if (GraphicsNode *self = impl_->nodes_.get(id)) {
        self->deleted = true;
        self->children.clear();
        self->props.clear();
        self->defaults.clear();
        self->version = impl_->generation_ + 1;
    }

    for (NodeId subId : ownedSub) {
        if (subId != kInvalidNodeId) {
            if (GraphicsNode *sn = impl_->nodes_.get(subId)) {
                sn->deleted = true;
                sn->props.clear();
            }
        }
    }

    if (cls == ClassId::Axes || cls == ClassId::PolarAxes) {
        if (attachedLegend != kInvalidNodeId && impl_->findNode(attachedLegend) != nullptr)
            deleteNode(attachedLegend, force);
        if (attachedColorBar != kInvalidNodeId && impl_->findNode(attachedColorBar) != nullptr)
            deleteNode(attachedColorBar, force);
        for (auto &grp : impl_->linkGroups_) {
            for (keel::usize i = grp.axes.size(); i > 0; --i) {
                if (grp.axes[i - 1] == id)
                    grp.axes.erase(i - 1);
            }
        }
    }
    if (cls == ClassId::Legend && ownerAxesId != kInvalidNodeId) {
        if (GraphicsNode *ow = impl_->findNode(ownerAxesId)) {
            if (ow->legendId == id) ow->legendId = kInvalidNodeId;
        }
        impl_->adjustAxesPositionForDecorations(ownerAxesId, impl_->mr_);
    }
    if (cls == ClassId::ColorBar && ownerAxesId != kInvalidNodeId) {
        if (GraphicsNode *ow = impl_->findNode(ownerAxesId)) {
            if (ow->colorBarId == id) ow->colorBarId = kInvalidNodeId;
        }
        impl_->adjustAxesPositionForDecorations(ownerAxesId, impl_->mr_);
    }

    impl_->emitEvent(SceneEventKind::NodeDeleted, id, parentId);
    if (cls == ClassId::Figure && impl_->currentFigureId_ == id) {
        impl_->currentFigureId_ = kInvalidNodeId;
        impl_->updateCurrentFigureAfterRemoval();
    } else if ((cls == ClassId::Axes || cls == ClassId::PolarAxes) && figId != kInvalidNodeId) {
        if (GraphicsNode *fn = impl_->findNode(figId); fn && fn->currentAxesId == id) {
            fn->currentAxesId = kInvalidNodeId;
            impl_->updateCurrentAxesAfterRemoval(figId);
        }
    } else if (isChartClass(cls) && enclosingAxId != kInvalidNodeId) {
        if (GraphicsNode *axN = impl_->findNode(enclosingAxId)) {
            axN->boundsValid = false;
            axN->boundsCValid = false;
            axN->boundsScannedCount = 0;
        }
        recomputeAxesAutoLimits(enclosingAxId, impl_->mr_);
        impl_->refreshAutoLegendString(enclosingAxId, impl_->mr_);
        impl_->adjustAxesPositionForDecorations(enclosingAxId, impl_->mr_);
    }
}

void GraphicsScene::clearFigure(NodeId figId, bool resetProps)
{
    GraphicsNode *fn = impl_->findNode(figId);
    if (!fn || fn->classId != ClassId::Figure)
        return;
    keel::Array<NodeId> childCopy = fn->children.clone(impl_->mr_);
    for (NodeId cid : childCopy)
        deleteNode(cid, /*force=*/true);
    if (GraphicsNode *f2 = impl_->findNode(figId)) {
        f2->currentAxesId = kInvalidNodeId;
        f2->currentObjectId = kInvalidNodeId;
    }
    if (resetProps)
        resetNode(figId);
}

void GraphicsScene::closeFigure(NodeId figId, bool force)
{
    GraphicsNode *fn = impl_->findNode(figId);
    if (!fn || fn->classId != ClassId::Figure)
        return;
    deleteNode(figId, force);
}

void GraphicsScene::closeAllFigures(bool includeHidden, bool force)
{
    const GraphicsNode *root = impl_->findNode(kRootNodeId);
    if (!root)
        return;
    keel::Array<NodeId> figs = root->children.clone(impl_->mr_);
    for (NodeId fid : figs) {
        const GraphicsNode *fn = impl_->findNode(fid);
        if (!fn || fn->classId != ClassId::Figure)
            continue;
        if (!includeHidden && !force && !isHandleVisible(fid))
            continue;
        deleteNode(fid, force);
    }
}

void GraphicsScene::resetNode(NodeId id)
{
    GraphicsNode *n = impl_->findNode(id);
    if (!n) {
        throw Error("Invalid or deleted object.", 0, 0, "reset", "", "numkit:graphics:InvalidHandle");
    }
    const ClassSchema &schema = schemaFor(n->classId);
    keel::Array<keel::String> toErase(impl_->mr_);
    for (const auto &kv : n->props) {
        const PropertySpec *spec = schema.findExact(kv.key);
        if (!spec || !spec->preserveOnReset())
            toErase.push_back(kv.key.clone(impl_->mr_));
    }
    for (const auto &k : toErase)
        n->props.remove(k);
    n->defaults.clear();
    if (n->classId == ClassId::Figure && n->themeId != kInvalidNodeId) {
        if (GraphicsNode *tn = impl_->findNode(n->themeId))
            tn->props.clear();
    }
    n->version = impl_->generation_ + 1;
    impl_->emitEvent(SceneEventKind::PropertyChanged, id, kInvalidNodeId, "*");
}

void GraphicsScene::reparentNode(NodeId id, NodeId newParentId)
{
    GraphicsNode *n = impl_->findNode(id);
    if (!n)
        throw Error("Invalid or deleted object.", 0, 0, "set", "", "numkit:graphics:InvalidHandle");
    if (n->classId == ClassId::Root)
        throw Error("Cannot change Parent of Root object.", 0, 0, "set", "", "numkit:graphics:InvalidParent");
    if (n->classId == ClassId::Figure && newParentId != kRootNodeId)
        throw Error("Parent of a Figure must be the Root object.", 0, 0, "set", "", "numkit:graphics:InvalidParent");
    const GraphicsNode *newP = impl_->findNode(newParentId);
    if (!newP)
        throw Error("Invalid or deleted Parent object.", 0, 0, "set", "", "numkit:graphics:InvalidParent");
    {
        NodeId anc = newParentId;
        keel::i32 guard = 0;
        while (anc != kInvalidNodeId && guard++ < 128) {
            if (anc == id)
                throw Error("Object cannot be an ancestor of itself.", 0, 0, "set", "", "numkit:graphics:InvalidParent");
            const GraphicsNode *an = impl_->findNode(anc);
            anc = an ? an->parentId : kInvalidNodeId;
        }
    }
    if ((n->classId == ClassId::Text || n->classId == ClassId::ConstantLine || isChartClass(n->classId))
        && newP->classId != ClassId::Axes && newP->classId != ClassId::PolarAxes
        && newP->classId != ClassId::Group && newP->classId != ClassId::HgTransform) {
        throw Error("Parent of chart primitive must be an Axes, PolarAxes, Group, or Transform.",
                    0, 0, "set", "", "numkit:graphics:InvalidParent");
    }
    if (n->classId == ClassId::TextBox && newP->classId != ClassId::Figure) {
        throw Error("Parent of TextBox annotation must be a Figure.", 0, 0, "set", "", "numkit:graphics:InvalidParent");
    }
    detail::validateUiParentForClass(*this, n->classId, newP, "set");
    if (n->parentId == newParentId)
        return;
    const NodeId oldParent = n->parentId;
    const NodeId oldAx = impl_->enclosingAxesOf(oldParent);
    if (oldParent != kInvalidNodeId) {
        impl_->detachChild(oldParent, id);
        detail::onUiChildDetached(*this, oldParent, id, impl_->mr_);
    }
    if (GraphicsNode *selfNow = impl_->findNode(id))
        selfNow->parentId = newParentId;
    impl_->attachChildFront(newParentId, id);
    detail::onUiChildAttached(*this, newParentId, id, impl_->mr_);
    if (GraphicsNode *selfAfter = impl_->findNode(id))
        selfAfter->version = impl_->generation_ + 1;
    const NodeId newAx = impl_->enclosingAxesOf(newParentId);
    if (oldAx != kInvalidNodeId) {
        if (GraphicsNode *oa = impl_->findNode(oldAx)) {
            oa->boundsValid = false; oa->boundsCValid = false; oa->boundsScannedCount = 0;
        }
        recomputeAxesAutoLimits(oldAx, impl_->mr_);
    }
    if (newAx != kInvalidNodeId && newAx != oldAx) {
        if (GraphicsNode *na = impl_->findNode(newAx)) {
            na->boundsValid = false; na->boundsCValid = false; na->boundsScannedCount = 0;
        }
        recomputeAxesAutoLimits(newAx, impl_->mr_);
    }
    impl_->emitEvent(SceneEventKind::Reparented, id, newParentId);
}

NodeId GraphicsScene::copyNode(NodeId id, NodeId newParentId)
{
    const GraphicsNode *src = impl_->findNode(id);
    if (!src)
        throw Error("Invalid or deleted object.", 0, 0, "copyobj", "", "numkit:graphics:InvalidHandle");
    if (src->classId == ClassId::Root)
        throw Error("Cannot copy Root object.", 0, 0, "copyobj", "", "numkit:graphics:InvalidCopy");
    if (impl_->findNode(newParentId) == nullptr)
        throw Error("Invalid or deleted parent object.", 0, 0, "copyobj", "", "numkit:graphics:InvalidParent");

    NodeId dstId = kInvalidNodeId;
    if (src->classId == ClassId::Figure) {
        if (newParentId != kRootNodeId)
            throw Error("Figure copy must have Root as its parent.", 0, 0, "copyobj", "", "numkit:graphics:InvalidParent");
        dstId = createFigure();
    } else {
        dstId = impl_->allocateNode(src->classId, newParentId);
    }

    // Re-fetch pointers because allocateNode/createFigure may rehash `nodes_`.
    const GraphicsNode *srcNow = impl_->findNode(id);
    GraphicsNode *dst = impl_->findNode(dstId);
    if (!srcNow || !dst)
        return dstId;

    for (const auto &kv : srcNow->props)
        dst->props.put(kv.key.clone(impl_->mr_), kv.value);
    for (const auto &kv : srcNow->defaults)
        dst->defaults.put(kv.key.clone(impl_->mr_), kv.value);
    if (srcNow->classId == ClassId::Figure && srcNow->themeId != kInvalidNodeId && dst->themeId != kInvalidNodeId) {
        const GraphicsNode *srcTheme = impl_->findNode(srcNow->themeId);
        GraphicsNode *dstTheme = impl_->findNode(dst->themeId);
        if (srcTheme && dstTheme) {
            for (const auto &kv : srcTheme->props)
                dstTheme->props.put(kv.key.clone(impl_->mr_), kv.value);
        }
    }

    // Copy children in creation order so O(1) append preserves original Children order.
    keel::Array<NodeId> srcChildren = srcNow->children.clone(impl_->mr_);
    for (keel::usize i = 0; i < srcChildren.size(); ++i)
        copyNode(srcChildren[i], dstId);

    return dstId;
}

bool GraphicsScene::showHiddenHandles() const noexcept
{
    const GraphicsNode *root = impl_->findNode(kRootNodeId);
    if (!root)
        return false;
    if (const Value *v = root->props.get("ShowHiddenHandles")) {
        if (v->isText())
            return asciiEqualNoCase(v->toString(), "on");
    }
    return false;
}

bool GraphicsScene::isHandleVisible(NodeId id) const noexcept
{
    if (showHiddenHandles())
        return true;
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return false;
    if (const Value *v = n->props.get("HandleVisibility")) {
        if (v->isText())
            return asciiEqualNoCase(v->toString(), "on");
    }
    // Check inherited defaultHandleVisibility on ancestors.
    const ClassSchema &schema = schemaFor(n->classId);
    if (schema.defaultPrefix[0] != '\0') {
        keel::String key;
        key.append(schema.defaultPrefix);
        key.append("HandleVisibility");
        NodeId cur = n->parentId;
        while (cur != kInvalidNodeId) {
            const GraphicsNode *anc = impl_->findNode(cur);
            if (!anc) break;
            if (const Value *dv = anc->defaults.get(key)) {
                if (dv->isText())
                    return asciiEqualNoCase(dv->toString(), "on");
            }
            cur = anc->parentId;
        }
    }
    return true;
}

keel::Array<NodeId> GraphicsScene::visibleChildren(NodeId id, keel::Allocator *alloc) const
{
    auto *a = alloc ? alloc : impl_->mr_;
    keel::Array<NodeId> out(a);
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return out;
    const bool filterYySide = (n->classId == ClassId::Axes && n->yAxisRightId != kInvalidNodeId);
    const char activeSide = n->yyRightActive ? 'Y' : '\0';
    out.reserve(n->children.size());
    for (keel::usize i = n->children.size(); i > 0; --i) {
        const NodeId cid = n->children[i - 1];
        const GraphicsNode *cn = impl_->findNode(cid);
        if (!cn || !isHandleVisible(cid))
            continue;
        if (filterYySide && cn->rulerAxis != activeSide)
            continue;
        out.push_back(cid);
    }
    return out;
}

keel::Array<NodeId> GraphicsScene::allChildren(NodeId id, keel::Allocator *alloc) const
{
    auto *a = alloc ? alloc : impl_->mr_;
    keel::Array<NodeId> out(a);
    const GraphicsNode *n = impl_->findNode(id);
    if (!n)
        return out;
    out.reserve(n->children.size());
    for (keel::usize i = n->children.size(); i > 0; --i) {
        const NodeId cid = n->children[i - 1];
        if (impl_->findNode(cid) != nullptr)
            out.push_back(cid);
    }
    return out;
}

NodeId GraphicsScene::ancestor(NodeId id, keel::ArrayRef<keel::String> types, bool toplevel) const
{
    NodeId cur = id;
    NodeId match = kInvalidNodeId;
    while (cur != kInvalidNodeId) {
        const GraphicsNode *n = impl_->findNode(cur);
        if (!n)
            break;
        const ClassSchema &s = schemaFor(n->classId);
        const keel::StringRef effCls = detail::effectiveNodeClassName(*n);
        bool hit = false;
        for (const auto &t : types) {
            if (asciiEqualNoCase(s.typeName, t) || asciiEqualNoCase(s.className, t) || asciiEqualNoCase(effCls, t)) {
                hit = true;
                break;
            }
        }
        if (hit) {
            match = cur;
            if (!toplevel)
                return match;
        }
        cur = n->parentId;
    }
    return match;
}

} // namespace numkit::gfx
