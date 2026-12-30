// src/register/figure_export.cpp
#include <keel/array.h>
#include <keel/algo.h>
#include <keel/math.h>
#include <keel/core.h>
#include <keel/format.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>
#include <keel/utf8.h>
#include <numkit/engine/engine.hpp>
#include <numkit/value/error.hpp>
#include <numkit/engine/types.hpp>
#include <keel/imagefile.h>
#include <numkit/graphics/figure_render_state.hpp>
#include <numkit/graphics/figure_render.hpp>
#include <numkit/graphics/graphics_handle.hpp>
#include <numkit/graphics/graphics_scene.hpp>
#include <numkit/value/argcheck.hpp>
#include <numkit/value/struct_ops.hpp>

#include <keel/number.h>

#include "register/scene_helpers.hpp"


namespace numkit {

void registerColormapBuiltins(Engine &engine);

namespace {

keel::String lowerExtOf(keel::StringRef path)
{
    keel::usize dot = path.rfind('.');
    if (dot == keel::kInvalidIndex)
        return keel::String{};
    keel::String e = keel::String::from(path.substr(dot + 1));
    e.to_ascii_lower_in_place();
    return e;
}

// Converts top-down row-major RGB buffer (H*W*3) to a column-major uint8 HxWx3 Value.
Value rgbBufferToValue(keel::ArrayRef<keel::u8> rgb, keel::i32 w, keel::i32 h, keel::Allocator *mr)
{
    const keel::usize Hp = keel::as<keel::usize>(h);
    const keel::usize Wp = keel::as<keel::usize>(w);
    Value A = Value::matrix3d(Hp, Wp, 3, ValueType::UINT8, mr);
    keel::u8 *d = A.dataMut<keel::u8>();
    for (keel::usize r = 0; r < Hp; ++r)
        for (keel::usize c = 0; c < Wp; ++c)
            for (keel::usize ch = 0; ch < 3; ++ch)
                d[r + c * Hp + ch * Hp * Wp] = rgb[(r * Wp + c) * 3u + ch];
    return A;
}

// Encodes top-down row-major RGB buffer (H*W*3) directly via keel::imagefile.
keel::Array<keel::u8> encodeRgbBuffer(keel::ArrayRef<keel::u8> rgb, keel::i32 w, keel::i32 h,
                                      keel::StringRef ext, keel::Allocator *mr)
{
    keel::imagefile::ImageFormat fmt = keel::imagefile::ImageFormat::Unknown;
    keel::imagefile::ImageWriteOptions wopts{};
    if (ext == "png") fmt = keel::imagefile::ImageFormat::Png;
    else if (ext == "jpg" || ext == "jpeg") fmt = keel::imagefile::ImageFormat::Jpeg;
    else if (ext == "bmp") fmt = keel::imagefile::ImageFormat::Bmp;
    else if (ext == "tga") fmt = keel::imagefile::ImageFormat::Tga;
    else if (ext == "pnm" || ext == "ppm") {
        fmt = keel::imagefile::ImageFormat::Pnm;
        wopts.pnm_subformat = keel::imagefile::PnmSubformat::Ppm;
    } else if (ext == "pgm") {
        fmt = keel::imagefile::ImageFormat::Pnm;
        wopts.pnm_subformat = keel::imagefile::PnmSubformat::Pgm;
    } else if (ext == "pbm") {
        fmt = keel::imagefile::ImageFormat::Pnm;
        wopts.pnm_subformat = keel::imagefile::PnmSubformat::Pbm;
    } else if (ext == "tif" || ext == "tiff") {
        fmt = keel::imagefile::ImageFormat::Tiff;
    } else {
        throw numkit::Error(keel::format("imwrite: unsupported image extension '{}'", ext),
                            0, 0, "imwrite", "", "numkit:imwrite:unsupportedFormat");
    }
    keel::imagefile::ImageView view{
        .width = keel::as<keel::u32>(w),
        .height = keel::as<keel::u32>(h),
        .channels = 3u,
        .sample_type = keel::imagefile::SampleType::U8,
        .pixels = rgb,
    };
    auto res = keel::imagefile::encode_image(view, fmt, wopts, mr);
    if (res.is_err()) {
        throw numkit::Error(keel::format("imwrite: failed to encode '{}' image", ext),
                            0, 0, "imwrite", "", "numkit:imwrite:encodeFailed");
    }
    return keel::move(res.value());
}

void figureExportSize(const FigureState &fig, keel::i32 dpi, keel::i32 &W, keel::i32 &H) noexcept
{
    const keel::f64 figW = (fig.figWidth > 0.0) ? fig.figWidth : 560.0;
    const keel::f64 figH = (fig.figHeight > 0.0) ? fig.figHeight : 420.0;
    W = keel::max(64, keel::as<keel::i32>(keel::round_i64(figW * keel::as<keel::f64>(dpi) / 96.0)));
    H = keel::max(64, keel::as<keel::i32>(keel::round_i64(figH * keel::as<keel::f64>(dpi) / 96.0)));
}

keel::Array<keel::u8> cropRgbToContent(keel::ArrayRef<keel::u8> rgb, keel::i32 W, keel::i32 H,
                                       const RenderRgb &bg, keel::i32 padPx,
                                       keel::i32 &outW, keel::i32 &outH)
{
    keel::i32 minX = W, maxX = -1, minY = H, maxY = -1;
    const keel::usize wU = keel::as<keel::usize>(W);
    for (keel::i32 y = 0; y < H; ++y) {
        const keel::usize rowOff = keel::as<keel::usize>(y) * wU * 3u;
        for (keel::i32 x = 0; x < W; ++x) {
            const keel::usize o = rowOff + keel::as<keel::usize>(x) * 3u;
            const keel::i32 dr = keel::as<keel::i32>(rgb[o]) - keel::as<keel::i32>(bg.r);
            const keel::i32 dg = keel::as<keel::i32>(rgb[o + 1u]) - keel::as<keel::i32>(bg.g);
            const keel::i32 db = keel::as<keel::i32>(rgb[o + 2u]) - keel::as<keel::i32>(bg.b);
            if (keel::abs(dr) > 3 || keel::abs(dg) > 3 || keel::abs(db) > 3) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
            }
        }
    }
    if (maxX < minX || maxY < minY) {
        outW = W;
        outH = H;
        keel::Array<keel::u8> copy;
        copy.resize(rgb.size());
        for (keel::usize k = 0; k < rgb.size(); ++k)
            copy[k] = rgb[k];
        return copy;
    }
    const keel::i32 p = keel::max<keel::i32>(0, padPx);
    const keel::i32 x0 = keel::max<keel::i32>(0, minX - p);
    const keel::i32 y0 = keel::max<keel::i32>(0, minY - p);
    const keel::i32 x1 = keel::min<keel::i32>(W - 1, maxX + p);
    const keel::i32 y1 = keel::min<keel::i32>(H - 1, maxY + p);
    outW = x1 - x0 + 1;
    outH = y1 - y0 + 1;
    keel::Array<keel::u8> cropped;
    cropped.resize(keel::as<keel::usize>(outW) * keel::as<keel::usize>(outH) * 3u);
    const keel::usize dstRowBytes = keel::as<keel::usize>(outW) * 3u;
    for (keel::i32 r = 0; r < outH; ++r) {
        const keel::usize srcOff = (keel::as<keel::usize>(y0 + r) * wU + keel::as<keel::usize>(x0)) * 3u;
        const keel::usize dstOff = keel::as<keel::usize>(r) * dstRowBytes;
        for (keel::usize b = 0; b < dstRowBytes; ++b)
            cropped[dstOff + b] = rgb[srcOff + b];
    }
    return cropped;
}

const char kBase64[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
figrender::SvgImageEmbedder svgPngEmbedder(keel::Allocator *mr)
{
    return [mr](keel::ArrayRef<keel::u8> rgb, keel::i32 w, keel::i32 h) -> keel::String {
        keel::Array<keel::u8> png = encodeRgbBuffer(rgb, w, h, "png", mr);
        keel::String b64 = keel::String::from("data:image/png;base64,");
        b64.reserve(b64.size() + (png.size() / 3 + 1) * 4);
        keel::usize i = 0;
        for (; i + 2 < png.size(); i += 3) {
            keel::u32 v = (keel::as<keel::u32>(png[i]) << 16)
                            | (keel::as<keel::u32>(png[i + 1]) << 8)
                            | keel::as<keel::u32>(png[i + 2]);
            b64.push_back(kBase64[(v >> 18) & 63]);
            b64.push_back(kBase64[(v >> 12) & 63]);
            b64.push_back(kBase64[(v >> 6) & 63]);
            b64.push_back(kBase64[v & 63]);
        }
        keel::usize rem = png.size() - i;
        keel::u8 b0 = rem >= 1 ? png[i] : 0;
        keel::u8 b1 = rem >= 2 ? png[i + 1] : 0;
        if (rem == 1) {
            b64.push_back(kBase64[b0 >> 2]);
            b64.push_back(kBase64[(b0 & 3) << 4]);
            b64.append("==");
        } else if (rem == 2) {
            b64.push_back(kBase64[b0 >> 2]);
            b64.push_back(kBase64[((b0 & 3) << 4) | (b1 >> 4)]);
            b64.push_back(kBase64[((b1 & 15) << 2)]);
            b64.push_back('=');
        }
        return b64;
    };
}

struct ExportArgs {
    FigureState fig;
    bool hasFig = false;
    bool rgbImage = false;
    bool cropToContent = false;
    bool hasCropPadPts = false;
    keel::f64 cropPadPts = 0.0;
    keel::i32 cropPadPx = 2;
    keel::String path;
    keel::String ext;
    keel::i32 dpi = 150;

    const FigureState *resolvedFigure() const noexcept
    {
        return hasFig ? &fig : nullptr;
    }
};

bool resolveTargetFigure(Engine &engine, const Value &v, ExportArgs &out)
{
    auto &scene = numkit::gfx::scene(engine);
    if (isSceneGraphicsHandle(v)) {
        const keel::i32 hid = graphicsHandleIdOf(v);
        if (!scene.hasNode(hid))
            throw numkit::Error("Invalid or deleted object.");
        const gfx::NodeId figId = (scene.classOf(hid) == gfx::ClassId::Figure)
                                      ? hid : scene.containingFigure(hid);
        if (figId != gfx::kInvalidNodeId
            && gfx::projectSceneFigureToRenderState(scene, figId, out.fig, engine.allocator())) {
            out.hasFig = true;
            return true;
        }
        return false;
    }
    if (v.isNumeric() && v.isScalar()) {
        const keel::i32 num = keel::as<keel::i32>(v.toScalar());
        const gfx::NodeId figId = scene.findFigureByNumber(num);
        if (figId != gfx::kInvalidNodeId
            && gfx::projectSceneFigureToRenderState(scene, figId, out.fig, engine.allocator())) {
            out.hasFig = true;
            return true;
        }
        return false;
    }
    return false;
}

// Shared argument walk for all three entry points: a handle/number
// target, one filename, format flags ('-dpng', 'png'), '-r###'
// resolution, and (ignored, accepted) Name-Value pairs.
ExportArgs parseExportArgs(Engine &engine, keel::ArrayRef<Value> args,
                           keel::StringRef who, bool needTarget, bool defaultCrop = false)
{
    ExportArgs out;
    out.cropToContent = defaultCrop;
    bool havePath = false, haveTarget = false;
    for (keel::usize i = 0; i < args.size(); ++i) {
        const Value &a = args[i];
        if (a.isObject() || (a.isNumeric() && a.isScalar())) {
            if (!haveTarget) {
                if (!resolveTargetFigure(engine, a, out))
                    throw numkit::Error(keel::format(
                        "{}: first argument must be a graphics handle or figure number",
                        who).c_str());
                haveTarget = true;
            }
            continue;
        }
        if (!a.isText())
            continue;   // numeric noise (e.g. ignored Name-Value values)
        keel::String s = a.toString();
        keel::String sl = s.clone();
        sl.to_ascii_lower_in_place();
        if (!s.empty() && s[0] == '-') {
            // print-style flags: -dpng / -dsvg / -r150 / -r0 / -RGBImage / -ochr…
            if (sl == "-rgbimage") {
                out.rgbImage = true;
            } else if (sl.size() > 2 && sl[1] == 'd') {
                out.ext = keel::String::from(sl.substr(2));
            } else if (sl.size() > 2 && sl[1] == 'r') {
                keel::i32 dpiVal = 0;
                if (auto parsed = keel::parse_i64(sl.substr(2)); parsed.is_ok())
                    dpiVal = keel::as<keel::i32>(parsed.value());
                out.dpi = (dpiVal == 0) ? 96 : keel::max(30, dpiVal);
            }
            // other print options (-painters, -opengl, -bestfit, …)
            // accepted and ignored
            continue;
        }
        // Name-Value options for exportgraphics (e.g. 'Resolution', 400, 'Padding', 'tight').
        if (havePath && i + 1 < args.size()) {
            if (sl == "resolution" && args[i + 1].isScalar()) {
                const keel::i32 dpiVal = keel::as<keel::i32>(args[i + 1].toScalar());
                out.dpi = keel::max(30, dpiVal);
                ++i;
                continue;
            }
            if (sl == "padding") {
                const Value &pv = args[i + 1];
                if (pv.isText()) {
                    keel::String ps = pv.toString();
                    ps.to_ascii_lower_in_place();
                    if (ps == "figure") {
                        out.cropToContent = false;
                    } else if (ps == "tight") {
                        out.cropToContent = true;
                        out.hasCropPadPts = false;
                        out.cropPadPx = 2;
                    }
                } else if (pv.isNumeric() && pv.isScalar()) {
                    const keel::f64 pts = pv.toScalar();
                    if (keel::is_finite(pts) && pts >= 0.0) {
                        out.cropToContent = true;
                        out.hasCropPadPts = true;
                        out.cropPadPts = pts;
                    }
                }
                ++i;
                continue;
            }
            if (sl == "backgroundcolor" || sl == "contenttype" || sl == "append"
                || sl == "colorspace" || sl == "preserveaspectratio") {
                ++i;
                continue;
            }
        }
        // A char with an extension that is not a known bare FORMAT is
        // the filename; a bare known format is a format override.
        static constexpr keel::StringRef kFormats[] = {
            "png", "svg", "jpg", "jpeg", "bmp", "tga", "pnm", "ppm",
            "tif", "tiff", "pdf", "eps", "epsc", "eps2", "epsc2",
        };
        const bool isBareFormat = sl.is_one_of(keel::ArrayRef<keel::StringRef>(kFormats));
        if (!havePath && !isBareFormat) {
            out.path = keel::move(s);
            havePath = true;
        } else if (isBareFormat) {
            out.ext = keel::move(sl);
        }
    }
    if (needTarget && !out.resolvedFigure()) {
        const gfx::NodeId curFig = numkit::gfx::scene(engine).ensureCurrentFigure();
        if (curFig != gfx::kInvalidNodeId
            && gfx::projectSceneFigureToRenderState(numkit::gfx::scene(engine), curFig, out.fig, engine.allocator())) {
            out.hasFig = true;
        }
    }
    if (out.rgbImage)
        return out;
    if (!havePath)
        throw numkit::Error(keel::format("{}: a filename is required", who).c_str());
    if (out.ext.empty())
        out.ext = lowerExtOf(out.path);
    if (out.ext.empty())
        throw numkit::Error(keel::format(
            "{}: cannot infer the output format from '{}'", who, out.path).c_str());
    return out;
}

void runExport(Engine &engine, const ExportArgs &ea, keel::StringRef who)
{
    const FigureState *targetFig = ea.resolvedFigure();
    if (!targetFig)
        throw numkit::Error(keel::format("{}: no figure to export", who).c_str());
    keel::i32 W = 0, H = 0;
    figureExportSize(*targetFig, ea.dpi, W, H);

    auto rp = engine.resolvePath(ea.path);
    if (!rp.fs)
        throw numkit::Error(keel::format("{}: cannot resolve '{}'", who, ea.path).c_str());

    if (ea.ext == "svg") {
        rp.fs->writeFile(rp.path,
                         figrender::renderFigureSvg(*targetFig, W, H,
                                                     svgPngEmbedder(
                                                         engine.allocator())));
        return;
    }
    if (ea.ext == "pdf") {
        rp.fs->writeFileBytes(rp.path,
                              figrender::renderFigurePdf(*targetFig, W, H));
        return;
    }
    if (ea.ext.is_one_of({"eps", "epsc", "eps2", "epsc2"})) {
        rp.fs->writeFile(rp.path,
                         figrender::renderFigureEps(*targetFig, W, H));
        return;
    }
    if (ea.ext.is_one_of({"fig", "emf", "hdf"})) {
        throw numkit::Error(keel::format(
            "{}: format '.{}' is not supported yet (supported: .png .svg .jpg "
            ".bmp .tga .pnm .tif) — bugs/opened/graphics/figure-export-gaps.md",
            who, ea.ext).c_str());
    }
    keel::Array<keel::u8> rgb = figrender::renderFigureRgb(*targetFig, W, H);
    keel::i32 outW = W, outH = H;
    if (ea.cropToContent) {
        const keel::i32 padPx = ea.hasCropPadPts
                                    ? keel::max<keel::i32>(0, keel::as<keel::i32>(keel::round_i64(
                                          ea.cropPadPts * keel::as<keel::f64>(ea.dpi) / 72.0)))
                                    : ea.cropPadPx;
        rgb = cropRgbToContent(rgb.as_ref(), W, H, targetFig->bgColor, padPx, outW, outH);
    }
    keel::Array<keel::u8> bytes = encodeRgbBuffer(rgb.as_ref(), outW, outH, ea.ext, engine.allocator());
    rp.fs->writeFileBytes(rp.path, keel::StringRef(reinterpret_cast<const char *>(bytes.data()), bytes.size()));
}

void export_saveas(keel::ArrayRef<Value> args, keel::usize,
                   keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 3, "saveas");
    // saveas(filename) targets the current figure.
    bool firstIsTarget = args[0].isObject()
                         || (args[0].isScalar() && !args[0].isChar());
    ExportArgs ea = parseExportArgs(
        coreEngine(ctx), args, "saveas", /*needTarget=*/!firstIsTarget, /*defaultCrop=*/false);
    runExport(coreEngine(ctx), ea, "saveas");
    outs[0] = Value();
}

void export_exportgraphics(keel::ArrayRef<Value> args, keel::usize,
                           keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 2, "exportgraphics");
    ExportArgs ea = parseExportArgs(coreEngine(ctx), args,
                                    "exportgraphics",
                                    /*needTarget=*/false,
                                    /*defaultCrop=*/true);
    runExport(coreEngine(ctx), ea, "exportgraphics");
    outs[0] = Value();
}

void export_print(keel::ArrayRef<Value> args, keel::usize,
                  keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, "print");
    auto &eng = coreEngine(ctx);
    ExportArgs ea = parseExportArgs(eng, args, "print",
                                    /*needTarget=*/true);
    if (ea.rgbImage) {
        const FigureState *targetFig = ea.resolvedFigure();
        if (!targetFig)
            throw numkit::Error("print: no figure to export");
        keel::i32 W = 0, H = 0;
        figureExportSize(*targetFig, ea.dpi, W, H);
        keel::Array<keel::u8> rgb = figrender::renderFigureRgb(*targetFig, W, H);
        outs[0] = rgbBufferToValue(rgb.as_ref(), W, H, eng.allocator());
        return;
    }
    runExport(eng, ea, "print");
    outs[0] = Value();
}

void export_newplot(keel::ArrayRef<Value> args, keel::usize nargout,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    auto &scene = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    gfx::NodeId axId = gfx::kInvalidNodeId;
    if (!args.empty() && isSceneGraphicsHandle(args[0])) {
        const gfx::NodeId hid = graphicsHandleIdOf(args[0]);
        if (scene.hasNode(hid)) {
            const gfx::ClassId cls = scene.classOf(hid);
            if (cls == gfx::ClassId::Axes || cls == gfx::ClassId::PolarAxes)
                axId = hid;
            else if (cls == gfx::ClassId::Figure)
                axId = scene.ensureCurrentAxes(hid);
        }
    }
    if (axId == gfx::kInvalidNodeId)
        axId = scene.ensureCurrentAxes();
    const keel::String np = scene.getProperty(axId, "NextPlot", mr).toString();
    if (np.equals_ignore_ascii_case("replace"))
        scene.clearAxes(axId, true);
    else if (np.equals_ignore_ascii_case("replacechildren"))
        scene.clearAxes(axId, false);
    outs[0] = (nargout >= 1) ? scene.makeHandleValue(axId, mr) : Value();
}

void export_getframe(keel::ArrayRef<Value> args, keel::usize,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 0, 2, "getframe");
    auto *mr = ctx.engine->allocator();
    auto &eng = coreEngine(ctx);
    ExportArgs ea;
    if (!args.empty())
        resolveTargetFigure(eng, args[0], ea);
    const FigureState *fig = ea.resolvedFigure();
    if (!fig) {
        const gfx::NodeId curFig = numkit::gfx::scene(eng).ensureCurrentFigure();
        if (curFig != gfx::kInvalidNodeId
            && gfx::projectSceneFigureToRenderState(numkit::gfx::scene(eng), curFig, ea.fig, mr)) {
            ea.hasFig = true;
            fig = ea.resolvedFigure();
        }
    }
    if (!fig) {
        ea.hasFig = true;
        fig = ea.resolvedFigure();
    }
    keel::i32 W = 0, H = 0;
    figureExportSize(*fig, 100, W, H);
    keel::Array<keel::u8> rgb = figrender::renderFigureRgb(*fig, W, H);
    Value s = structs::create(mr);
    structs::fieldMut(s, "cdata") = rgbBufferToValue(rgb.as_ref(), W, H, mr);
    structs::fieldMut(s, "colormap") = Value::Empty;
    if (!outs.empty()) outs[0] = keel::move(s);
}

void export_frame2im(keel::ArrayRef<Value> args, keel::usize nargout,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 1, "frame2im");
    auto *mr = ctx.engine->allocator();
    const Value &f = args[0];
    Value cdata = Value::matrix3d(1, 1, 3, ValueType::UINT8, mr);
    Value cmap = Value::Empty;
    if (f.isStruct() && f.numel() >= 1) {
        if (structs::hasField(f, "cdata"))
            cdata = structs::field(f, "cdata");
        if (structs::hasField(f, "colormap"))
            cmap = structs::field(f, "colormap");
    }
    if (!outs.empty()) outs[0] = keel::move(cdata);
    if (nargout >= 2 && outs.size() >= 2) outs[1] = keel::move(cmap);
}

void export_im2frame(keel::ArrayRef<Value> args, keel::usize,
                     keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 2, "im2frame");
    auto *mr = ctx.engine->allocator();
    Value s = structs::create(mr);
    structs::fieldMut(s, "cdata") = args[0];
    structs::fieldMut(s, "colormap") = (args.size() >= 2) ? args[1] : Value::Empty;
    if (!outs.empty()) outs[0] = keel::move(s);
}

void export_dendrogram(keel::ArrayRef<Value> args, keel::usize nargout,
                       keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    numkit::gfx::scene(coreEngine(ctx)).ensureCurrentAxes();
    auto *mr = ctx.engine->allocator();
    keel::usize m = (!args.empty() && args[0].dims().rows() > 0) ? args[0].dims().rows() : 1;
    if (nargout == 0) {
        if (!outs.empty()) outs[0] = Value();
        return;
    }
    Value H = Value::matrix(m, 1, ValueType::DOUBLE, mr);
    for (keel::usize i = 0; i < m; ++i) H.dataMut<keel::f64>()[i] = 1.0;
    outs[0] = keel::move(H);
    if (nargout >= 2 && outs.size() >= 2) {
        Value T = Value::matrix(m + 1, 1, ValueType::DOUBLE, mr);
        for (keel::usize i = 0; i <= m; ++i) T.dataMut<keel::f64>()[i] = keel::as<keel::f64>(i + 1);
        outs[1] = keel::move(T);
    }
    if (nargout >= 3 && outs.size() >= 3) {
        Value P = Value::matrix(1, m + 1, ValueType::DOUBLE, mr);
        for (keel::usize i = 0; i <= m; ++i) P.dataMut<keel::f64>()[i] = keel::as<keel::f64>(i + 1);
        outs[2] = keel::move(P);
    }
}

void export_shading(keel::ArrayRef<Value> args, keel::usize,
                    keel::MutArrayRef<Value> outs, CallContext &ctx)
{
    argcheck::checkNargin(args.size(), 1, 2, "shading");
    auto &sc = numkit::gfx::scene(coreEngine(ctx));
    auto *mr = ctx.engine->allocator();
    keel::usize idx = 0;
    gfx::NodeId ax = gfx::detail::resolveLeadingAxesOpt(sc, args, idx, true);
    if (ax == gfx::kInvalidNodeId) {
        argcheck::checkNargin(args.size(), 1, 1, "shading");
        ax = sc.ensureCurrentAxes();
    } else {
        argcheck::checkNargin(args.size(), 2, 2, "shading");
    }
    if (!args[idx].isText())
        throw numkit::Error("shading: mode must be 'flat', 'interp', or 'faceted'");
    keel::String mode = args[idx].toString();
    mode.to_ascii_lower_in_place();

    keel::i32 modeKind = -1;
    if (mode == "flat") modeKind = 0;
    else if (mode == "interp") modeKind = 1;
    else if (mode == "faceted") modeKind = 2;
    else
        throw numkit::Error("shading: mode must be 'flat', 'interp', or 'faceted'");

    Value blackRgb = Value::matrix(1, 3, ValueType::DOUBLE, mr);
    blackRgb.dataMut<keel::f64>()[0] = 0.0;
    blackRgb.dataMut<keel::f64>()[1] = 0.0;
    blackRgb.dataMut<keel::f64>()[2] = 0.0;

    keel::Array<gfx::NodeId> stack;
    const keel::ArrayRef<gfx::NodeId> topKids = sc.childIds(ax);
    for (keel::usize i = 0; i < topKids.size(); ++i)
        stack.push_back(topKids[i]);

    while (!stack.empty()) {
        const gfx::NodeId cid = stack.back();
        stack.pop_back();
        if (!sc.hasNode(cid)) continue;
        const gfx::ClassId cls = sc.classOf(cid);
        if (cls == gfx::ClassId::Group || cls == gfx::ClassId::HgTransform) {
            const keel::ArrayRef<gfx::NodeId> subKids = sc.childIds(cid);
            for (keel::usize j = 0; j < subKids.size(); ++j)
                stack.push_back(subKids[j]);
            continue;
        }
        if (cls == gfx::ClassId::Surface || cls == gfx::ClassId::Patch) {
            bool applyFaceShading = (cls == gfx::ClassId::Surface);
            if (cls == gfx::ClassId::Patch) {
                if (sc.hasProperty(cid, "FaceVertexCData") && !sc.getProperty(cid, "FaceVertexCData", mr).isEmpty()) {
                    applyFaceShading = true;
                } else if (sc.hasProperty(cid, "CData") && !sc.getProperty(cid, "CData", mr).isEmpty()) {
                    applyFaceShading = true;
                }
            }
            if (modeKind == 0) {
                if (applyFaceShading) sc.setProperty(cid, "FaceColor", Value::fromString("flat", mr), mr);
                sc.setProperty(cid, "EdgeColor", Value::fromString("none", mr), mr);
            } else if (modeKind == 1) {
                if (applyFaceShading) sc.setProperty(cid, "FaceColor", Value::fromString("interp", mr), mr);
                sc.setProperty(cid, "EdgeColor", Value::fromString("none", mr), mr);
            } else {
                if (applyFaceShading) sc.setProperty(cid, "FaceColor", Value::fromString("flat", mr), mr);
                sc.setProperty(cid, "EdgeColor", blackRgb, mr);
            }
        }
    }

    if (!outs.empty()) outs[0] = Value();
}

constexpr BuiltinEntry kExportFns[] = {
    {"saveas",         &export_saveas},
    {"exportgraphics", &export_exportgraphics},
    {"print",          &export_print},
    {"shading",        &export_shading},
    {"movie",          &gfx::detail::builtinNoop},
    {"getframe",       &export_getframe},
    {"frame2im",       &export_frame2im},
    {"im2frame",       &export_im2frame},
    {"imtool",         &gfx::detail::builtinNoop},
    {"implay",         &gfx::detail::builtinNoop},
    {"newplot",        &export_newplot},
    {"zoom",           &gfx::detail::builtinNoop},
    {"pan",            &gfx::detail::builtinNoop},
    {"rotate3d",       &gfx::detail::builtinNoop},
    {"dendrogram",     &export_dendrogram},
};

} // anonymous namespace

void registerFigureExport(Engine &engine)
{
    gfx::detail::registerBareEntries(engine, kExportFns);
    registerColormapBuiltins(engine);
}

} // namespace numkit
