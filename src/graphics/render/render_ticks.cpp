// src/graphics/render/render_ticks.cpp
#include "render/render_internal.hpp"

#include <keel/algo.h>
#include <keel/math.h>
#include <keel/number.h>
#include <keel/utf8.h>
#include <keel/array.h>

namespace numkit::figrender {

namespace {

keel::f64 ceilNice125(keel::f64 raw) noexcept
{
    if (!(raw > 0.0) || !keel::is_finite(raw))
        return 1.0;
    const keel::f64 p10 = keel::pow(10.0, keel::floor(keel::log10(raw)));
    const keel::f64 norm = raw / p10;
    const keel::f64 mult = (norm <= 1.0 + 1e-9) ? 1.0
                         : (norm <= 2.0 + 1e-9) ? 2.0
                         : (norm <= 5.0 + 1e-9) ? 5.0
                                                : 10.0;
    return mult * p10;
}

keel::f64 nextNice125(keel::f64 step) noexcept
{
    if (!(step > 0.0) || !keel::is_finite(step))
        return 1.0;
    const keel::f64 p10 = keel::pow(10.0, keel::floor(keel::log10(step) + 1e-12));
    const keel::f64 norm = step / p10;
    if (norm < 1.5) return 2.0 * p10;
    if (norm < 3.5) return 5.0 * p10;
    return 10.0 * p10;
}

keel::Array<keel::f64> generateTicksForStep(keel::f64 mn, keel::f64 mx, keel::f64 step)
{
    keel::Array<keel::f64> major;
    if (!(mx > mn) || !(step > 0.0) || !keel::is_finite(step)) {
        major.push_back(mn);
        return major;
    }
    const keel::f64 start = keel::ceil(mn / step - 1e-9) * step;
    for (keel::f64 v = start; v <= mx + step * 1e-9 && major.size() < 64; v += step) {
        const keel::f64 snapped = (keel::abs(v) < step * 1e-10) ? 0.0 : v;
        char buf[64];
        keel::StringRef s = keel::format_f64_fixed_to(snapped, 6, buf);
        if (s.size() > 12)
            s = s.substr(0, 12);
        auto parsed = keel::parse_f64(s);
        major.push_back(parsed.is_ok() ? parsed.value() : snapped);
    }
    return major;
}

} // anonymous namespace

keel::Array<keel::f64> niceTicks(keel::f64 mn, keel::f64 mx, keel::i32 target)
{
    keel::Array<keel::f64> major;
    const keel::f64 range = mx - mn;
    if (!(range > 0.0)) {
        major.push_back(mn);
        return major;
    }
    const keel::f64 rough = range / keel::as<keel::f64>(target);
    const keel::f64 pow10 = keel::pow(10.0, keel::floor(keel::log10(rough)));
    const keel::f64 norm = rough / pow10;
    const keel::f64 step = norm <= 1.0 ? pow10
                         : norm <= 2.0 ? 2.0 * pow10
                         : norm <= 5.0 ? 5.0 * pow10 : 10.0 * pow10;
    for (keel::f64 v = keel::ceil(mn / step - 1e-9) * step; v <= mx + step * 1e-9; v += step) {
        const keel::f64 snapped = (keel::abs(v) < step * 1e-10) ? 0.0 : v;
        char buf[64];
        keel::StringRef s = keel::format_f64_fixed_to(snapped, 6, buf);
        if (s.size() > 12)
            s = s.substr(0, 12);
        auto parsed = keel::parse_f64(s);
        major.push_back(parsed.is_ok() ? parsed.value() : snapped);
    }
    return major;
}


keel::f64 niceTickStepForAxis(keel::f64 mn, keel::f64 mx, keel::f64 axisPt, bool isHorizontal) noexcept
{
    const keel::f64 span = mx - mn;
    if (!(span > 0.0) || !keel::is_finite(span))
        return 0.2;
    const keel::f64 lenPt = (axisPt > 0.0 && keel::is_finite(axisPt))
                                ? axisPt
                                : (isHorizontal ? 434.0 : 342.0);
    const keel::f64 minPx = isHorizontal ? 42.0 : 24.0;
    const keel::f64 maxIntervals = keel::clamp(lenPt / minPx, 2.0, 10.0);
    keel::f64 step = ceilNice125(span / maxIntervals);

    if (isHorizontal) {
        // Avoid cramped horizontal labels (e.g. "-0.5" on a narrow square box)
        // when the next coarser nice step still covers the axis cleanly.
        const auto ticks = generateTicksForStep(mn, mx, step);
        keel::usize maxChars = 1;
        for (keel::f64 tv : ticks) {
            const keel::String lbl = tickLabel(tv);
            if (lbl.size() > maxChars)
                maxChars = lbl.size();
        }
        const keel::f64 pxPerStep = lenPt * (step / span);
        const keel::f64 minLabelPitch = keel::max(42.0, keel::as<keel::f64>(maxChars) * 6.5 + 22.0);
        if (pxPerStep < minLabelPitch) {
            const keel::f64 coarser = nextNice125(step);
            const auto cticks = generateTicksForStep(mn, mx, coarser);
            if (cticks.size() >= 3 && (cticks.back() - cticks.front()) >= 0.85 * span)
                step = coarser;
        }
    }
    return step;
}

keel::Array<keel::f64> niceTicksForAxis(keel::f64 mn, keel::f64 mx, keel::f64 axisPt, bool isHorizontal)
{
    if (!(mx > mn) || !keel::is_finite(mn) || !keel::is_finite(mx)) {
        keel::Array<keel::f64> out;
        if (keel::is_finite(mn))
            out.push_back(mn);
        return out;
    }
    const keel::f64 step = niceTickStepForAxis(mn, mx, axisPt, isHorizontal);
    return generateTicksForStep(mn, mx, step);
}

keel::f64 projected3dAxisPt(keel::f64 plotWPt, keel::f64 plotHPt,
                            keel::f64 azDeg, keel::f64 elDeg, char axisChar) noexcept
{
    const keel::f64 w = (plotWPt > 0.0 && keel::is_finite(plotWPt)) ? plotWPt : 434.0;
    const keel::f64 h = (plotHPt > 0.0 && keel::is_finite(plotHPt)) ? plotHPt : 342.0;
    const keel::f64 az = azDeg * (keel::kPi / 180.0);
    const keel::f64 el = elDeg * (keel::kPi / 180.0);
    const keel::f64 cAz = keel::abs(keel::cos(az));
    const keel::f64 sAz = keel::abs(keel::sin(az));
    const keel::f64 cEl = keel::abs(keel::cos(el));
    const keel::f64 sEl = keel::abs(keel::sin(el));
    const keel::f64 spanX = keel::max(1e-6, cAz + sAz);
    const keel::f64 spanY = keel::max(1e-6, (cAz + sAz) * sEl + cEl);
    const keel::f64 scX = w / spanX;
    const keel::f64 scY = h / spanY;
    if (axisChar == 'z' || axisChar == 'Z')
        return keel::max(56.0, cEl * scY);
    const keel::f64 dx = ((axisChar == 'x' || axisChar == 'X') ? cAz : sAz) * scX;
    const keel::f64 dy = ((axisChar == 'x' || axisChar == 'X') ? sAz : cAz) * sEl * scY;
    const keel::f64 maxIntervals = keel::clamp(keel::max(dx / 52.0, dy / 22.0), 2.0, 8.0);
    return maxIntervals * 24.0;
}

keel::Array<keel::f64> logTicks(keel::f64 mn, keel::f64 mx)
{
    keel::Array<keel::f64> major;
    if (!(mn > 0.0) || !(mx > mn))
        return major;
    const keel::i32 lmin = keel::as<keel::i32>(keel::floor(keel::log10(mn)));
    const keel::i32 lmax = keel::as<keel::i32>(keel::ceil(keel::log10(mx)));
    for (keel::i32 p = lmin; p <= lmax; ++p) {
        const keel::f64 base = keel::pow(10.0, keel::as<keel::f64>(p));
        if (base >= mn && base <= mx)
            major.push_back(base);
    }
    return major;
}

keel::String tickLabel(keel::f64 v)
{
    if (v == 0.0)
        return keel::String::from("0");
    char buf[32];
    keel::String s = keel::String::from(keel::format_f64_general_to(v, 6, buf));
    const keel::usize e = s.find('e');
    if (e != keel::kInvalidIndex) {
        const keel::StringRef mantRef = s.substr(0, e);
        const keel::StringRef expRef = s.substr(e + 1);
        const bool neg = !expRef.empty() && expRef[0] == '-';
        keel::usize k = 0;
        while (k < expRef.size() && (expRef[k] == '+' || expRef[k] == '-'))
            ++k;
        while (k + 1 < expRef.size() && expRef[k] == '0')
            ++k;
        keel::usize mlen = mantRef.size();
        if (mlen > 1 && mantRef[mlen - 1] == '0' && mantRef.find('.') != keel::kInvalidIndex) {
            while (mlen > 0 && mantRef[mlen - 1] == '0')
                --mlen;
        }
        if (mlen > 0 && mantRef[mlen - 1] == '.')
            --mlen;
        keel::String out;
        out.append(mantRef.substr(0, mlen));
        out.push_back('e');
        if (neg)
            out.push_back('-');
        out.append(expRef.substr(k));
        return out;
    }
    if (s.find('.') != keel::kInvalidIndex) {
        while (!s.empty() && s.back() == '0')
            s.pop_back();
        if (!s.empty() && s.back() == '.')
            s.pop_back();
    }
    return s;
}


namespace detail {

keel::String formatTickSpec(keel::StringRef fmt, keel::f64 v)
{
    keel::String out;
    for (keel::usize i = 0; i < fmt.size(); ++i) {
        if (fmt[i] != '%') {
            out.push_back(fmt[i]);
            continue;
        }
        if (i + 1 < fmt.size() && fmt[i + 1] == '%') {
            out.push_back('%');
            ++i;
            continue;
        }
        ++i;
        while (i < fmt.size() && (fmt[i] == '-' || fmt[i] == '+' || fmt[i] == ' '
                                  || fmt[i] == '#' || fmt[i] == '0'))
            ++i;
        while (i < fmt.size() && fmt[i] >= '0' && fmt[i] <= '9')
            ++i;
        keel::i32 prec = -1;
        if (i < fmt.size() && fmt[i] == '.') {
            ++i;
            prec = 0;
            while (i < fmt.size() && fmt[i] >= '0' && fmt[i] <= '9') {
                prec = prec * 10 + (fmt[i] - '0');
                ++i;
            }
        }
        if (i >= fmt.size()) break;
        const char sp = fmt[i];
        char b[64];
        if (sp == 'f' || sp == 'F')
            out.append(keel::format_f64_fixed_to(v, prec >= 0 ? prec : 6, b));
        else if (sp == 'e' || sp == 'E')
            out.append(keel::format_f64_scientific_to(v, prec >= 0 ? prec : 6, sp == 'E', b));
        else if (sp == 'g' || sp == 'G')
            out.append(keel::format_f64_general_to(v, prec >= 0 ? prec : 6, sp == 'G', b));
        else if (sp == 'd' || sp == 'i' || sp == 'u')
            out.append(keel::format_i64_to(keel::as<keel::i64>(keel::round(v)), b));
        else
            out.append(keel::format_f64_general_to(v, 6, b));
    }
    return out;
}

void dataRange(keel::ArrayRef<keel::f64> v, keel::f64 &lo, keel::f64 &hi) noexcept
{
    lo = +keel::kInf;
    hi = -keel::kInf;
    for (keel::f64 x : v) {
        if (keel::is_finite(x)) {
            lo = keel::min(lo, x);
            hi = keel::max(hi, x);
        }
    }
}

void imageEdges(keel::ArrayRef<keel::f64> v, keel::usize cells,
                keel::f64 &e0, keel::f64 &e1, keel::f64 &pad) noexcept
{
    if (v.size() < 2 || cells == 0) {
        e0 = 0.5;
        e1 = cells > 0 ? keel::as<keel::f64>(cells) + 0.5 : 1.5;
        pad = 0.5;
        return;
    }
    const keel::f64 span = v.back() - v.front();
    if (v.size() == cells + 1) {
        e0 = v.front();
        e1 = v.back();
    } else {
        const keel::f64 sp = cells > 1 ? span / keel::as<keel::f64>(cells - 1)
                                       : (span > 0.0 ? span : 1.0);
        e0 = v.front() - sp * 0.5;
        e1 = v.back() + sp * 0.5;
    }
    pad = cells > 1 ? span / (2.0 * keel::as<keel::f64>(cells - 1))
                    : (span > 0.0 ? span * 0.5 : 0.5);
}

keel::Array<keel::f64> minorTickPositions(const AxisRange &ar, keel::ArrayRef<keel::f64> major)
{
    keel::Array<keel::f64> minor;
    if (ar.log) {
        const keel::i32 p0 = keel::as<keel::i32>(keel::floor(keel::log10(ar.lo)));
        const keel::i32 p1 = keel::as<keel::i32>(keel::ceil(keel::log10(ar.hi)));
        for (keel::i32 p = p0; p <= p1; ++p) {
            const keel::f64 base = keel::pow(10.0, keel::as<keel::f64>(p));
            for (keel::i32 m = 2; m <= 9; ++m) {
                const keel::f64 v = base * keel::as<keel::f64>(m);
                if (v > ar.lo && v < ar.hi)
                    minor.push_back(v);
            }
        }
        return minor;
    }
    if (major.size() < 2)
        return minor;
    const keel::f64 step = major[1] - major[0];
    if (!(step > 0.0))
        return minor;
    const keel::f64 sub = step * 0.25;
    const keel::f64 start = keel::ceil(ar.lo / sub) * sub;
    for (keel::f64 v = start; v < ar.hi - sub * 1e-4; v += sub) {
        if (v > ar.lo + sub * 1e-4)
            minor.push_back(v);
    }
    return minor;
}

} // namespace detail

} // namespace numkit::figrender
