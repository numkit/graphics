// src/register/charts_contour_stem_hist.cpp
#include "register/charts/charts_common.hpp"

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/hash_map.h>
#include <keel/math.h>
#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx::detail {

namespace {

// Build standard 2-by-M contour matrix [level, x1..xk; count, y1..yk] via marching squares + edge chaining.
Value computeContourMatrix(const Value &xd, const Value &yd, const Value &zd,
                           const Value &levels, keel::Allocator *mr)
{
    if (zd.isEmpty() || levels.isEmpty())
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    const keel::usize R = zd.dims().rows();
    const keel::usize C = zd.dims().cols();
    if (R < 2 || C < 2)
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);

    auto scratch = keel::get_scratch(mr);
    const auto xdv = xd.isEmpty() ? keel::ArrayRef<keel::f64>{} : numkit::coerce::viewDouble(xd, scratch);
    const auto ydv = yd.isEmpty() ? keel::ArrayRef<keel::f64>{} : numkit::coerce::viewDouble(yd, scratch);
    const auto zdv = numkit::coerce::viewDouble(zd, scratch);
    const auto lvv = numkit::coerce::viewDouble(levels, scratch);

    const bool xIsGrid = (xd.dims().rows() == R && xd.dims().cols() == C);
    const bool yIsGrid = (yd.dims().rows() == R && yd.dims().cols() == C);
    auto xAt = [&](keel::usize r, keel::usize c) -> keel::f64 {
        if (xIsGrid) return xdv[r + c * R];
        if (xdv.size() == C) return xdv[c];
        return keel::as<keel::f64>(c + 1);
    };
    auto yAt = [&](keel::usize r, keel::usize c) -> keel::f64 {
        if (yIsGrid) return ydv[r + c * R];
        if (ydv.size() == R) return ydv[r];
        return keel::as<keel::f64>(r + 1);
    };
    auto zAt = [&](keel::usize r, keel::usize c) -> keel::f64 {
        return zdv[r + c * R];
    };

    struct Pt { keel::f64 x; keel::f64 y; };
    struct Seg { keel::u64 k0; keel::u64 k1; Pt p0; Pt p1; bool used; };

    // Edge key uniquely identifies a grid edge shared by at most 2 cells:
    // dir 0 = horizontal edge between (r, c) and (r, c+1);
    // dir 1 = vertical edge between (r, c) and (r+1, c).
    auto makeEdgeKey = [](keel::usize r, keel::usize c, keel::u64 dir) -> keel::u64 {
        return ((keel::as<keel::u64>(r) << 33) | (keel::as<keel::u64>(c) << 1) | dir);
    };
    auto interpT = [](keel::f64 va, keel::f64 vb, keel::f64 L) -> keel::f64 {
        const keel::f64 d = vb - va;
        if (keel::abs(d) < 1e-30) return 0.5;
        return keel::clamp((L - va) / d, 0.0, 1.0);
    };

    keel::Array<keel::f64> row0(mr);
    keel::Array<keel::f64> row1(mr);

    for (keel::usize li = 0; li < lvv.size(); ++li) {
        const keel::f64 L = lvv[li];
        if (!keel::is_finite(L))
            continue;

        keel::Array<Seg> segs(mr);
        keel::HashMap<keel::u64, keel::i64> outEdge(mr);
        keel::HashMap<keel::u64, keel::i64> inEdge(mr);

        for (keel::usize r = 0; r + 1 < R; ++r) {
            for (keel::usize c = 0; c + 1 < C; ++c) {
                const keel::f64 vTL = zAt(r, c);
                const keel::f64 vTR = zAt(r, c + 1);
                const keel::f64 vBR = zAt(r + 1, c + 1);
                const keel::f64 vBL = zAt(r + 1, c);
                if (!keel::is_finite(vTL) || !keel::is_finite(vTR)
                    || !keel::is_finite(vBR) || !keel::is_finite(vBL))
                    continue;
                keel::i32 code = 0;
                if (vTL >= L) code |= 1;
                if (vTR >= L) code |= 2;
                if (vBR >= L) code |= 4;
                if (vBL >= L) code |= 8;
                if (code == 0 || code == 15)
                    continue;

                auto edgePt = [&](keel::i32 e, keel::u64 &keyOut) -> Pt {
                    // 0=Top(TL-TR), 1=Right(TR-BR), 2=Bottom(BL-BR), 3=Left(TL-BL)
                    if (e == 0) {
                        keyOut = makeEdgeKey(r, c, 0);
                        const keel::f64 t = interpT(vTL, vTR, L);
                        return {xAt(r, c) + t * (xAt(r, c + 1) - xAt(r, c)),
                                yAt(r, c) + t * (yAt(r, c + 1) - yAt(r, c))};
                    }
                    if (e == 1) {
                        keyOut = makeEdgeKey(r, c + 1, 1);
                        const keel::f64 t = interpT(vTR, vBR, L);
                        return {xAt(r, c + 1) + t * (xAt(r + 1, c + 1) - xAt(r, c + 1)),
                                yAt(r, c + 1) + t * (yAt(r + 1, c + 1) - yAt(r, c + 1))};
                    }
                    if (e == 2) {
                        keyOut = makeEdgeKey(r + 1, c, 0);
                        const keel::f64 t = interpT(vBL, vBR, L);
                        return {xAt(r + 1, c) + t * (xAt(r + 1, c + 1) - xAt(r + 1, c)),
                                yAt(r + 1, c) + t * (yAt(r + 1, c + 1) - yAt(r + 1, c))};
                    }
                    keyOut = makeEdgeKey(r, c, 1);
                    const keel::f64 t = interpT(vTL, vBL, L);
                    return {xAt(r, c) + t * (xAt(r + 1, c) - xAt(r, c)),
                            yAt(r, c) + t * (yAt(r + 1, c) - yAt(r, c))};
                };

                // Directed segments with higher values (>= L) on the LEFT (CCW around highs).
                keel::i32 ePairs[4] = {-1, -1, -1, -1};
                keel::i32 nPairs = 0;
                switch (code) {
                case 1:  ePairs[0] = 0; ePairs[1] = 3; nPairs = 1; break;
                case 14: ePairs[0] = 3; ePairs[1] = 0; nPairs = 1; break;
                case 2:  ePairs[0] = 1; ePairs[1] = 0; nPairs = 1; break;
                case 13: ePairs[0] = 0; ePairs[1] = 1; nPairs = 1; break;
                case 3:  ePairs[0] = 1; ePairs[1] = 3; nPairs = 1; break;
                case 12: ePairs[0] = 3; ePairs[1] = 1; nPairs = 1; break;
                case 4:  ePairs[0] = 2; ePairs[1] = 1; nPairs = 1; break;
                case 11: ePairs[0] = 1; ePairs[1] = 2; nPairs = 1; break;
                case 6:  ePairs[0] = 2; ePairs[1] = 0; nPairs = 1; break;
                case 9:  ePairs[0] = 0; ePairs[1] = 2; nPairs = 1; break;
                case 7:  ePairs[0] = 2; ePairs[1] = 3; nPairs = 1; break;
                case 8:  ePairs[0] = 3; ePairs[1] = 2; nPairs = 1; break;
                case 5: {
                    const keel::f64 ctr = 0.25 * (vTL + vTR + vBR + vBL);
                    if (ctr >= L) { ePairs[0] = 2; ePairs[1] = 3; ePairs[2] = 0; ePairs[3] = 1; }
                    else          { ePairs[0] = 0; ePairs[1] = 3; ePairs[2] = 2; ePairs[3] = 1; }
                    nPairs = 2;
                    break;
                }
                case 10: {
                    const keel::f64 ctr = 0.25 * (vTL + vTR + vBR + vBL);
                    if (ctr >= L) { ePairs[0] = 3; ePairs[1] = 0; ePairs[2] = 1; ePairs[3] = 2; }
                    else          { ePairs[0] = 3; ePairs[1] = 2; ePairs[2] = 1; ePairs[3] = 0; }
                    nPairs = 2;
                    break;
                }
                default: break;
                }
                for (keel::i32 s = 0; s < nPairs; ++s) {
                    keel::u64 k0 = 0, k1 = 0;
                    const Pt p0 = edgePt(ePairs[2 * s], k0);
                    const Pt p1 = edgePt(ePairs[2 * s + 1], k1);
                    const keel::i64 idxS = keel::as<keel::i64>(segs.size());
                    segs.push_back(Seg{k0, k1, p0, p1, false});
                    outEdge.put(k0, idxS);
                    inEdge.put(k1, idxS);
                }
            }
        }

        // Pass 1: open polylines starting at entry boundary edges (no incoming segment at k0);
        // Pass 2: closed loops.
        for (keel::i32 pass = 0; pass < 2; ++pass) {
            for (keel::usize si = 0; si < segs.size(); ++si) {
                if (segs[si].used)
                    continue;
                if (pass == 0 && inEdge.contains(segs[si].k0))
                    continue;

                keel::Array<Pt> poly(mr);
                segs[si].used = true;
                const keel::u64 startKey = segs[si].k0;
                poly.push_back(segs[si].p0);
                poly.push_back(segs[si].p1);
                keel::u64 curKey = segs[si].k1;
                for (;;) {
                    const keel::i64 *nxt = outEdge.get(curKey);
                    if (!nxt || segs[keel::as<keel::usize>(*nxt)].used)
                        break;
                    Seg &ns = segs[keel::as<keel::usize>(*nxt)];
                    ns.used = true;
                    poly.push_back(ns.p1);
                    curKey = ns.k1;
                    if (curKey == startKey)
                        break;
                }
                if (poly.size() >= 2) {
                    row0.push_back(L);
                    row1.push_back(keel::as<keel::f64>(poly.size()));
                    for (const Pt &pt : poly) {
                        row0.push_back(pt.x);
                        row1.push_back(pt.y);
                    }
                }
            }
        }
    }

    if (row0.empty())
        return Value::matrix(0, 0, ValueType::DOUBLE, mr);
    const keel::usize cols = row0.size();
    Value out = Value::matrix(2, cols, ValueType::DOUBLE, mr);
    keel::f64 *dst = out.dataMut<keel::f64>();
    for (keel::usize c = 0; c < cols; ++c) {
        dst[2 * c]     = row0[c];
        dst[2 * c + 1] = row1[c];
    }
    return out;
}

void contourCore(keel::ArrayRef<Value> args, keel::usize nargout,
                 keel::MutArrayRef<Value> outs, CallContext &ctx, bool filled, bool is3D)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, is3D);

    keel::Array<const Value *> nums(mr);
    while (idx < args.size() && args[idx].isNumeric()) {
        nums.push_back(&args[idx++]);
        if (nums.size() == 4) break;
    }

    Value xd, yd, zd;
    bool hasExplicitN = false;
    keel::usize nLevels = 7;
    Value explicitLevels;
    if (nums.size() == 1) {
        zd = ensure2DDouble(*nums[0], mr);
        xd = makeRange1N(zd.dims().cols(), mr);
        yd = makeRange1N(zd.dims().rows(), mr);
    } else if (nums.size() == 2) {
        zd = ensure2DDouble(*nums[0], mr);
        xd = makeRange1N(zd.dims().cols(), mr);
        yd = makeRange1N(zd.dims().rows(), mr);
        if (nums[1]->numel() == 1) {
            hasExplicitN = true;
            nLevels = keel::max<keel::usize>(1, keel::as<keel::usize>(nums[1]->toScalar()));
        } else {
            explicitLevels = flattenToRowVec(*nums[1], mr);
        }
    } else if (nums.size() >= 3) {
        xd = ensure2DDouble(*nums[0], mr);
        yd = ensure2DDouble(*nums[1], mr);
        zd = ensure2DDouble(*nums[2], mr);
        if (nums.size() >= 4) {
            if (nums[3]->numel() == 1) {
                hasExplicitN = true;
                nLevels = keel::max<keel::usize>(1, keel::as<keel::usize>(nums[3]->toScalar()));
            } else {
                explicitLevels = flattenToRowVec(*nums[3], mr);
            }
        }
    }

    // Deduplicate & sort explicit contour levels (e.g. contour(X,Y,Z,[v v]) -> single level [v]).
    if (!explicitLevels.isEmpty() && explicitLevels.numel() > 1) {
        keel::Array<keel::f64> lv(mr);
        {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> elv = numkit::coerce::viewDouble(explicitLevels, scratch);
            lv.reserve(elv.size());
            for (keel::usize i = 0; i < elv.size(); ++i)
                lv.push_back(elv[i]);
        }
        keel::sort(lv);
        keel::Array<keel::f64> uniq(mr);
        for (keel::f64 v : lv) {
            if (uniq.empty() || uniq.back() != v)
                uniq.push_back(v);
        }
        if (uniq.size() != explicitLevels.numel()) {
            Value ul = Value::matrix(1, uniq.size(), ValueType::DOUBLE, mr);
            for (keel::usize i = 0; i < uniq.size(); ++i)
                ul.dataMut<keel::f64>()[i] = uniq[i];
            explicitLevels = keel::move(ul);
        }
    }

    // Compute LevelList & LevelStep across Z range.
    keel::f64 autoLevelStep = 0.0;
    if (explicitLevels.isEmpty() && !zd.isEmpty()) {
        keel::f64 zmin = keel::Limits<keel::f64>::infinity();
        keel::f64 zmax = -keel::Limits<keel::f64>::infinity();
        {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> zdv = numkit::coerce::viewDouble(zd, scratch);
            for (keel::usize i = 0; i < zdv.size(); ++i) {
                const keel::f64 v = zdv[i];
                if (keel::is_finite(v)) { zmin = keel::min(zmin, v); zmax = keel::max(zmax, v); }
            }
        }
        if (keel::is_finite(zmin) && keel::is_finite(zmax) && zmax > zmin) {
            const keel::f64 span = zmax - zmin;
            if (hasExplicitN) {
                const keel::f64 dz = span / keel::as<keel::f64>(nLevels + 1);
                autoLevelStep = dz;
                const keel::usize count = filled ? (nLevels + 1) : nLevels;
                explicitLevels = Value::matrix(1, count, ValueType::DOUBLE, mr);
                for (keel::usize k = 0; k < count; ++k) {
                    const keel::usize m = filled ? k : (k + 1);
                    explicitLevels.dataMut<keel::f64>()[k] = zmin + dz * keel::as<keel::f64>(m);
                }
            } else {
                // Auto nice step: ceil_to_1_2_5(span / 12)
                const keel::f64 raw = span / 12.0;
                const keel::f64 p10 = keel::pow(10.0, keel::floor(keel::log10(raw)));
                const keel::f64 frac = raw / p10;
                const keel::f64 mult = (frac <= 1.0 + 1e-12) ? 1.0
                                     : (frac <= 2.0 + 1e-12) ? 2.0
                                     : (frac <= 5.0 + 1e-12) ? 5.0
                                                             : 10.0;
                const keel::f64 step = mult * p10;
                autoLevelStep = step;
                keel::f64 first = keel::ceil(zmin / step - 1e-12) * step;
                if (zmin == 0.0 && keel::abs(first) <= 1e-12 * step)
                    first = step;
                const keel::f64 last = keel::floor(zmax / step + 1e-12) * step;
                keel::Array<keel::f64> lv(mr);
                for (keel::i32 k = 0; k < 256; ++k) {
                    const keel::f64 val = first + keel::as<keel::f64>(k) * step;
                    if (val > last + 1e-9 * step)
                        break;
                    lv.push_back(keel::abs(val) < 1e-12 * step ? 0.0 : val);
                }
                if (!lv.empty()) {
                    explicitLevels = Value::matrix(1, lv.size(), ValueType::DOUBLE, mr);
                    for (keel::usize k = 0; k < lv.size(); ++k)
                        explicitLevels.dataMut<keel::f64>()[k] = lv[k];
                }
            }
        }
    }

    const NodeId cid = scene.createChartNode(ClassId::Contour, axId, false);
    if (scene.hasNode(cid)) {
        if (!xd.isEmpty()) scene.seedProperty(cid, "XData", xd, mr);
        if (!yd.isEmpty()) scene.seedProperty(cid, "YData", yd, mr);
        if (!zd.isEmpty()) scene.seedProperty(cid, "ZData", zd, mr);
        if (!explicitLevels.isEmpty()) scene.seedProperty(cid, "LevelList", explicitLevels, mr);
        if (autoLevelStep > 0.0) scene.seedProperty(cid, "LevelStep", Value::scalar(autoLevelStep, mr), mr);
        if (filled)
            scene.seedProperty(cid, "FaceColor", Value::fromString("flat", mr), mr);
        if (nargout >= 2 && !zd.isEmpty() && !explicitLevels.isEmpty()) {
            scene.seedProperty(cid, "ContourMatrix",
                          computeContourMatrix(xd, yd, zd, explicitLevels, mr), mr);
        }
    }
    // Optional LineSpec token after Z/levels (e.g. contour3(X, Y, Z, 10, 'k', 'LineWidth', 1)).
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        const ClassSchema &cSchema = schemaFor(ClassId::Contour);
        const bool isPropName = ((args.size() - idx) % 2 == 0)
                                && (cSchema.findExactNoCase(tok) != nullptr || asciiEqualNoCase(tok, "LineColor"));
        if (!isPropName) {
            const ParsedLineSpec ls = parseLineSpec(tok, mr);
            if (ls.valid) {
                if (!ls.color.empty())
                    scene.setProperty(cid, "EdgeColor", Value::fromString(ls.color, mr), mr);
                if (!ls.lineStyle.empty())
                    scene.setProperty(cid, "LineStyle", Value::fromString(ls.lineStyle, mr), mr);
                ++idx;
            }
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, cid, args, idx, mr);
    if (is3D) {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
        scene.setProperty(axId, "View", vw, mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);

    if (nargout >= 2) {
        outs[0] = scene.getProperty(cid, "ContourMatrix", mr);
        outs[1] = scene.makeHandleValue(cid, mr);
    } else if (nargout == 1) {
        outs[0] = scene.makeHandleValue(cid, mr);
    } else {
        outs[0] = Value();
    }
}

void scene_contour(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ contourCore(a, no, o, c, false, false); }
void scene_contourf(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ contourCore(a, no, o, c, true, false); }
void scene_contour3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ contourCore(a, no, o, c, false, true); }

// ── stem / stem3 / area / stairs / errorbar ─────────────────────────────

void stemCore(keel::ArrayRef<Value> args, keel::usize nargout,
              keel::MutArrayRef<Value> outs, CallContext &ctx, bool is3D)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true, is3D);

    Value xd, yd, zd;
    if (!is3D) {
        if (idx + 1 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric()) {
            xd = flattenToRowVec(args[idx++], mr);
            yd = flattenToRowVec(args[idx++], mr);
        } else if (idx < args.size() && args[idx].isNumeric()) {
            yd = flattenToRowVec(args[idx++], mr);
            xd = makeRange1N(yd.numel(), mr);
        }
    } else if (idx + 2 < args.size() && args[idx].isNumeric() && args[idx + 1].isNumeric() && args[idx + 2].isNumeric()) {
        xd = flattenToRowVec(args[idx++], mr);
        yd = flattenToRowVec(args[idx++], mr);
        zd = flattenToRowVec(args[idx++], mr);
    }

    const NodeId stId = scene.createChartNode(ClassId::Stem, axId, true);
    if (scene.hasNode(stId)) {
        if (!xd.isEmpty()) scene.seedProperty(stId, "XData", xd, mr);
        if (!yd.isEmpty()) scene.seedProperty(stId, "YData", yd, mr);
        if (!zd.isEmpty()) scene.seedProperty(stId, "ZData", zd, mr);
    }
    const ClassSchema &sSchema = schemaFor(ClassId::Stem);
    while (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (asciiEqualNoCase(tok, "filled")) {
            scene.setProperty(stId, "MarkerFaceColor", scene.getProperty(stId, "Color", mr), mr);
            ++idx;
            continue;
        }
        if (((args.size() - idx) % 2 == 0) && sSchema.findExactNoCase(tok) != nullptr) break;
        ParsedLineSpec ls = parseLineSpec(tok, mr);
        if (ls.valid) { applyLineSpecToNode(scene, stId, ls, mr); ++idx; continue; }
        break;
    }
    if (idx < args.size())
        applyNameValuePairs(scene, stId, args, idx, mr);
    if (is3D) {
        Value vw = Value::matrix(1, 2, ValueType::DOUBLE, mr);
        vw.dataMut<keel::f64>()[0] = -37.5; vw.dataMut<keel::f64>()[1] = 30.0;
        scene.setProperty(axId, "View", vw, mr);
    }
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(stId, mr) : Value();
}

void scene_stem(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ stemCore(a, no, o, c, false); }
void scene_stem3(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ stemCore(a, no, o, c, true); }

void areaStairCore(ClassId cls, keel::ArrayRef<Value> args, keel::usize nargout,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true);

    Value xArg, yArg;
    bool hasX = false;
    bool hasBaseValue = false;
    keel::f64 baseValue = 0.0;
    if (idx + 1 < args.size() && isPlottableCoord(args[idx]) && isPlottableCoord(args[idx + 1])) {
        if (cls == ClassId::Area && args[idx + 1].isNumeric() && args[idx + 1].numel() == 1
            && args[idx].numel() > 1 && (idx + 2 >= args.size() || !isPlottableCoord(args[idx + 2]))) {
            // area(Y, basevalue, ...)
            yArg = args[idx++];
            baseValue = args[idx++].toScalar();
            hasBaseValue = true;
        } else {
            xArg = args[idx++];
            yArg = args[idx++];
            hasX = true;
            if (cls == ClassId::Area && idx < args.size() && args[idx].isNumeric() && args[idx].numel() == 1) {
                // area(X, Y, basevalue, ...)
                baseValue = args[idx++].toScalar();
                hasBaseValue = true;
            }
        }
    } else if (idx < args.size() && isPlottableCoord(args[idx])) {
        yArg = args[idx++];
    }

    ParsedLineSpec ls;
    if (cls == ClassId::Stair && idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        const ClassSchema &stSchema = schemaFor(ClassId::Stair);
        if (!(((args.size() - idx) % 2 == 0) && stSchema.findExactNoCase(tok) != nullptr)) {
            ParsedLineSpec cand = parseLineSpec(tok, mr);
            if (cand.valid) {
                ls = keel::move(cand);
                ++idx;
            }
        }
    }

    keel::Array<NodeId> created(mr);
    if (!yArg.isEmpty()) {
        const bool yMat = (yArg.dims().rows() > 1 && yArg.dims().cols() > 1);
        if (!yMat) {
            const Value yv = flattenToRowVec(yArg, mr);
            const Value xv = hasX ? flattenToRowVec(xArg, mr) : makeRange1N(yv.numel(), mr);
            const NodeId id = scene.createChartNode(cls, axId, true);
            if (scene.hasNode(id)) {
                scene.seedProperty(id, "XData", xv, mr);
                scene.seedProperty(id, "YData", yv, mr);
                if (hasBaseValue)
                    scene.seedProperty(id, "BaseValue", Value::scalar(baseValue, mr), mr);
            }
            if (ls.valid)
                applyLineSpecToNode(scene, id, ls, mr);
            created.push_back(id);
        } else {
            const Value xv = hasX ? flattenToRowVec(xArg, mr) : makeRange1N(yArg.dims().rows(), mr);
            for (keel::usize c = 0; c < yArg.dims().cols(); ++c) {
                const NodeId id = scene.createChartNode(cls, axId, true);
                if (scene.hasNode(id)) {
                    scene.seedProperty(id, "XData", xv, mr);
                    scene.seedProperty(id, "YData", extractColAsRowVec(yArg, c, mr), mr);
                    if (hasBaseValue)
                        scene.seedProperty(id, "BaseValue", Value::scalar(baseValue, mr), mr);
                }
                if (ls.valid)
                    applyLineSpecToNode(scene, id, ls, mr);
                created.push_back(id);
            }
        }
    }
    if (idx < args.size() && !created.empty())
        applyNameValuePairsToAll(scene, created.as_ref(), args, idx, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleColumn(created.as_ref(), mr) : Value();
}

void scene_area(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ areaStairCore(ClassId::Area, a, no, o, c); }
void scene_stairs(keel::ArrayRef<Value> a, keel::usize no, keel::MutArrayRef<Value> o, CallContext &c)
{ areaStairCore(ClassId::Stair, a, no, o, c); }

void scene_errorbar(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true);

    keel::Array<const Value *> nums(mr);
    while (idx < args.size() && args[idx].isNumeric()) {
        nums.push_back(&args[idx++]);
        if (nums.size() == 6) break;
    }

    Value xd, yd, yneg, ypos, xneg, xpos;
    if (nums.size() == 2) {
        yd = flattenToRowVec(*nums[0], mr);
        xd = makeRange1N(yd.numel(), mr);
        yneg = ypos = flattenToRowVec(*nums[1], mr);
    } else if (nums.size() == 3) {
        xd = flattenToRowVec(*nums[0], mr);
        yd = flattenToRowVec(*nums[1], mr);
        yneg = ypos = flattenToRowVec(*nums[2], mr);
    } else if (nums.size() == 4) {
        xd = flattenToRowVec(*nums[0], mr);
        yd = flattenToRowVec(*nums[1], mr);
        yneg = flattenToRowVec(*nums[2], mr);
        ypos = flattenToRowVec(*nums[3], mr);
    } else if (nums.size() >= 6) {
        xd = flattenToRowVec(*nums[0], mr);
        yd = flattenToRowVec(*nums[1], mr);
        yneg = flattenToRowVec(*nums[2], mr);
        ypos = flattenToRowVec(*nums[3], mr);
        xneg = flattenToRowVec(*nums[4], mr);
        xpos = flattenToRowVec(*nums[5], mr);
    }

    const NodeId eid = scene.createChartNode(ClassId::ErrorBar, axId, true);
    if (scene.hasNode(eid)) {
        if (!xd.isEmpty()) scene.seedProperty(eid, "XData", xd, mr);
        if (!yd.isEmpty()) scene.seedProperty(eid, "YData", yd, mr);
        if (!yneg.isEmpty()) scene.seedProperty(eid, "YNegativeDelta", yneg, mr);
        if (!ypos.isEmpty()) scene.seedProperty(eid, "YPositiveDelta", ypos, mr);
        if (!xneg.isEmpty()) scene.seedProperty(eid, "XNegativeDelta", xneg, mr);
        if (!xpos.isEmpty()) scene.seedProperty(eid, "XPositiveDelta", xpos, mr);
    }
    const ClassSchema &eSchema = schemaFor(ClassId::ErrorBar);
    if (idx < args.size() && args[idx].isText()) {
        const keel::String tok = args[idx].toString();
        if (!(((args.size() - idx) % 2 == 0) && eSchema.findExactNoCase(tok) != nullptr)) {
            ParsedLineSpec ls = parseLineSpec(tok, mr);
            if (ls.valid) { applyLineSpecToNode(scene, eid, ls, mr); ++idx; }
        }
    }
    if (idx < args.size())
        applyNameValuePairs(scene, eid, args, idx, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(eid, mr) : Value();
}

// ── histogram ───────────────────────────────────────────────────────────

void scene_histogram(keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    const NodeId leadingAx = resolveLeadingAxesOpt(scene, args, idx);
    const NodeId axId = scene.prepareAxesForPlot(leadingAx, true);

    const NodeId hid = scene.createChartNode(ClassId::Histogram, axId, true);
    if (idx < args.size() && args[idx].isNumeric()) {
        if (scene.hasNode(hid))
            scene.seedProperty(hid, "Data", flattenToRowVec(args[idx++], mr), mr);
    }
    if (idx < args.size() && args[idx].isNumeric()) {
        if (args[idx].numel() == 1) {
            if (scene.hasNode(hid)) {
                scene.seedProperty(hid, "NumBins", Value::scalar(args[idx].toScalar(), mr), mr);
                scene.seedProperty(hid, "_NumBinsExplicit", Value::logicalScalar(true, mr), mr);
            }
        } else if (args[idx].numel() >= 2) {
            if (scene.hasNode(hid)) {
                scene.seedProperty(hid, "BinEdges", flattenToRowVec(args[idx], mr), mr);
                scene.seedProperty(hid, "_EdgesExplicit", Value::logicalScalar(true, mr), mr);
            }
        }
        ++idx;
    }

    if (idx < args.size())
        applyNameValuePairs(scene, hid, args, idx, mr);
    scene.recomputeHistogramBins(hid, mr);
    scene.recomputeAxesAutoLimits(axId, mr);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(hid, mr) : Value();
}


constexpr SceneBuiltinEntry kEntries[] = {
    {"contour", "contour",      &scene_contour},
    {"contour", "contourf",     &scene_contourf},
    {"contour", "contour3",     &scene_contour3},
    {"line",    "stem",         &scene_stem},
    {"line",    "stem3",        &scene_stem3},
    {"line",    "stairs",       &scene_stairs},
    {"line",    "area",         &scene_area},
    {"line",    "errorbar",     &scene_errorbar},
    {"bar",     "histogram",    &scene_histogram},
};

} // anonymous namespace

void registerChartsContourStemHist(Engine &engine)
{
    registerSceneEntries(engine, kEntries);
}

} // namespace numkit::gfx::detail
