// src/bridge/bridge_props.cpp
// Shared scene property extraction helpers (RGB, vectors/matrices, text, limits, fonts).
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include "bridge/bridge_internal.hpp"
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>
#include <numkit/value/string_ops.hpp>

namespace numkit::gfx::detail {

bool extractRgb(const Value &v, RenderRgb &out) noexcept
{
    if (!v.isNumeric() || v.isComplex() || v.numel() < 3)
        return false;
    auto c255 = [](keel::f64 d) -> keel::u8 {
        if (!keel::is_finite(d) || d <= 0.0) return 0u;
        if (d >= 1.0) return 255u;
        return keel::as<keel::u8>(keel::round_i64(d * 255.0));
    };
    keel::ArenaTemp scratch = keel::get_scratch();
    const keel::ArrayRef<keel::f64> dv = coerce::viewDouble(v, scratch);
    out = RenderRgb(c255(dv[0]), c255(dv[1]), c255(dv[2]));
    return true;
}

keel::Array<keel::f64> extractVec1D(const Value &v)
{
    if (!v.isNumeric() || v.isEmpty())
        return {};
    return coerce::toDoubleArray(v);
}

void extractMat2DRowMajor(const Value &m, keel::Array<keel::f64> &out,
                          keel::usize &rows, keel::usize &cols)
{
    out.clear();
    rows = 0;
    cols = 0;
    if (!m.isNumeric() || m.isEmpty())
        return;
    rows = m.dims().rows();
    cols = m.dims().cols();
    if (rows == 0 || cols == 0)
        return;
    out.resize(rows * cols);
    auto scratch = keel::get_scratch();
    const auto mv = coerce::viewDouble(m, scratch);
    for (keel::usize r = 0; r < rows; ++r) {
        for (keel::usize c = 0; c < cols; ++c)
            out[r * cols + c] = mv[r + c * rows];
    }
}

RenderLineStyle parseLineStyleStr(keel::StringRef ls) noexcept
{
    if (ls == "--") return RenderLineStyle::Dashed;
    if (ls == ":")  return RenderLineStyle::Dotted;
    if (ls == "-.") return RenderLineStyle::DashDot;
    if (asciiEqualNoCase(ls, "none")) return RenderLineStyle::None;
    return RenderLineStyle::Solid;
}

keel::Array<keel::String> extractStringList(const Value &v)
{
    keel::Array<keel::String> out;
    if (v.isEmpty())
        return out;
    if (v.isCell()) {
        out.reserve(v.numel());
        for (keel::usize i = 0; i < v.numel(); ++i)
            out.push_back(cells::at(v, i).toString());
    } else if (v.isText()) {
        out.push_back(v.toString());
    }
    return out;
}

keel::String extractMultilineText(const Value &v)
{
    if (v.isEmpty())
        return {};
    if (v.isCell()) {
        keel::String out;
        for (keel::usize i = 0; i < v.numel(); ++i) {
            if (i > 0) out.push_back('\n');
            out.append(extractMultilineText(cells::at(v, i)));
        }
        return out;
    }
    if (v.isString()) {
        if (v.numel() <= 1) return v.toString();
        keel::String out;
        for (keel::usize i = 0; i < v.numel(); ++i) {
            if (i > 0) out.push_back('\n');
            out.append(strings::elemRef(v, i));
        }
        return out;
    }
    if (v.isChar() && v.dims().rows() > 1) {
        const keel::usize nr = v.dims().rows();
        const keel::usize nc = v.dims().cols();
        const keel::StringRef data(v.data<char>(), v.numel());
        keel::String out;
        for (keel::usize r = 0; r < nr; ++r) {
            if (r > 0) out.push_back('\n');
            keel::String row;
            row.reserve(nc);
            for (keel::usize c = 0; c < nc; ++c) row.push_back(data[r + c * nr]);
            while (!row.empty() && row.back() == ' ') row.pop_back();
            out.append(row);
        }
        return out;
    }
    return v.toString();
}

void extractLimitPair(const GraphicsScene &scene, NodeId id, keel::StringRef prop,
                      keel::Allocator *mr, bool &hasOut, keel::f64 &loOut, keel::f64 &hiOut)
{
    if (!scene.hasProperty(id, prop))
        return;
    const Value lv = scene.getProperty(id, prop, mr);
    if (!lv.isNumeric() || lv.numel() < 2)
        return;
    keel::ArenaTemp scratch = keel::get_scratch(mr);
    const keel::ArrayRef<keel::f64> lvv = coerce::viewDouble(lv, scratch);
    const keel::f64 lo = lvv[0];
    const keel::f64 hi = lvv[1];
    if (keel::is_finite(lo) && keel::is_finite(hi) && hi > lo) {
        hasOut = true;
        loOut = lo;
        hiOut = hi;
    }
}

keel::f64 bridgeFontSizeInPoints(const GraphicsScene &scene, NodeId id,
                                 keel::f64 containerHeightPt, keel::Allocator *mr)
{
    if (!scene.hasProperty(id, "FontSize"))
        return 10.0;
    const keel::f64 raw = scene.getProperty(id, "FontSize", mr).toScalar();
    if (!keel::is_finite(raw) || !(raw > 0.0))
        return 10.0;
    if (!scene.hasProperty(id, "FontUnits"))
        return raw;
    const keel::String units = scene.getProperty(id, "FontUnits", mr).toString();
    if (asciiEqualNoCase(units, "pixels"))
        return raw * (72.0 / 96.0);
    if (asciiEqualNoCase(units, "inches"))
        return raw * 72.0;
    if (asciiEqualNoCase(units, "centimeters"))
        return raw * (72.0 / 2.54);
    if (asciiEqualNoCase(units, "normalized"))
        return raw * (containerHeightPt > 0.0 ? containerHeightPt : 315.0);
    return raw;
}

void projectFontStyle(const GraphicsScene &scene, NodeId id,
                      keel::f64 containerHeightPt, RenderFontStyle &dst,
                      keel::Allocator *mr)
{
    if (!scene.hasNode(id))
        return;
    dst.hasCustom = true;
    dst.sizePt = bridgeFontSizeInPoints(scene, id, containerHeightPt, mr);
    if (scene.hasProperty(id, "FontName"))
        dst.family = scene.getProperty(id, "FontName", mr).toString();
    if (scene.hasProperty(id, "FontWeight"))
        dst.bold = asciiEqualNoCase(scene.getProperty(id, "FontWeight", mr).toString(), "bold");
    if (scene.hasProperty(id, "FontAngle"))
        dst.italic = asciiEqualNoCase(scene.getProperty(id, "FontAngle", mr).toString(), "italic");
}

} // namespace numkit::gfx::detail
