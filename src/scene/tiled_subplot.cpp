// src/graphics/scene_tiled_subplot.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_internal.hpp"
#include "scene/layout_measure.hpp"
#include <numkit/value/error.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/struct_ops.hpp>
#include <numkit/value/coercions.hpp>
#include "common/layout_metrics.hpp"

namespace numkit::gfx {

NodeId GraphicsScene::createTiledLayout(NodeId figId, keel::i32 rows, keel::i32 cols)
{
    const NodeId fid = (figId != kInvalidNodeId) ? figId : ensureCurrentFigure();
    detail::validateUiParentForClass(*this, ClassId::TiledChartLayout, impl_->findNode(fid), "tiledlayout");
    if (classOf(fid) == ClassId::Figure)
        clearFigure(fid, false);
    const NodeId tlId = impl_->allocateNode(ClassId::TiledChartLayout, fid);
    detail::onUiChildAttached(*this, fid, tlId, impl_->mr_);
    const NodeId tId  = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
    const NodeId sId  = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
    const NodeId xlId = impl_->allocateNode(ClassId::Text, kInvalidNodeId);
    const NodeId ylId = impl_->allocateNode(ClassId::Text, kInvalidNodeId);

    for (NodeId lid : {tId, sId, xlId, ylId}) {
        if (GraphicsNode *ln = impl_->findNode(lid)) {
            ln->ownerAxesId = tlId;
            ln->parentId = tlId;
        }
    }
    if (GraphicsNode *tl = impl_->findNode(tlId)) {
        tl->titleId = tId;
        tl->subtitleId = sId;
        tl->xLabelId = xlId;
        tl->yLabelId = ylId;
        tl->nextTileIdx = 1;
        Value gs = Value::matrix(1, 2, ValueType::DOUBLE, impl_->mr_);
        gs.dataMut<keel::f64>()[0] = keel::as<keel::f64>(keel::max<keel::i32>(rows, 1));
        gs.dataMut<keel::f64>()[1] = keel::as<keel::f64>(keel::max<keel::i32>(cols, 1));
        tl->props.put(keel::String::from("GridSize", impl_->mr_), keel::move(gs));
    }
    return tlId;
}

NodeId GraphicsScene::nextTile(NodeId tlId, keel::i32 tileNum, keel::i32 rowSpan, keel::i32 colSpan)
{
    GraphicsNode *tl = impl_->findNode(tlId);
    if (!tl || tl->classId != ClassId::TiledChartLayout) {
        throw Error("nexttile: requires a valid TiledChartLayout.",
                    0, 0, "nexttile", "", "numkit:graphics:InvalidTiledLayout");
    }
    const keel::i32 chosen = (tileNum > 0) ? tileNum : tl->nextTileIdx;
    tl->nextTileIdx = chosen + 1;

    const Value gs = getProperty(tlId, "GridSize", impl_->mr_);
    keel::ArenaTemp scratch = keel::get_scratch(impl_->mr_);
    const keel::i32 cols = keel::max<keel::i32>(1, keel::as<keel::i32>(coerce::viewDouble(gs, scratch)[1]));
    const keel::i32 r0 = (chosen - 1) / cols;
    const keel::i32 c0 = (chosen - 1) % cols;

    const NodeId axId = createAxes(tlId);
    if (GraphicsNode *ax = impl_->findNode(axId)) {
        ax->tileRow = r0;
        ax->tileCol = c0;
        ax->tileRowSpan = keel::max<keel::i32>(1, rowSpan);
        ax->tileColSpan = keel::max<keel::i32>(1, colSpan);
        Value lo = structs::create(impl_->mr_);
        structs::setField(lo, 0, "Tile", Value::scalar(keel::as<keel::f64>(chosen), impl_->mr_));
        Value sp = Value::matrix(1, 2, ValueType::DOUBLE, impl_->mr_);
        sp.dataMut<keel::f64>()[0] = keel::as<keel::f64>(ax->tileRowSpan);
        sp.dataMut<keel::f64>()[1] = keel::as<keel::f64>(ax->tileColSpan);
        structs::setField(lo, 0, "TileSpan", keel::move(sp));
        ax->props.put(keel::String::from("Layout", impl_->mr_), keel::move(lo));
    }
    impl_->relayoutTiledLayout(tlId, impl_->mr_);
    return axId;
}

void GraphicsScene::Impl::relayoutTiledLayout(NodeId tlId, keel::Allocator *mr)
{
    if (inTiledRelayout_)
        return;
    auto *res = mr ? mr : mr_;
    const GraphicsNode *tl = findNode(tlId);
    if (!tl || tl->classId != ClassId::TiledChartLayout)
        return;

    struct RelayoutGuard {
        bool &flag;
        explicit RelayoutGuard(bool &f) noexcept : flag(f) { flag = true; }
        ~RelayoutGuard() noexcept { flag = false; }
    } guard(inTiledRelayout_);

    const Value gs = owner.getProperty(tlId, "GridSize", res);
    keel::i32 rows = 1;
    keel::i32 cols = 1;
    if (gs.isNumeric() && gs.numel() >= 1) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> gsv = coerce::viewDouble(gs, scratch);
        rows = keel::max<keel::i32>(1, keel::as<keel::i32>(gsv[0]));
        if (gsv.size() >= 2)
            cols = keel::max<keel::i32>(1, keel::as<keel::i32>(gsv[1]));
    }

    keel::f64 figW = 560.0, figH = 420.0;
    detail::figureSizePx(owner, tlId, figW, figH, res);

    const keel::String padStr = owner.getProperty(tlId, "Padding", res).toString();
    const keel::String spcStr = owner.getProperty(tlId, "TileSpacing", res).toString();

    keel::f64 tlTitlePx = 0.0;
    if (detail::hasNonEmptyTextNode(owner, tl->titleId, res)) {
        const GraphicsNode *tn = findNode(tl->titleId);
        const bool hasCustomFs = tn && tn->props.get("FontSize") != nullptr;
        const keel::f64 tPt = hasCustomFs ? owner.fontSizeInPoints(tl->titleId, res)
                                          : layout::kTiledTitleDefaultPt;
        tlTitlePx += 7.0 + tPt * layout::kPtToPx;
    }
    if (detail::hasNonEmptyTextNode(owner, tl->subtitleId, res))
        tlTitlePx += 6.0 + owner.fontSizeInPoints(tl->subtitleId, res) * layout::kPtToPx;
    const keel::f64 tlXLabelPx = detail::hasNonEmptyTextNode(owner, tl->xLabelId, res)
                                     ? (6.0 + owner.fontSizeInPoints(tl->xLabelId, res) * layout::kPtToPx)
                                     : 0.0;
    const keel::f64 tlYLabelPx = detail::hasNonEmptyTextNode(owner, tl->yLabelId, res)
                                     ? (6.0 + owner.fontSizeInPoints(tl->yLabelId, res) * layout::kPtToPx)
                                     : 0.0;

    keel::Array<NodeId> tiles(res);
    for (NodeId cid : tl->children)
        tiles.push_back(cid);
    keel::Array<layout::AxesDecorationMetrics> tileMetrics(tiles.size(), layout::AxesDecorationMetrics{}, res);

    keel::Array<keel::f64> colMaxL(keel::as<keel::usize>(cols), 0.0, res);
    keel::Array<keel::f64> colMaxR(keel::as<keel::usize>(cols), 0.0, res);
    keel::Array<keel::f64> rowMaxT(keel::as<keel::usize>(rows), 0.0, res);
    keel::Array<keel::f64> rowMaxB(keel::as<keel::usize>(rows), 0.0, res);
    keel::Array<bool> colHasTile(keel::as<keel::usize>(cols), false, res);
    keel::Array<bool> rowHasTile(keel::as<keel::usize>(rows), false, res);

    const keel::f64 estTileW = keel::max(80.0, (figW - 120.0) / keel::as<keel::f64>(cols));
    const keel::f64 estTileH = keel::max(80.0, (figH - 120.0) / keel::as<keel::f64>(rows));

    // Stage 1: Measure per-tile decorative insets and aggregate per column/row.
    for (keel::usize ti = 0; ti < tiles.size(); ++ti) {
        const GraphicsNode *ax = findNode(tiles[ti]);
        if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
            continue;
        const keel::i32 r0 = keel::clamp<keel::i32>(ax->tileRow, 0, rows - 1);
        const keel::i32 c0 = keel::clamp<keel::i32>(ax->tileCol, 0, cols - 1);
        const keel::i32 rSpan = keel::clamp<keel::i32>(ax->tileRowSpan, 1, rows - r0);
        const keel::i32 cSpan = keel::clamp<keel::i32>(ax->tileColSpan, 1, cols - c0);

        tileMetrics[ti] = detail::measureAxesDecorations(
            owner, tiles[ti],
            estTileW * keel::as<keel::f64>(cSpan),
            estTileH * keel::as<keel::f64>(rSpan), res);

        const keel::usize cStart = keel::as<keel::usize>(c0);
        const keel::usize cEnd = keel::as<keel::usize>(c0 + cSpan - 1);
        const keel::usize rStart = keel::as<keel::usize>(r0);
        const keel::usize rEnd = keel::as<keel::usize>(r0 + rSpan - 1);
        colMaxL[cStart] = keel::max(colMaxL[cStart], tileMetrics[ti].totalInsetPx.left);
        colMaxR[cEnd] = keel::max(colMaxR[cEnd], tileMetrics[ti].totalInsetPx.right);
        rowMaxT[rStart] = keel::max(rowMaxT[rStart], tileMetrics[ti].totalInsetPx.top);
        rowMaxB[rEnd] = keel::max(rowMaxB[rEnd], tileMetrics[ti].totalInsetPx.bottom);
        for (keel::usize c = cStart; c <= cEnd; ++c) colHasTile[c] = true;
        for (keel::usize r = rStart; r <= rEnd; ++r) rowHasTile[r] = true;
    }

    // Baseline tick insets for unfilled grid slots keep partial nexttile() stable.
    for (keel::usize c = 0; c < keel::as<keel::usize>(cols); ++c) {
        if (!colHasTile[c])
            colMaxL[c] = 24.4;
    }
    for (keel::usize r = 0; r < keel::as<keel::usize>(rows); ++r) {
        if (!rowHasTile[r]) {
            rowMaxB[r] = 17.1;
            rowMaxT[r] = 6.7;
        }
    }

    // Stage 2: Solve grid geometry from outer margins and inter-tile gap insets.
    const layout::InsetsPx outer{
        colMaxL[0] + tlYLabelPx,
        rowMaxB[keel::as<keel::usize>(rows - 1)] + tlXLabelPx,
        colMaxR[keel::as<keel::usize>(cols - 1)],
        rowMaxT[0] + tlTitlePx,
    };
    keel::f64 maxColGapInset = 0.0;
    for (keel::usize c = 0; c + 1 < keel::as<keel::usize>(cols); ++c)
        maxColGapInset = keel::max(maxColGapInset, colMaxR[c] + colMaxL[c + 1]);
    keel::f64 maxRowGapInset = 0.0;
    for (keel::usize r = 0; r + 1 < keel::as<keel::usize>(rows); ++r)
        maxRowGapInset = keel::max(maxRowGapInset, rowMaxB[r] + rowMaxT[r + 1]);

    const detail::TiledGridGeometry grid = detail::solveTiledGridGeometry(
        figW, figH, rows, cols, padStr, spcStr, outer, maxColGapInset, maxRowGapInset);

    if (GraphicsNode *tlMut = findNode(tlId)) {
        tlMut->props.put(keel::String::from("InnerPosition", mr_),
                         detail::makeVec4Local(grid.left, grid.bottom, grid.totalW, grid.totalH, mr_));
    }

    // Stage 3: Apply normalized tile positions, OuterPosition, ColorBar.Position, and ticks.
    for (keel::usize ti = 0; ti < tiles.size(); ++ti) {
        const NodeId axId = tiles[ti];
        GraphicsNode *ax = findNode(axId);
        if (!ax || (ax->classId != ClassId::Axes && ax->classId != ClassId::PolarAxes))
            continue;
        const keel::i32 r0 = keel::clamp<keel::i32>(ax->tileRow, 0, rows - 1);
        const keel::i32 c0 = keel::clamp<keel::i32>(ax->tileCol, 0, cols - 1);
        const keel::i32 rSpan = keel::clamp<keel::i32>(ax->tileRowSpan, 1, rows - r0);
        const keel::i32 cSpan = keel::clamp<keel::i32>(ax->tileColSpan, 1, cols - c0);

        const keel::f64 x = grid.left + keel::as<keel::f64>(c0) * (grid.tileW + grid.gapX);
        const keel::f64 w = keel::max(0.02, keel::as<keel::f64>(cSpan) * grid.tileW
                                                + keel::as<keel::f64>(cSpan - 1) * grid.gapX);
        const keel::f64 h = keel::max(0.02, keel::as<keel::f64>(rSpan) * grid.tileH
                                                + keel::as<keel::f64>(rSpan - 1) * grid.gapY);
        const keel::f64 y = keel::max(0.01, grid.top - keel::as<keel::f64>(r0 + rSpan) * grid.tileH
                                                - keel::as<keel::f64>(r0 + rSpan - 1) * grid.gapY);

        const Value pos = detail::makeVec4Local(x, y, w, h, mr_);
        const layout::InsetsPx &tin = tileMetrics[ti].tightInsetPx;
        const keel::f64 ox = keel::max(0.0, x - tin.left / figW);
        const keel::f64 oy = keel::max(0.0, y - tin.bottom / figH);
        const keel::f64 ow = keel::min(1.0 - ox, (x + w + tin.right / figW) - ox);
        const keel::f64 oh = keel::min(1.0 - oy, (y + h + tin.top / figH) - oy);
        const Value outerPos = detail::makeVec4Local(ox, oy, keel::max(w, ow), keel::max(h, oh), mr_);

        ax->hasBasePos = false;
        ax->autoFittedPos = false;
        ax->props.put(keel::String::from("Position", mr_), pos);
        ax->props.put(keel::String::from("InnerPosition", mr_), pos);
        ax->props.put(keel::String::from("OuterPosition", mr_), outerPos);

        detail::syncColorBarPosition(owner, axId, x, y, w, h,
                             tileMetrics[ti].eastColorBarGapPx, figW, figH, res, mr_);

        if (ax->classId == ClassId::Axes) {
            if (!ax->children.empty())
                owner.recomputeAxesAutoLimits(axId, res);
            else {
                recomputeAutoTicksForAxis(axId, 'x', res);
                recomputeAutoTicksForAxis(axId, 'y', res);
            }
        }
    }
}

NodeId GraphicsScene::createOrActivateSubplot(NodeId figId, keel::i32 m, keel::i32 n, keel::ArrayRef<keel::i32> pList)
{
    if (m < 1 || n < 1 || pList.empty()) {
        throw Error("subplot: index out of range for m-by-n grid.",
                    0, 0, "subplot", "", "numkit:graphics:InvalidSubplot");
    }
    keel::i32 rowMin = m, rowMax = -1, colMin = n, colMax = -1;
    for (keel::i32 p : pList) {
        if (p < 1 || p > m * n) {
            throw Error("subplot: index out of range for m-by-n grid.",
                        0, 0, "subplot", "", "numkit:graphics:InvalidSubplot");
        }
        const keel::i32 r = (p - 1) / n;
        const keel::i32 c = (p - 1) % n;
        rowMin = keel::min(rowMin, r);
        rowMax = keel::max(rowMax, r);
        colMin = keel::min(colMin, c);
        colMax = keel::max(colMax, c);
    }

    // Reference default axes geometry & subplot inset ratios:
    // def_pos = [0.13, 0.11, 0.775, 0.815], inset = [0.20, 0.18, 0.04, 0.10]
    constexpr keel::f64 kDefLeft = 0.13;
    constexpr keel::f64 kDefBottom = 0.11;
    constexpr keel::f64 kDefW = 0.775;
    constexpr keel::f64 kDefH = 0.815;
    constexpr keel::f64 kXInset = 0.24; // 0.20 + 0.04
    constexpr keel::f64 kYInset = 0.28; // 0.18 + 0.10
    const keel::f64 colStep = kDefW / (keel::as<keel::f64>(n) - kXInset);
    const keel::f64 tileW = colStep * (1.0 - kXInset);
    const keel::f64 rowStep = kDefH / (keel::as<keel::f64>(m) - kYInset);
    const keel::f64 tileH = rowStep * (1.0 - kYInset);
    const keel::f64 left = kDefLeft + keel::as<keel::f64>(colMin) * colStep;
    const keel::f64 right = kDefLeft + keel::as<keel::f64>(colMax) * colStep + tileW;
    const keel::f64 bottom = kDefBottom + keel::as<keel::f64>(m - 1 - rowMax) * rowStep;
    const keel::f64 top = kDefBottom + keel::as<keel::f64>(m - 1 - rowMin) * rowStep + tileH;
    const keel::f64 width = right - left;
    const keel::f64 height = top - bottom;

    const NodeId fid = (figId != kInvalidNodeId) ? figId : ensureCurrentFigure();
    const keel::i32 primaryP = pList[0];
    // Reuse existing axes at exact matching (m, n, p) or identical position if present.
    if (const GraphicsNode *fn = impl_->findNode(fid)) {
        for (NodeId cid : fn->children) {
            const GraphicsNode *c = impl_->findNode(cid);
            if (!c || (c->classId != ClassId::Axes && c->classId != ClassId::PolarAxes))
                continue;
            if (pList.size() == 1 && c->subplotRows == m && c->subplotCols == n && c->subplotIdx == primaryP) {
                setCurrentAxes(cid);
                return cid;
            }
            if (c->hasBasePos) {
                if (keel::abs(c->basePos[0] - left) < 1e-6
                    && keel::abs(c->basePos[1] - bottom) < 1e-6
                    && keel::abs(c->basePos[2] - width) < 1e-6
                    && keel::abs(c->basePos[3] - height) < 1e-6) {
                    setCurrentAxes(cid);
                    return cid;
                }
            } else if (const Value *ep = c->props.get("Position"); ep && ep->isNumeric() && ep->numel() == 4) {
                keel::ArenaTemp scratch = keel::get_scratch(impl_->mr_);
                const keel::ArrayRef<keel::f64> epv = coerce::viewDouble(*ep, scratch);
                if (keel::abs(epv[0] - left) < 1e-6
                    && keel::abs(epv[1] - bottom) < 1e-6
                    && keel::abs(epv[2] - width) < 1e-6
                    && keel::abs(epv[3] - height) < 1e-6) {
                    setCurrentAxes(cid);
                    return cid;
                }
            }
        }
    }

    // Delete any existing Axes/PolarAxes in this figure whose Position strictly overlaps
    // the new subplot rectangle (matches reference subplot replacement behavior).
    if (const GraphicsNode *fn = impl_->findNode(fid)) {
        keel::Array<NodeId> toDelete(impl_->mr_);
        for (NodeId cid : fn->children) {
            const GraphicsNode *c = impl_->findNode(cid);
            if (!c || (c->classId != ClassId::Axes && c->classId != ClassId::PolarAxes))
                continue;
            keel::f64 el = 0.0, eb = 0.0, er = 0.0, et = 0.0;
            bool havePos = false;
            if (c->hasBasePos) {
                el = c->basePos[0]; eb = c->basePos[1];
                er = el + c->basePos[2]; et = eb + c->basePos[3];
                havePos = true;
            } else {
                const Value ep = getProperty(cid, "Position", impl_->mr_);
                if (ep.isNumeric() && ep.numel() == 4) {
                    keel::ArenaTemp scratch = keel::get_scratch(impl_->mr_);
                    const keel::ArrayRef<keel::f64> epv = coerce::viewDouble(ep, scratch);
                    el = epv[0]; eb = epv[1];
                    er = el + epv[2]; et = eb + epv[3];
                    havePos = true;
                }
            }
            if (havePos) {
                constexpr keel::f64 kEps = 1e-4;
                const bool overlapX = (el + kEps < right) && (left + kEps < er);
                const bool overlapY = (eb + kEps < top) && (bottom + kEps < et);
                if (overlapX && overlapY)
                    toDelete.push_back(cid);
            }
        }
        for (NodeId did : toDelete)
            deleteNode(did, true);
    }

    const NodeId axId = createAxes(fid);
    if (GraphicsNode *ax = impl_->findNode(axId)) {
        ax->subplotRows = m;
        ax->subplotCols = n;
        ax->subplotIdx = (pList.size() == 1) ? primaryP : 0;
        ax->autoFittedPos = false;
        const keel::f64 axFsPt = fontSizeInPoints(axId, impl_->mr_);
        const keel::f64 fontInsetH = (m > 1 && axFsPt > 10.0)
                                         ? keel::min(height * 0.15, (axFsPt - 10.0) * 0.0026)
                                         : 0.0;
        const Value pos = detail::makeVec4Local(left, bottom, width, height - fontInsetH, impl_->mr_);
        ax->props.put(keel::String::from("Position", impl_->mr_), pos);
        ax->props.put(keel::String::from("InnerPosition", impl_->mr_), pos);
        ax->props.put(keel::String::from("OuterPosition", impl_->mr_), pos);
    }
    impl_->recomputeAutoTicksForAxis(axId, 'x', impl_->mr_);
    impl_->recomputeAutoTicksForAxis(axId, 'y', impl_->mr_);
    return axId;
}

NodeId GraphicsScene::createOrActivateSubplot(NodeId figId, keel::i32 m, keel::i32 n, keel::i32 p)
{
    return createOrActivateSubplot(figId, m, n, keel::ArrayRef<keel::i32>(&p, 1));
}


void GraphicsScene::adjustSubplotsForSuperTitle(NodeId figId, keel::Allocator *mr)
{
    auto *res = mr ? mr : impl_->mr_;
    const GraphicsNode *fn = impl_->findNode(figId);
    if (!fn || fn->classId != ClassId::Figure || fn->titleId == kInvalidNodeId || !impl_->findNode(fn->titleId))
        return;
    if (getProperty(fn->titleId, "String", res).toString().empty())
        return;

    keel::f64 figH = 420.0;
    const Value fp = getProperty(figId, "Position", res);
    if (fp.isNumeric() && fp.numel() >= 4) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::f64 fh = coerce::viewDouble(fp, scratch)[3];
        if (fh > 0.0)
            figH = fh;
    }

    keel::Array<NodeId> subplots(res);
    keel::f64 maxTop = 0.0;
    keel::f64 maxTopTitleBlockPx = 0.0;
    bool anyUnshrunk = false;
    for (NodeId cid : fn->children) {
        const GraphicsNode *ch = impl_->findNode(cid);
        if (!ch || (ch->classId != ClassId::Axes && ch->classId != ClassId::PolarAxes))
            continue;
        if (ch->subplotRows <= 0 || ch->subplotCols <= 0)
            continue;
        subplots.push_back(cid);
        if (!ch->sgShrunk)
            anyUnshrunk = true;
        const Value pos = getProperty(cid, "Position", res);
        if (pos.isNumeric() && pos.numel() >= 4) {
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> pv = coerce::viewDouble(pos, scratch);
            const keel::f64 top = pv[1] + pv[3];
            if (top > maxTop)
                maxTop = top;
            if (top > 0.85) {
                keel::f64 blk = 0.0;
                const bool hasT = ch->titleId != kInvalidNodeId && impl_->findNode(ch->titleId)
                                  && !getProperty(ch->titleId, "String", res).toString().empty();
                const bool hasS = ch->subtitleId != kInvalidNodeId && impl_->findNode(ch->subtitleId)
                                  && !getProperty(ch->subtitleId, "String", res).toString().empty();
                if (hasT) blk += fontSizeInPoints(ch->titleId, res) * (4.0 / 3.0) + 7.0;
                if (hasS) blk += fontSizeInPoints(ch->subtitleId, res) * (4.0 / 3.0) + 9.0;
                if (blk > maxTopTitleBlockPx)
                    maxTopTitleBlockPx = blk;
            }
        }
    }
    if (subplots.empty() || !anyUnshrunk)
        return;

    const keel::f64 topSpacePx = (1.0 - maxTop) * figH;
    // Only compact subplot vertical positions when top subplot title/subtitle block would
    // invade the figure super-title banner (e.g. title + subtitle or oversized title).
    if (maxTopTitleBlockPx <= topSpacePx)
        return;

    constexpr keel::f64 kYScale = 0.925;
    constexpr keel::f64 kHScale = 0.903;
    for (NodeId axId : subplots) {
        GraphicsNode *ax = impl_->findNode(axId);
        if (!ax || ax->sgShrunk)
            continue;
        ax->sgShrunk = true;
        if (ax->hasBasePos) {
            ax->basePos[1] *= kYScale;
            ax->basePos[3] *= kHScale;
            impl_->adjustAxesPositionForDecorations(axId, res);
        } else {
            const Value cur = getProperty(axId, "Position", res);
            if (cur.isNumeric() && cur.numel() >= 4) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> cv = coerce::viewDouble(cur, scratch);
                const Value adj = detail::makeVec4Local(
                    cv[0], cv[1] * kYScale,
                    cv[2], cv[3] * kHScale, impl_->mr_);
                ax->props.put(keel::String::from("Position", impl_->mr_), adj);
                ax->props.put(keel::String::from("InnerPosition", impl_->mr_), adj);
                ax->props.put(keel::String::from("OuterPosition", impl_->mr_), adj);
                impl_->recomputeAutoTicksForAxis(axId, 'x', res);
                impl_->recomputeAutoTicksForAxis(axId, 'y', res);
            }
        }
    }
}


} // namespace numkit::gfx
