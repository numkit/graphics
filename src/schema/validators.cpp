// src/graphics/property_validators.cpp
//
// Handle Graphics property value parsers and schema validators.

#include <keel/arena.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/number.h>
#include <keel/optional.h>
#include <keel/ref.h>
#include <keel/string.h>
#include <keel/utf8.h>

#include <numkit/graphics/property_schema.hpp>
#include <numkit/value/error.hpp>
#include <numkit/value/cell_ops.hpp>
#include <numkit/value/coercions.hpp>

namespace numkit::gfx {

namespace {

bool parseHexDigit(char c, keel::u32 &out) noexcept
{
    if (c >= '0' && c <= '9') { out = keel::as<keel::u32>(c - '0'); return true; }
    if (c >= 'a' && c <= 'f') { out = keel::as<keel::u32>(c - 'a' + 10); return true; }
    if (c >= 'A' && c <= 'F') { out = keel::as<keel::u32>(c - 'A' + 10); return true; }
    return false;
}

Value makeRgb(keel::f64 r, keel::f64 g, keel::f64 b, keel::Allocator *mr)
{
    Value out = Value::matrix(1, 3, ValueType::DOUBLE, mr);
    out.dataMut<keel::f64>()[0] = r;
    out.dataMut<keel::f64>()[1] = g;
    out.dataMut<keel::f64>()[2] = b;
    return out;
}

} // anonymous namespace

keel::String parseOnOff(const Value &v, keel::StringRef propName)
{
    if (v.isLogical() && v.numel() == 1)
        return keel::String::from(v.logicalSpan().data()[0] != 0 ? "on" : "off");
    if (v.isNumeric() && !v.isComplex() && v.numel() == 1) {
        const keel::f64 d = v.toScalar();
        if (d == 1.0) return keel::String::from("on");
        if (d == 0.0) return keel::String::from("off");
    }
    if (v.isText()) {
        const keel::String s = v.toString();
        if (asciiEqualNoCase(s, "on"))  return keel::String::from("on");
        if (asciiEqualNoCase(s, "off")) return keel::String::from("off");
    }
    auto msg = keel::format("Property '{}' must be 'on', 'off', true, or false.", propName);
    throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidOnOff");
}

Value parseColorSpec(const Value &v, bool allowNone, bool allowAuto,
                     keel::StringRef propName, keel::Allocator *mr)
{
    if (v.isNumeric() && !v.isComplex()) {
        if (v.numel() != 3 && v.numel() != 4) {
            auto msg = keel::format("Property '{}' RGB triplet must have 3 elements in [0, 1].", propName);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidColor");
        }
        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const keel::ArrayRef<keel::f64> dv = coerce::viewDouble(v, scratch);
        const keel::f64 r = dv[0];
        const keel::f64 g = dv[1];
        const keel::f64 b = dv[2];
        const keel::f64 a = (v.numel() == 4) ? dv[3] : 1.0;
        if (!keel::is_finite(r) || !keel::is_finite(g) || !keel::is_finite(b) || !keel::is_finite(a)
            || r < 0.0 || r > 1.0 || g < 0.0 || g > 1.0 || b < 0.0 || b > 1.0 || a < 0.0 || a > 1.0) {
            auto msg = keel::format("Property '{}' RGB values must be in range [0, 1].", propName);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidColor");
        }
        return makeRgb(r, g, b, mr);
    }
    if (v.isText()) {
        const keel::String s = v.toString();
        if (allowNone && asciiEqualNoCase(s, "none"))
            return Value::fromString("none", mr);
        if (allowAuto && asciiEqualNoCase(s, "auto"))
            return Value::fromString("auto", mr);
        // Named color specs
        if (asciiEqualNoCase(s, "r") || asciiEqualNoCase(s, "red"))     return makeRgb(1.0, 0.0, 0.0, mr);
        if (asciiEqualNoCase(s, "g") || asciiEqualNoCase(s, "green"))   return makeRgb(0.0, 1.0, 0.0, mr);
        if (asciiEqualNoCase(s, "b") || asciiEqualNoCase(s, "blue"))    return makeRgb(0.0, 0.0, 1.0, mr);
        if (asciiEqualNoCase(s, "c") || asciiEqualNoCase(s, "cyan"))    return makeRgb(0.0, 1.0, 1.0, mr);
        if (asciiEqualNoCase(s, "m") || asciiEqualNoCase(s, "magenta")) return makeRgb(1.0, 0.0, 1.0, mr);
        if (asciiEqualNoCase(s, "y") || asciiEqualNoCase(s, "yellow"))  return makeRgb(1.0, 1.0, 0.0, mr);
        if (asciiEqualNoCase(s, "k") || asciiEqualNoCase(s, "black"))   return makeRgb(0.0, 0.0, 0.0, mr);
        if (asciiEqualNoCase(s, "w") || asciiEqualNoCase(s, "white"))   return makeRgb(1.0, 1.0, 1.0, mr);
        // Hex color specs: '#RGB' or '#RRGGBB'
        if (s.size() == 4 && s[0] == '#') {
            keel::u32 r = 0, g = 0, b = 0;
            if (parseHexDigit(s[1], r) && parseHexDigit(s[2], g) && parseHexDigit(s[3], b)) {
                return makeRgb(keel::as<keel::f64>(r * 17u) / 255.0,
                               keel::as<keel::f64>(g * 17u) / 255.0,
                               keel::as<keel::f64>(b * 17u) / 255.0, mr);
            }
        }
        if (s.size() == 7 && s[0] == '#') {
            keel::u32 r1 = 0, r2 = 0, g1 = 0, g2 = 0, b1 = 0, b2 = 0;
            if (parseHexDigit(s[1], r1) && parseHexDigit(s[2], r2)
                && parseHexDigit(s[3], g1) && parseHexDigit(s[4], g2)
                && parseHexDigit(s[5], b1) && parseHexDigit(s[6], b2)) {
                return makeRgb(keel::as<keel::f64>(r1 * 16u + r2) / 255.0,
                               keel::as<keel::f64>(g1 * 16u + g2) / 255.0,
                               keel::as<keel::f64>(b1 * 16u + b2) / 255.0, mr);
            }
        }
        // Bracketed RGB triplet string: '[r, g, b]' or '[r g b]'
        {
            keel::StringRef tr = s.as_ref();
            while (!tr.empty() && keel::is_ascii_space(tr[0])) tr = tr.substr(1);
            while (!tr.empty() && keel::is_ascii_space(tr[tr.size() - 1])) tr = tr.substr(0, tr.size() - 1);
            if (tr.size() >= 3 && tr[0] == '[' && tr[tr.size() - 1] == ']') {
                keel::StringRef inner = tr.substr(1, tr.size() - 2);
                keel::f64 vals[4] = {0.0, 0.0, 0.0, 1.0};
                keel::usize nVals = 0;
                bool ok = true;
                keel::usize p = 0;
                while (p < inner.size()) {
                    while (p < inner.size() && (keel::is_ascii_space(inner[p]) || inner[p] == ',')) ++p;
                    if (p >= inner.size()) break;
                    keel::usize q = p;
                    while (q < inner.size() && !keel::is_ascii_space(inner[q]) && inner[q] != ',') ++q;
                    if (nVals >= 4) { ok = false; break; }
                    auto parsed = keel::parse_f64(inner.substr(p, q - p));
                    if (!parsed.is_ok()) { ok = false; break; }
                    vals[nVals++] = parsed.value();
                    p = q;
                }
                if (ok && (nVals == 3 || nVals == 4)) {
                    const keel::f64 r = vals[0], g = vals[1], b = vals[2], a = vals[3];
                    if (keel::is_finite(r) && keel::is_finite(g) && keel::is_finite(b) && keel::is_finite(a)
                        && r >= 0.0 && r <= 1.0 && g >= 0.0 && g <= 1.0
                        && b >= 0.0 && b <= 1.0 && a >= 0.0 && a <= 1.0) {
                        return makeRgb(r, g, b, mr);
                    }
                }
            }
        }
    }
    auto msg = keel::format("Property '{}' requires an RGB triplet, color name, or hexadecimal color code.", propName);
    throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidColor");
}

keel::String matchEnumChoice(const Value &v,
                             keel::ArrayRef<keel::StringRef> choices,
                             keel::StringRef propName)
{
    if (!v.isText()) {
        auto msg = keel::format("Property '{}' requires a character vector or string scalar.", propName);
        throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidEnum");
    }
    keel::String s = v.toString();
    // Legacy short compass aliases for Location (Legend / ColorBar).
    if (propName == "Location") {
        struct Alias { keel::StringRef abbr; keel::StringRef full; };
        static constexpr Alias kLocAliases[] = {
            {"n", "north"}, {"s", "south"}, {"e", "east"}, {"w", "west"},
            {"ne", "northeast"}, {"nw", "northwest"}, {"se", "southeast"}, {"sw", "southwest"},
            {"no", "northoutside"}, {"so", "southoutside"}, {"eo", "eastoutside"}, {"wo", "westoutside"},
            {"neo", "northeastoutside"}, {"nwo", "northwestoutside"},
            {"seo", "southeastoutside"}, {"swo", "southwestoutside"},
        };
        for (const auto &a : kLocAliases) {
            if (asciiEqualNoCase(s, a.abbr)) {
                s = keel::String::from(a.full);
                break;
            }
        }
    }
    // 1. Exact case-insensitive match
    for (keel::StringRef choice : choices) {
        if (asciiEqualNoCase(choice, s))
            return keel::String::from(choice);
    }
    // 2. Unique prefix match
    keel::Optional<keel::StringRef> hit;
    for (keel::StringRef choice : choices) {
        if (asciiStartsWithNoCase(choice, s)) {
            if (hit.has_value()) {
                auto msg = keel::format("Property '{}' value '{}' is ambiguous.", propName, s);
                throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:AmbiguousEnum");
            }
            hit = choice;
        }
    }
    if (hit.has_value())
        return keel::String::from(*hit);

    auto msg = keel::format("Invalid value '{}' for enumerated property '{}'.", s, propName);
    throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidEnum");
}

Value validatePropValue(const PropertySpec &spec, const Value &v, keel::Allocator *mr)
{
    switch (spec.kind) {
    case PropKind::DoubleScalar: {
        if (v.isText() && spec.enumCount > 0 && spec.enumChoices != nullptr) {
            keel::String s = matchEnumChoice(v, {spec.enumChoices, spec.enumCount}, spec.name);
            return Value::fromString(s, mr);
        }
        if (!v.isNumeric() || v.isComplex() || v.numel() != 1) {
            auto msg = keel::format("Property '{}' must be a real numeric scalar.", spec.name);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidScalar");
        }
        return Value::scalar(v.toScalar(), mr);
    }
    case PropKind::DoubleVec: {
        if (!v.isNumeric() || v.isComplex() || (spec.vecLen > 0 && v.numel() != spec.vecLen)) {
            auto msg = keel::format("Property '{}' must be a real numeric vector of length {}.",
                                    spec.name, spec.vecLen);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidVector");
        }
        const keel::usize n = v.numel();
        Value out = Value::matrix(1, n, ValueType::DOUBLE, mr);
        coerce::copyAsDouble(v, out.dataMut<keel::f64>());
        return out;
    }
    case PropKind::DoubleMatrix: {
        if (!v.isNumeric() || v.isComplex() || v.dims().ndim() > 2) {
            auto msg = keel::format("Property '{}' must be a 2-D real numeric matrix.", spec.name);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidMatrix");
        }
        if (keel::StringRef(spec.name) == "Colormap" && v.dims().cols() != 3) {
            throw Error("Colormap must be an M-by-3 matrix with values in [0, 1].",
                        0, 0, "set", "", "numkit:graphics:InvalidColormap");
        }
        if (keel::StringRef(spec.name) == "PointerShapeCData"
            && (v.dims().rows() != 16 || v.dims().cols() != 16)) {
            throw Error("PointerShapeCData must be a 16-by-16 matrix.",
                        0, 0, "set", "", "numkit:graphics:InvalidMatrix");
        }
        if (keel::StringRef(spec.name) == "Matrix") {
            if (v.dims().rows() != 4 || v.dims().cols() != 4) {
                throw Error("Matrix must be a 4-by-4 finite real matrix.",
                            0, 0, "set", "", "numkit:graphics:InvalidMatrix");
            }
            Value out = Value::matrix(4, 4, ValueType::DOUBLE, mr);
            coerce::copyAsDouble(v, out.dataMut<keel::f64>());
            const keel::f64 *d = out.data<keel::f64>();
            for (keel::usize k = 0; k < 16; ++k) {
                if (!keel::is_finite(d[k])) {
                    throw Error("Matrix must contain finite values.",
                                0, 0, "set", "", "numkit:graphics:InvalidMatrix");
                }
            }
            return out;
        }
        if (v.type() == ValueType::DOUBLE)
            return v;
        const keel::usize r = v.dims().rows();
        const keel::usize c = v.dims().cols();
        Value out = Value::matrix(r, c, ValueType::DOUBLE, mr);
        coerce::copyAsDouble(v, out.dataMut<keel::f64>());
        return out;
    }
    case PropKind::DoubleArray: {
        if (v.isLogical()) {
            if (keel::StringRef(spec.name) == "CData"
                || keel::StringRef(spec.name) == "AlphaData")
                return v;
            const keel::usize n = v.numel();
            Value out = Value::matrixUninit(v.dims().rows(), v.dims().cols(), ValueType::DOUBLE, mr);
            const keel::u8 *src = v.logicalSpan().data();
            keel::f64 *dst = out.dataMut<keel::f64>();
            for (keel::usize i = 0; i < n; ++i)
                dst[i] = keel::as<keel::f64>(src[i]);
            return out;
        }
        if (!v.isNumeric() || v.isComplex()) {
            auto msg = keel::format("Property '{}' must be a real numeric array.", spec.name);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidArray");
        }
        if (v.type() == ValueType::DOUBLE)
            return v;
        if (keel::StringRef(spec.name) == "CData" && v.dims().ndim() >= 3)
            return v;
        Value out = Value::matrixUninit(v.dims().rows(), v.dims().cols(), ValueType::DOUBLE, mr);
        coerce::copyAsDouble(v, out.dataMut<keel::f64>());
        return out;
    }
    case PropKind::LogicalScalar: {
        if (v.isLogical() && v.numel() == 1)
            return Value::logicalScalar(v.logicalSpan().data()[0] != 0, mr);
        if (v.isNumeric() && !v.isComplex() && v.numel() == 1) {
            const keel::f64 d = v.toScalar();
            if (d == 1.0) return Value::logicalScalar(true, mr);
            if (d == 0.0) return Value::logicalScalar(false, mr);
        }
        auto msg = keel::format("Property '{}' must be a scalar logical (true/false or 1/0).", spec.name);
        throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidLogical");
    }
    case PropKind::OnOff: {
        keel::String s = parseOnOff(v, spec.name);
        return Value::fromString(s, mr);
    }
    case PropKind::Enum: {
        keel::String s = matchEnumChoice(v, {spec.enumChoices, spec.enumCount}, spec.name);
        return Value::fromString(s, mr);
    }
    case PropKind::ColorSpec:
    case PropKind::ColorOrNone:
    case PropKind::ColorOrAuto:
    case PropKind::ColorOrAutoNone: {
        if (v.isText() && spec.enumCount > 0 && spec.enumChoices != nullptr) {
            const keel::String s = v.toString();
            for (keel::usize i = 0; i < spec.enumCount; ++i) {
                if (asciiEqualNoCase(spec.enumChoices[i], s))
                    return Value::fromString(spec.enumChoices[i], mr);
            }
        }
        const bool allowNone = (spec.kind == PropKind::ColorOrNone || spec.kind == PropKind::ColorOrAutoNone);
        const bool allowAuto = (spec.kind == PropKind::ColorOrAuto || spec.kind == PropKind::ColorOrAutoNone);
        return parseColorSpec(v, allowNone, allowAuto, spec.name, mr);
    }
    case PropKind::String: {
        if (v.isEmpty() && v.isNumeric())
            return Value::fromString("", mr);
        if (!v.isText()) {
            auto msg = keel::format("Property '{}' must be text (char vector or string).", spec.name);
            throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidString");
        }
        return Value::fromString(v.toString(), mr);
    }
    case PropKind::StringOrCellStr: {
        if (v.isText() || v.isCell())
            return v;
        if (v.isEmpty() && v.isNumeric())
            return Value::fromString("", mr);
        if (v.isNumeric() && !v.isComplex()) {
            const keel::usize n = v.numel();
            Value cell = cells::create(n, 1, mr);
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const keel::ArrayRef<keel::f64> dv = coerce::viewDouble(v, scratch);
            for (keel::usize i = 0; i < n; ++i) {
                keel::String s = keel::format("{:.6g}", dv[i]);
                cells::atMut(cell, i) = Value::fromString(s, mr);
            }
            return cell;
        }
        auto msg = keel::format("Property '{}' must be text or a cell array of character vectors.", spec.name);
        throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidString");
    }
    case PropKind::Callback: {
        if (v.isEmpty() && (v.isNumeric() || v.isChar() || v.isCell()))
            return Value::fromString("", mr);
        if (v.isText())
            return Value::fromString(v.toString(), mr);
        if (v.isFuncHandle() || v.isCell())
            return v;
        auto msg = keel::format("Property '{}' must be a function handle, cell array, or character vector.", spec.name);
        throw Error(msg.c_str(), 0, 0, "set", "", "numkit:graphics:InvalidCallback");
    }
    case PropKind::Handle:
    case PropKind::HandleArray:
    case PropKind::Theme:
    case PropKind::Any:
        return v;
    }
    return v;
}

bool lookupPaperSizeInches(keel::StringRef paperType, keel::f64 &widthOut, keel::f64 &heightOut) noexcept
{
    struct PaperDim { keel::StringRef name; keel::f64 w; keel::f64 h; };
    static constexpr PaperDim kPapers[] = {
        {"usletter", 8.5, 11.0},
        {"uslegal",  8.5, 14.0},
        {"tabloid",  11.0, 17.0},
        {"A0",       33.11023622047244, 46.811023622047244},
        {"A1",       23.38582677165354, 33.11023622047244},
        {"A2",       16.53543307086614, 23.38582677165354},
        {"A3",       11.69291338582677, 16.53543307086614},
        {"A4",       8.26771653543307,  11.69291338582677},
        {"A5",       5.826771653543307, 8.26771653543307},
        {"B0",       39.37007874015748, 55.66929133858268},
        {"B1",       27.83464566929134, 39.37007874015748},
        {"B2",       19.68503937007874, 27.83464566929134},
        {"B3",       13.89763779527559, 19.68503937007874},
        {"B4",       9.84251968503937,  13.89763779527559},
        {"B5",       6.929133858267717, 9.84251968503937},
        {"A",        8.5, 11.0},
        {"B",        11.0, 17.0},
        {"C",        17.0, 22.0},
        {"D",        22.0, 34.0},
        {"E",        34.0, 44.0},
        {"arch-A",   9.0, 12.0},
        {"arch-B",   12.0, 18.0},
        {"arch-C",   18.0, 24.0},
        {"arch-D",   24.0, 36.0},
        {"arch-E",   36.0, 48.0},
    };
    for (const auto &p : kPapers) {
        if (asciiEqualNoCase(p.name, paperType)) {
            widthOut = p.w;
            heightOut = p.h;
            return true;
        }
    }
    return false;
}


} // namespace numkit::gfx
