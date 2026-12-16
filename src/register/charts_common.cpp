// src/register/charts_common.cpp
#include "charts_common.hpp"

namespace numkit::gfx::detail {

bool isColorCharOrName(keel::StringRef s) noexcept
{
    return asciiEqualNoCase(s, "r") || asciiEqualNoCase(s, "red")
        || asciiEqualNoCase(s, "g") || asciiEqualNoCase(s, "green")
        || asciiEqualNoCase(s, "b") || asciiEqualNoCase(s, "blue")
        || asciiEqualNoCase(s, "c") || asciiEqualNoCase(s, "cyan")
        || asciiEqualNoCase(s, "m") || asciiEqualNoCase(s, "magenta")
        || asciiEqualNoCase(s, "y") || asciiEqualNoCase(s, "yellow")
        || asciiEqualNoCase(s, "k") || asciiEqualNoCase(s, "black")
        || asciiEqualNoCase(s, "w") || asciiEqualNoCase(s, "white");
}

// Parse reference-engine LineSpec (e.g. 'r--o', 'k:', 'b o-', '.'). Returns true iff every non-space char is a valid linespec token.
ParsedLineSpec parseLineSpec(keel::StringRef s, keel::Allocator *mr)
{
    ParsedLineSpec out;
    if (isColorCharOrName(s)) {
        out.color = keel::String::from(s, mr);
        out.hasColor = true;
        out.valid = true;
        return out;
    }
    keel::usize i = 0;
    while (i < s.size()) {
        const char c = s[i];
        if (c == ' ' || c == '\t') {
            ++i;
            continue;
        }
        if (i + 1 < s.size() && c == '-' && s[i + 1] == '-') {
            if (!out.lineStyle.empty()) return ParsedLineSpec{};
            out.lineStyle = keel::String::from("--", mr);
            i += 2; continue;
        }
        if (i + 1 < s.size() && c == '-' && s[i + 1] == '.') {
            if (!out.lineStyle.empty()) return ParsedLineSpec{};
            out.lineStyle = keel::String::from("-.", mr);
            i += 2; continue;
        }
        if (c == '-' || c == ':') {
            if (!out.lineStyle.empty()) return ParsedLineSpec{};
            const char b[2] = {c, '\0'};
            out.lineStyle = keel::String::from(b, mr);
            ++i; continue;
        }
        if (c == 'r' || c == 'g' || c == 'b' || c == 'c' || c == 'm' || c == 'y' || c == 'k' || c == 'w') {
            if (!out.color.empty()) return ParsedLineSpec{};
            const char b[2] = {c, '\0'};
            out.color = keel::String::from(b, mr);
            ++i; continue;
        }
        if (c == 'o' || c == '+' || c == '*' || c == '.' || c == 'x' || c == '_' || c == '|'
            || c == 's' || c == 'd' || c == '^' || c == 'v' || c == '>' || c == '<' || c == 'p' || c == 'h') {
            if (!out.marker.empty()) return ParsedLineSpec{};
            const char b[2] = {c, '\0'};
            out.marker = keel::String::from(b, mr);
            ++i; continue;
        }
        return ParsedLineSpec{};
    }
    out.hasColor = !out.color.empty();
    out.hasLineStyle = !out.lineStyle.empty();
    out.hasMarker = !out.marker.empty();
    out.valid = (out.hasColor || out.hasLineStyle || out.hasMarker);
    return out;
}

void applyLineSpecToNode(GraphicsScene &scene, NodeId id, const ParsedLineSpec &ls, keel::Allocator *mr)
{
    if (!ls.valid)
        return;
    if (!ls.color.empty() && scene.hasProperty(id, "Color"))
        scene.setProperty(id, "Color", Value::fromString(ls.color, mr), mr);
    if (!ls.lineStyle.empty() && scene.hasProperty(id, "LineStyle"))
        scene.setProperty(id, "LineStyle", Value::fromString(ls.lineStyle, mr), mr);
    else if (ls.lineStyle.empty() && !ls.marker.empty() && scene.hasProperty(id, "LineStyle"))
        scene.setProperty(id, "LineStyle", Value::fromString("none", mr), mr);
    if (!ls.marker.empty() && scene.hasProperty(id, "Marker"))
        scene.setProperty(id, "Marker", Value::fromString(ls.marker, mr), mr);
}

void applyChartNV(GraphicsScene &scene, NodeId id,
                  keel::ArrayRef<Value> args, keel::usize startIdx,
                  keel::Allocator *mr)
{
    for (keel::usize i = startIdx; i < args.size();) {
        if (args[i].isStruct()) {
            const auto fields = numkit::structs::fieldNamesInOrder(args[i], mr);
            for (const auto &fn : fields)
                scene.setProperty(id, fn, numkit::structs::field(args[i], fn), mr);
            ++i;
            continue;
        }
        if (i + 1 >= args.size()) {
            throw Error("Graphics property Name-Value arguments must appear in pairs.",
                        0, 0, "set", "", "numkit:graphics:InvalidNameValue");
        }
        if (!args[i].isText()) {
            throw Error("Property name must be a character vector or string.",
                        0, 0, "set", "", "numkit:graphics:InvalidPropName");
        }
        scene.setProperty(id, args[i].toString(), args[i + 1], mr);
        i += 2;
    }
}

void applyChartNVToAll(GraphicsScene &scene, keel::ArrayRef<NodeId> ids,
                       keel::ArrayRef<Value> args, keel::usize startIdx,
                       keel::Allocator *mr)
{
    for (NodeId id : ids)
        applyChartNV(scene, id, args, startIdx, mr);
}

Value makeRange1N(keel::usize n, keel::Allocator *mr)
{
    Value out = Value::matrix(1, n, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < n; ++i)
        out.dataMut<keel::f64>()[i] = keel::as<keel::f64>(i + 1);
    return out;
}

Value extractRowAsRowVec(const Value &m, keel::usize row, keel::Allocator *mr)
{
    const keel::usize nr = m.dims().rows();
    const keel::usize nc = m.dims().cols();
    Value out = Value::matrix(1, nc, ValueType::DOUBLE, mr);
    auto scratch = keel::get_scratch(mr);
    const auto mv = numkit::coerce::viewDouble(m, scratch);
    for (keel::usize c = 0; c < nc; ++c)
        out.dataMut<keel::f64>()[c] = mv[row + c * nr];
    return out;
}

Value extractColAsRowVec(const Value &m, keel::usize col, keel::Allocator *mr)
{
    const keel::usize nr = m.dims().rows();
    auto scratch = keel::get_scratch(mr);
    const auto mv = numkit::coerce::viewDouble(m, scratch);
    return fromRow(keel::ArrayRef<keel::f64>(mv.data() + col * nr, nr), mr);
}

Value flattenToRowVec(const Value &v, keel::Allocator *mr)
{
    const keel::usize n = v.numel();
    Value out = Value::forDimsUninit(Dims(1, n), ValueType::DOUBLE, mr);
    numkit::coerce::copyAsDouble(v, out.dataMut<keel::f64>());
    return out;
}

Value ensure2DDouble(const Value &v, keel::Allocator *mr)
{
    if (v.type() == ValueType::DOUBLE && !v.isComplex())
        return v;
    const keel::usize r = v.dims().rows();
    const keel::usize c = v.dims().cols();
    Value out = Value::forDimsUninit(Dims(r, c), ValueType::DOUBLE, mr);
    numkit::coerce::copyAsDouble(v, out.dataMut<keel::f64>());
    return out;
}

void registerSceneChartsBuiltins(Engine &engine)
{
    registerChartsLineScatterBar(engine);
    registerChartsSurfacePatchQuiver(engine);
    registerChartsContourStemHist(engine);
    registerChartsImagePolarFplot(engine);
    registerChartsPieSliceLight(engine);
    registerChartsBoxHeatmapImshow(engine);
    registerCharts3dStatsGeom(engine);
}

} // namespace numkit::gfx::detail
