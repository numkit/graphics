// src/graphics/scene_auto_limits_scan.cpp
#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/core.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_internal.hpp"
#include <numkit/math.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx::detail {

void scanNumericBounds(const Value &v, keel::f64 &lo, keel::f64 &hi, bool &any) noexcept
{
    if ((!v.isNumeric() && !v.isLogical()) || v.isEmpty())
        return;
    auto scratch = keel::get_scratch();
    const auto vv = coerce::viewDouble(v, scratch);
    const keel::f64 *p = vv.data();
    const keel::usize n = vv.size();
    keel::f64 curLo = lo;
    keel::f64 curHi = hi;
    bool curAny = any;
    for (keel::usize i = 0; i < n; ++i) {
        const keel::f64 x = p[i];
        if (keel::is_finite(x)) {
            if (!curAny) {
                curLo = curHi = x;
                curAny = true;
            } else {
                if (x < curLo) curLo = x;
                if (x > curHi) curHi = x;
            }
        }
    }
    lo = curLo;
    hi = curHi;
    any = curAny;
}

keel::f64 ceilNiceStep125(keel::f64 raw) noexcept
{
    if (!(raw > 0.0) || !keel::is_finite(raw))
        return 1.0;
    const keel::f64 p10 = keel::pow(10.0, keel::floor(keel::log10(raw)));
    const keel::f64 s = raw / p10;
    const keel::f64 m = (s <= 1.0 + 1e-9) ? 1.0
                      : (s <= 2.0 + 1e-9) ? 2.0
                      : (s <= 5.0 + 1e-9) ? 5.0
                                          : 10.0;
    return m * p10;
}

void computeNiceLimitRange(keel::f64 dmin, keel::f64 dmax, keel::StringRef method,
                           bool isLog, keel::f64 axisPt, bool isHorizontal,
                           keel::f64 &loOut, keel::f64 &hiOut,
                           bool snapAllEdges) noexcept
{
    if (dmax <= dmin) {
        if (dmin == 0.0) {
            loOut = -1.0;
            hiOut = 1.0;
        } else {
            const keel::f64 pad = keel::max(1.0, keel::abs(dmin) * 0.1);
            loOut = dmin - pad;
            hiOut = dmin + pad;
        }
        return;
    }
    if (asciiEqualNoCase(method, "tight")) {
        loOut = dmin;
        hiOut = dmax;
        return;
    }
    if (isLog && dmin > 0.0 && dmax > dmin) {
        const keel::f64 lmin = keel::log10(dmin);
        const keel::f64 lmax = keel::log10(dmax);
        const keel::f64 lspan = lmax - lmin;
        const keel::f64 pLo = keel::floor(lmin + 1e-12);
        const keel::f64 pHi = keel::ceil(lmax - 1e-12);
        if (lspan > 1e-9) {
            constexpr keel::f64 kMaxLogSnapFrac = 0.21;
            loOut = ((lmin - pLo) <= kMaxLogSnapFrac * lspan + 1e-9) ? keel::pow(10.0, pLo) : dmin;
            hiOut = ((pHi - lmax) <= kMaxLogSnapFrac * lspan + 1e-9) ? keel::pow(10.0, pHi) : dmax;
        } else {
            loOut = keel::pow(10.0, pLo);
            hiOut = keel::pow(10.0, pHi);
        }
        if (hiOut <= loOut) hiOut = loOut * 10.0;
        return;
    }
    const keel::f64 span = dmax - dmin;
    if (asciiEqualNoCase(method, "padded")) {
        const keel::f64 pad = span * 0.07;
        loOut = dmin - pad;
        hiOut = dmax + pad;
        return;
    }
    // Default 'tickaligned': pick a tick step appropriate for the rendered axis length
    // and snap outer bounds when doing so does not introduce excessive empty margin.
    const keel::f64 lenPt = (axisPt > 0.0 && keel::is_finite(axisPt))
                                ? axisPt
                                : (isHorizontal ? 434.0 : 342.0);
    const keel::f64 maxIntervals = isHorizontal
                                       ? keel::clamp((lenPt - 36.0) / 38.0, 2.0, 10.0)
                                       : keel::clamp(lenPt / 28.0, 2.0, 10.0);
    keel::f64 step = ceilNiceStep125(span / maxIntervals);
    keel::f64 loCand = keel::floor(dmin / step + 1e-12) * step;
    keel::f64 hiCand = keel::ceil(dmax / step - 1e-12) * step;
    if ((hiCand - loCand) / step > maxIntervals + 1e-9) {
        step = ceilNiceStep125((hiCand - loCand) / maxIntervals);
        loCand = keel::floor(dmin / step + 1e-12) * step;
        hiCand = keel::ceil(dmax / step - 1e-12) * step;
    }
    if (snapAllEdges) {
        loOut = loCand;
        hiOut = hiCand;
    } else {
        constexpr keel::f64 kMaxSnapFrac = 0.21;
        loOut = ((dmin - loCand) <= kMaxSnapFrac * span + 1e-9) ? loCand : dmin;
        hiOut = ((hiCand - dmax) <= kMaxSnapFrac * span + 1e-9) ? hiCand : dmax;
    }
    if (hiOut <= loOut) {
        loOut = dmin;
        hiOut = dmax;
    }
}

} // namespace detail

namespace numkit::gfx {

bool GraphicsScene::Impl::scanAxesDataBounds(NodeId axId, GraphicsNode &ax,
                                             detail::ScannedAxesBounds &out, keel::Allocator *res)
{
    using detail::computeNiceLimitRange;
    using detail::scanNumericBounds;
    if (ax.classId == ClassId::PolarAxes) {
        const Value rMode = owner.getProperty(axId, "RLimMode", res);
        if (!asciiEqualNoCase(rMode.toString(), "auto"))
            return false;
        keel::f64 rmin = 0.0, rmax = 0.0;
        bool anyR = false;
        for (NodeId cid : ax.children) {
            const GraphicsNode *ch = findNode(cid);
            if (!ch || !GraphicsScene::isChartClass(ch->classId)) continue;
            if (asciiEqualNoCase(owner.getProperty(cid, "Visible", res).toString(), "off")) continue;
            if (const Value *rv = ch->props.get("YData"))
                scanNumericBounds(*rv, rmin, rmax, anyR);
        }
        if (anyR) {
            keel::f64 pW = 300.0, pH = 300.0;
            computeAxesPlotBoxPt(axId, pW, pH, res);
            const keel::f64 rAxisPt = keel::max(40.0, 0.5 * keel::min(pW, pH));
            keel::f64 lo = 0.0, hi = 1.0;
            computeNiceLimitRange(keel::min(0.0, rmin), rmax, "tickaligned", false, rAxisPt, false, lo, hi);
            Value rl = Value::matrix(1, 2, ValueType::DOUBLE, res);
            rl.dataMut<keel::f64>()[0] = keel::max(0.0, lo);
            rl.dataMut<keel::f64>()[1] = keel::max(rl.dataMut<keel::f64>()[0] + 1e-6, hi);
            ax.props.put(keel::String::from("RLim", mr_), keel::move(rl));
            ax.version = generation_ + 1;
        }
        return false;
    }

    // Pre-scan visible children for class-specific auto-limit rules (bar/area stacking, histogram/quiver bounds).
    bool hasAnyBarOrArea = false;
    bool hasHistogram = false;
    bool hasNonHistChart = false;
    bool hasQuiver = false;
    bool hasNonQuiverChart = false;
    bool hasContour = false;
    bool hasNonContourChart = false;
    bool hasStem = false;
    bool hasNonStemChart = false;
    const bool hasDualY = (ax.yAxisRightId != kInvalidNodeId);
    const char activeYSide = ax.yyRightActive ? 'Y' : '\0';
    const bool xIsLog = asciiEqualNoCase(owner.getProperty(axId, "XScale", res).toString(), "log");
    const bool yIsLog = asciiEqualNoCase(owner.getProperty(axId, "YScale", res).toString(), "log");
    for (NodeId cid : ax.children) {
        const GraphicsNode *ch = findNode(cid);
        if (!ch || !GraphicsScene::isChartClass(ch->classId))
            continue;
        if (asciiEqualNoCase(owner.getProperty(cid, "Visible", res).toString(), "off"))
            continue;
        if (ch->classId == ClassId::Bar || ch->classId == ClassId::Area)
            hasAnyBarOrArea = true;
        if (ch->classId == ClassId::Histogram) hasHistogram = true;
        else hasNonHistChart = true;
        if (ch->classId == ClassId::Quiver) hasQuiver = true;
        else hasNonQuiverChart = true;
        if (ch->classId == ClassId::Contour) hasContour = true;
        else hasNonContourChart = true;
        if (ch->classId == ClassId::Stem) hasStem = true;
        else hasNonStemChart = true;
    }

    // Cartesian Axes (incremental scan when new children are appended under hold-on)
    const bool needC = asciiEqualNoCase(owner.getProperty(axId, "CLimMode", res).toString(), "auto");
    const bool incremental = !hasAnyBarOrArea && !hasDualY && !xIsLog && !yIsLog
                             && ax.boundsValid && ax.children.size() >= ax.boundsScannedCount
                             && (!needC || ax.boundsCValid);
    keel::f64 xmin = incremental ? ax.boundsXMin : 0.0;
    keel::f64 xmax = incremental ? ax.boundsXMax : 0.0;
    bool anyX = incremental ? ax.boundsAnyX : false;
    keel::f64 ymin = incremental ? ax.boundsYMin : 0.0;
    keel::f64 ymax = incremental ? ax.boundsYMax : 0.0;
    bool anyY = incremental ? ax.boundsAnyY : false;
    keel::f64 zmin = incremental ? ax.boundsZMin : 0.0;
    keel::f64 zmax = incremental ? ax.boundsZMax : 0.0;
    bool anyZ = incremental ? ax.boundsAnyZ : false;
    keel::f64 cmin = incremental ? ax.boundsCMin : 0.0;
    keel::f64 cmax = incremental ? ax.boundsCMax : 0.0;
    bool anyC = incremental ? ax.boundsAnyC : false;
    bool hasBaseZero = incremental ? ax.boundsHasBaseZero : false;
    keel::f64 baseVal = incremental ? ax.boundsBaseVal : 0.0;
    bool hasImage = incremental ? ax.boundsHasImage : false;
    bool hasNonImage = incremental ? ax.boundsHasNonImage : false;
    bool hasNonBarChart = false;
    keel::Array<NodeId> barNodes(res);
    keel::Array<NodeId> areaNodes(res);
    const Value viewV = owner.getProperty(axId, "View", res);
    keel::f64 viewAz = 0.0, viewEl = 90.0;
    bool isView3D = false;
    if (viewV.isNumeric() && viewV.numel() >= 2) {
        keel::ArenaTemp scratch = keel::get_scratch(res);
        const keel::ArrayRef<keel::f64> vv = coerce::viewDouble(viewV, scratch);
        viewAz = vv[0];
        viewEl = vv[1];
        isView3D = keel::abs(viewEl - 90.0) > 1e-6;
    }

    const keel::usize startChild = incremental ? ax.boundsScannedCount : 0;
    for (keel::usize ci = startChild; ci < ax.children.size(); ++ci) {
        const NodeId cid = ax.children[ci];
        const GraphicsNode *ch = findNode(cid);
        if (!ch || !GraphicsScene::isChartClass(ch->classId))
            continue;
        if (asciiEqualNoCase(owner.getProperty(cid, "Visible", res).toString(), "off"))
            continue;

        if (ch->classId == ClassId::Bar) {
            hasNonImage = true;
            barNodes.push_back(cid);
            continue;
        }
        if (ch->classId == ClassId::Area) {
            hasNonImage = true;
            hasNonBarChart = true;
            areaNodes.push_back(cid);
            continue;
        }
        hasNonBarChart = true;

        if (ch->classId == ClassId::Group) {
            for (NodeId gcid : ch->children) {
                const GraphicsNode *gc = findNode(gcid);
                if (!gc) continue;
                hasNonImage = true;
                if (const Value *xd = gc->props.get("XData")) scanNumericBounds(*xd, xmin, xmax, anyX);
                if (const Value *yd = gc->props.get("YData")) scanNumericBounds(*yd, ymin, ymax, anyY);
                if (const Value *zd = gc->props.get("ZData")) scanNumericBounds(*zd, zmin, zmax, anyZ);
            }
            continue;
        }
        if (ch->classId == ClassId::Histogram) {
            hasNonImage = true;
            hasHistogram = true;
            if (const Value *be = ch->props.get("BinEdges")) {
                keel::f64 blo = 0.0, bhi = 0.0;
                bool anyB = false;
                scanNumericBounds(*be, blo, bhi, anyB);
                if (anyB) {
                    const keel::f64 pad = (bhi > blo) ? (bhi - blo) * 0.05 : 0.5;
                    const keel::f64 px0 = blo - pad;
                    const keel::f64 px1 = bhi + pad;
                    if (!anyX) { xmin = px0; xmax = px1; anyX = true; }
                    else { xmin = keel::min(xmin, px0); xmax = keel::max(xmax, px1); }
                }
            }
            if (const Value *vals = ch->props.get("Values")) {
                scanNumericBounds(*vals, ymin, ymax, anyY);
                hasBaseZero = true;
            }
            continue;
        }
        if (ch->classId == ClassId::Histogram2) {
            if (isView3D)
                hasNonImage = true;
            else
                hasImage = true;
            if (const Value *xbe = ch->props.get("XBinEdges"))
                scanNumericBounds(*xbe, xmin, xmax, anyX);
            if (const Value *ybe = ch->props.get("YBinEdges"))
                scanNumericBounds(*ybe, ymin, ymax, anyY);
            if (const Value *vals = ch->props.get("Values")) {
                if (needC)
                    scanNumericBounds(*vals, cmin, cmax, anyC);
                if (isView3D) {
                    scanNumericBounds(*vals, zmin, zmax, anyZ);
                    if (anyZ && zmin > 0.0) zmin = 0.0;
                }
            }
            continue;
        }
        if (ch->classId == ClassId::Image) {
            hasImage = true;
            const Value *cd = ch->props.get("CData");
            const Value *xd = ch->props.get("XData");
            const Value *yd = ch->props.get("YData");
            const keel::usize cols = (cd && !cd->isEmpty()) ? keel::max<keel::usize>(1, cd->dims().cols()) : 1;
            const keel::usize rows = (cd && !cd->isEmpty()) ? keel::max<keel::usize>(1, cd->dims().rows()) : 1;
            if (xd && !xd->isEmpty()) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> xdv = coerce::viewDouble(*xd, scratch);
                keel::f64 x0 = xdv[0];
                keel::f64 x1 = xdv[xdv.size() - 1];
                if (x1 < x0) keel::swap(x0, x1);
                const keel::f64 dx = (cols > 1) ? (x1 - x0) / keel::as<keel::f64>(cols - 1) : 1.0;
                const keel::f64 lo = x0 - 0.5 * dx;
                const keel::f64 hi = x1 + 0.5 * dx;
                if (!anyX) { xmin = lo; xmax = hi; anyX = true; }
                else { xmin = keel::min(xmin, lo); xmax = keel::max(xmax, hi); }
            } else if (cd && !cd->isEmpty()) {
                const keel::f64 lo = 0.5, hi = keel::as<keel::f64>(cols) + 0.5;
                if (!anyX) { xmin = lo; xmax = hi; anyX = true; }
                else { xmin = keel::min(xmin, lo); xmax = keel::max(xmax, hi); }
            }
            if (yd && !yd->isEmpty()) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*yd, scratch);
                keel::f64 y0 = ydv[0];
                keel::f64 y1 = ydv[ydv.size() - 1];
                if (y1 < y0) keel::swap(y0, y1);
                const keel::f64 dy = (rows > 1) ? (y1 - y0) / keel::as<keel::f64>(rows - 1) : 1.0;
                const keel::f64 lo = y0 - 0.5 * dy;
                const keel::f64 hi = y1 + 0.5 * dy;
                if (!anyY) { ymin = lo; ymax = hi; anyY = true; }
                else { ymin = keel::min(ymin, lo); ymax = keel::max(ymax, hi); }
            } else if (cd && !cd->isEmpty()) {
                const keel::f64 lo = 0.5, hi = keel::as<keel::f64>(rows) + 0.5;
                if (!anyY) { ymin = lo; ymax = hi; anyY = true; }
                else { ymin = keel::min(ymin, lo); ymax = keel::max(ymax, hi); }
            }
            if (needC && cd && !(cd->dims().ndim() >= 3 && cd->dims().dim(2) == 3))
                scanNumericBounds(*cd, cmin, cmax, anyC);
            continue;
        }
        hasNonImage = true;
        if (ch->classId == ClassId::AnimatedLine) {
            for (keel::f64 v : ch->animX) {
                if (keel::is_finite(v)) {
                    if (!anyX) { xmin = xmax = v; anyX = true; }
                    else { xmin = keel::min(xmin, v); xmax = keel::max(xmax, v); }
                }
            }
            for (keel::f64 v : ch->animY) {
                if (keel::is_finite(v)) {
                    if (!anyY) { ymin = ymax = v; anyY = true; }
                    else { ymin = keel::min(ymin, v); ymax = keel::max(ymax, v); }
                }
            }
            if (ch->animHasZ) {
                for (keel::f64 v : ch->animZ) {
                    if (keel::is_finite(v)) {
                        if (!anyZ) { zmin = zmax = v; anyZ = true; }
                        else { zmin = keel::min(zmin, v); zmax = keel::max(zmax, v); }
                    }
                }
            }
            continue;
        }

        const bool countYForThisChild = (!hasDualY || ch->rulerAxis == activeYSide);
        const Value *xd = ch->props.get("XData");
        const Value *yd = ch->props.get("YData");
        const bool isPairedXY = (ch->classId == ClassId::Line || ch->classId == ClassId::Scatter
                                 || ch->classId == ClassId::Stem || ch->classId == ClassId::Stair
                                 || ch->classId == ClassId::ErrorBar
                                 || ch->classId == ClassId::FunctionLine
                                 || ch->classId == ClassId::ParameterizedFunctionLine);
        if (isPairedXY && xd && yd && !xd->isEmpty() && !yd->isEmpty()
            && xd->numel() == yd->numel()) {
            const keel::usize np = xd->numel();
            keel::ArenaTemp scratch = keel::get_scratch(res);
            const keel::ArrayRef<keel::f64> xdv = coerce::viewDouble(*xd, scratch);
            const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*yd, scratch);
            for (keel::usize k = 0; k < np; ++k) {
                const keel::f64 xv = xdv[k];
                const keel::f64 yv = ydv[k];
                if (!keel::is_finite(xv) || !keel::is_finite(yv))
                    continue;
                if (xIsLog && !(xv > 0.0))
                    continue;
                if (countYForThisChild && yIsLog && !(yv > 0.0))
                    continue;
                if (!anyX) { xmin = xmax = xv; anyX = true; }
                else { xmin = keel::min(xmin, xv); xmax = keel::max(xmax, xv); }
                if (countYForThisChild) {
                    if (!anyY) { ymin = ymax = yv; anyY = true; }
                    else { ymin = keel::min(ymin, yv); ymax = keel::max(ymax, yv); }
                }
            }
        } else {
            if (ch->classId == ClassId::BoxChart) {
                keel::f64 bxmin = 0.0, bxmax = 0.0;
                bool anyBX = false;
                if (xd) scanNumericBounds(*xd, bxmin, bxmax, anyBX);
                if (anyBX) {
                    const keel::f64 px0 = bxmin - 0.5, px1 = bxmax + 0.5;
                    if (!anyX) { xmin = px0; xmax = px1; anyX = true; }
                    else { xmin = keel::min(xmin, px0); xmax = keel::max(xmax, px1); }
                }
            } else if (xd) {
                scanNumericBounds(*xd, xmin, xmax, anyX);
            }
            if (yd && countYForThisChild) scanNumericBounds(*yd, ymin, ymax, anyY);
        }
        if (const Value *zd = ch->props.get("ZData")) {
            if (ch->classId == ClassId::Contour) {
                if (needC)
                    scanNumericBounds(*zd, cmin, cmax, anyC);
                if (isView3D)
                    scanNumericBounds(*zd, zmin, zmax, anyZ);
            } else {
                scanNumericBounds(*zd, zmin, zmax, anyZ);
            }
        }
        if (needC) {
            if (const Value *cd = ch->props.get("CData")) {
                if (ch->classId == ClassId::Surface || ch->classId == ClassId::Contour
                    || (ch->classId == ClassId::Scatter && cd->numel() != 3)) {
                    scanNumericBounds(*cd, cmin, cmax, anyC);
                }
            }
        }
        if (ch->classId == ClassId::Quiver) {
            const Value *qxd = ch->props.get("XData");
            const Value *qyd = ch->props.get("YData");
            const Value *ud = ch->props.get("UData");
            const Value *vd = ch->props.get("VData");
            if (qxd && qyd && ud && vd) {
                const keel::usize nq = keel::min(keel::min(qxd->numel(), qyd->numel()),
                                                 keel::min(ud->numel(), vd->numel()));
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> xdv = coerce::viewDouble(*qxd, scratch);
                const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*qyd, scratch);
                const keel::ArrayRef<keel::f64> udv = coerce::viewDouble(*ud, scratch);
                const keel::ArrayRef<keel::f64> vdv = coerce::viewDouble(*vd, scratch);
                const bool autoScale = !asciiEqualNoCase(owner.getProperty(cid, "AutoScale", res).toString(), "off");
                keel::f64 scaleFactor = 0.9;
                const keel::f64 af = owner.getProperty(cid, "AutoScaleFactor", res).toScalar();
                if (keel::is_finite(af) && af > 0.0)
                    scaleFactor = af;
                keel::f64 qScale = 1.0;
                if (autoScale && nq > 0) {
                    keel::Array<keel::f64> ux(res), uy(res);
                    ux.reserve(nq); uy.reserve(nq);
                    for (keel::usize k = 0; k < nq; ++k) {
                        const keel::f64 xv = xdv[k];
                        const keel::f64 yv = ydv[k];
                        if (keel::is_finite(xv)) ux.push_back(xv);
                        if (keel::is_finite(yv)) uy.push_back(yv);
                    }
                    auto gridSpacing = [](keel::Array<keel::f64> &vals) -> keel::f64 {
                        if (vals.size() < 2) return 1.0;
                        keel::sort(vals.begin(), vals.end());
                        const keel::f64 span = vals.back() - vals.front();
                        if (!(span > 0.0)) return 1.0;
                        keel::f64 minStep = span;
                        const keel::f64 eps = span * 1e-9;
                        for (keel::usize i = 1; i < vals.size(); ++i) {
                            const keel::f64 d = vals[i] - vals[i - 1];
                            if (d > eps && d < minStep) minStep = d;
                        }
                        return minStep > 0.0 ? minStep : 1.0;
                    };
                    const keel::f64 delx = gridSpacing(ux);
                    const keel::f64 dely = gridSpacing(uy);
                    const keel::f64 delDiag = keel::hypot(delx, dely);
                    keel::f64 maxLen = 0.0;
                    for (keel::usize k = 0; k < nq; ++k) {
                        const keel::f64 u = udv[k];
                        const keel::f64 v = vdv[k];
                        if (!keel::is_finite(u) || !keel::is_finite(v)) continue;
                        const keel::f64 len = keel::hypot(u, v);
                        if (len > maxLen) maxLen = len;
                    }
                    if (maxLen > 1e-12)
                        qScale = (scaleFactor * 0.9 * delDiag) / maxLen;
                }
                for (keel::usize k = 0; k < nq; ++k) {
                    const keel::f64 tx = xdv[k] + udv[k] * qScale;
                    const keel::f64 ty = ydv[k] + vdv[k] * qScale;
                    if (keel::is_finite(tx)) {
                        if (!anyX) { xmin = xmax = tx; anyX = true; }
                        else { xmin = keel::min(xmin, tx); xmax = keel::max(xmax, tx); }
                    }
                    if (keel::is_finite(ty)) {
                        if (!anyY) { ymin = ymax = ty; anyY = true; }
                        else { ymin = keel::min(ymin, ty); ymax = keel::max(ymax, ty); }
                    }
                }
            }
        }
        if (ch->classId == ClassId::Area || ch->classId == ClassId::Stem) {
            hasBaseZero = true;
            baseVal = owner.getProperty(cid, "BaseValue", res).toScalar();
        }
        if (ch->classId == ClassId::ErrorBar) {
            const Value *eyd = ch->props.get("YData");
            const Value *yp = ch->props.get("YPositiveDelta");
            const Value *yn = ch->props.get("YNegativeDelta");
            if (eyd && yp && eyd->numel() == yp->numel()) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*eyd, scratch);
                const keel::ArrayRef<keel::f64> ypv = coerce::viewDouble(*yp, scratch);
                for (keel::usize i = 0; i < eyd->numel(); ++i) {
                    const keel::f64 hi = ydv[i] + keel::abs(ypv[i]);
                    if (keel::is_finite(hi)) ymax = anyY ? keel::max(ymax, hi) : hi;
                }
            }
            if (eyd && yn && eyd->numel() == yn->numel()) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> ydv = coerce::viewDouble(*eyd, scratch);
                const keel::ArrayRef<keel::f64> ynv = coerce::viewDouble(*yn, scratch);
                for (keel::usize i = 0; i < eyd->numel(); ++i) {
                    const keel::f64 lo = ydv[i] - keel::abs(ynv[i]);
                    if (keel::is_finite(lo)) ymin = anyY ? keel::min(ymin, lo) : lo;
                }
            }
        }
        if (ch->classId == ClassId::Rectangle) {
            if (const Value *pos = ch->props.get("Position"); pos && pos->isNumeric() && pos->numel() == 4) {
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> pv = coerce::viewDouble(*pos, scratch);
                const keel::f64 rx0 = pv[0];
                const keel::f64 ry0 = pv[1];
                const keel::f64 rx1 = rx0 + pv[2];
                const keel::f64 ry1 = ry0 + pv[3];
                if (keel::is_finite(rx0) && keel::is_finite(rx1)) {
                    const keel::f64 lo = keel::min(rx0, rx1), hi = keel::max(rx0, rx1);
                    if (!anyX) { xmin = lo; xmax = hi; anyX = true; }
                    else { xmin = keel::min(xmin, lo); xmax = keel::max(xmax, hi); }
                }
                if (keel::is_finite(ry0) && keel::is_finite(ry1)) {
                    const keel::f64 lo = keel::min(ry0, ry1), hi = keel::max(ry0, ry1);
                    if (!anyY) { ymin = lo; ymax = hi; anyY = true; }
                    else { ymin = keel::min(ymin, lo); ymax = keel::max(ymax, hi); }
                }
            }
            continue;
        }
        if (ch->classId == ClassId::Patch) {
            if (const Value *verts = ch->props.get("Vertices"); verts && verts->isNumeric() && !verts->isEmpty()) {
                const keel::usize nr = verts->dims().rows();
                const keel::usize nc = verts->dims().cols();
                keel::ArenaTemp scratch = keel::get_scratch(res);
                const keel::ArrayRef<keel::f64> vv = coerce::viewDouble(*verts, scratch);
                for (keel::usize r = 0; r < nr; ++r) {
                    if (nc >= 1) {
                        const keel::f64 vx = vv[r];
                        if (keel::is_finite(vx)) { if (!anyX) { xmin = xmax = vx; anyX = true; } else { xmin = keel::min(xmin, vx); xmax = keel::max(xmax, vx); } }
                    }
                    if (nc >= 2) {
                        const keel::f64 vy = vv[r + nr];
                        if (keel::is_finite(vy)) { if (!anyY) { ymin = ymax = vy; anyY = true; } else { ymin = keel::min(ymin, vy); ymax = keel::max(ymax, vy); } }
                    }
                    if (nc >= 3) {
                        const keel::f64 vz = vv[r + 2 * nr];
                        if (keel::is_finite(vz)) { if (!anyZ) { zmin = zmax = vz; anyZ = true; } else { zmin = keel::min(zmin, vz); zmax = keel::max(zmax, vz); } }
                    }
                }
            }
        }
    }

    out.hasImage = hasImage;
    out.hasNonImage = hasNonImage;
    out.hasHistogram = hasHistogram;
    out.hasNonHistChart = hasNonHistChart;
    out.hasQuiver = hasQuiver;
    out.hasNonQuiverChart = hasNonQuiverChart;
    out.hasContour = hasContour;
    out.hasNonContourChart = hasNonContourChart;
    out.hasStem = hasStem;
    out.hasNonStemChart = hasNonStemChart;
    out.hasBaseZero = hasBaseZero;
    out.anyX = anyX; out.anyY = anyY; out.anyZ = anyZ; out.anyC = anyC;
    out.isView3D = isView3D;
    out.viewAz = viewAz;
    out.viewEl = viewEl;
    out.baseVal = baseVal;
    out.xmin = xmin; out.xmax = xmax;
    out.ymin = ymin; out.ymax = ymax;
    out.zmin = zmin; out.zmax = zmax;
    out.cmin = cmin; out.cmax = cmax;

    if (!barNodes.empty())
        accumulateBarSeriesBounds(barNodes.as_ref(), hasNonBarChart, out, res);
    if (!areaNodes.empty())
        accumulateAreaSeriesBounds(areaNodes.as_ref(), out, res);

    ax.boundsValid = true;
    ax.boundsCValid = needC;
    ax.boundsScannedCount = ax.children.size();
    ax.boundsAnyX = out.anyX; ax.boundsXMin = out.xmin; ax.boundsXMax = out.xmax;
    ax.boundsAnyY = out.anyY; ax.boundsYMin = out.ymin; ax.boundsYMax = out.ymax;
    ax.boundsAnyZ = out.anyZ; ax.boundsZMin = out.zmin; ax.boundsZMax = out.zmax;
    ax.boundsAnyC = out.anyC; ax.boundsCMin = out.cmin; ax.boundsCMax = out.cmax;
    ax.boundsHasBaseZero = out.hasBaseZero; ax.boundsBaseVal = out.baseVal;
    ax.boundsHasImage = out.hasImage; ax.boundsHasNonImage = out.hasNonImage;

    if (out.hasBaseZero && out.anyY) {
        if (out.ymin > out.baseVal) out.ymin = out.baseVal;
        if (out.ymax < out.baseVal) out.ymax = out.baseVal;
    }
    return true;
}

} // namespace numkit::gfx
