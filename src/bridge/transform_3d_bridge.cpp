// src/bridge/transform_3d_bridge.cpp
//
// Recursive `Group` / `HgTransform` 4x4 matrix projection, scene `Light`
// extraction, truecolor `Surface` / `Patch` RGB CData, and 3D marker-cloud
// `Patch` (`Faces` Nx1, `FaceColor="none"`, `Marker~="none"`) projection.

#include <keel/algo.h>
#include <keel/arena.h>
#include <keel/array.h>
#include <keel/core.h>
#include <keel/math.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include "bridge/bridge_internal.hpp"
#include <numkit/value/coercions.hpp>

namespace numkit::gfx::detail {

namespace {

void mulMat4ColMajor(const keel::f64 A[16], const keel::f64 B[16], keel::f64 C[16]) noexcept
{
    for (keel::usize col = 0u; col < 4u; ++col) {
        for (keel::usize row = 0u; row < 4u; ++row) {
            C[row + col * 4u] = A[row + 0u] * B[0u + col * 4u]
                              + A[row + 4u] * B[1u + col * 4u]
                              + A[row + 8u] * B[2u + col * 4u]
                              + A[row + 12u] * B[3u + col * 4u];
        }
    }
}

inline void transformPt4(const keel::f64 M[16], bool isIdent,
                         keel::f64 x, keel::f64 y, keel::f64 z,
                         keel::f64 &ox, keel::f64 &oy, keel::f64 &oz) noexcept
{
    if (isIdent) {
        ox = x; oy = y; oz = z;
        return;
    }
    ox = M[0] * x + M[4] * y + M[8] * z + M[12];
    oy = M[1] * x + M[5] * y + M[9] * z + M[13];
    oz = M[2] * x + M[6] * y + M[10] * z + M[14];
}

void projectLightingProps(const GraphicsScene &scene, NodeId cid, RenderDataset &ds, keel::Allocator *mr)
{
    if (scene.hasProperty(cid, "FaceLighting")) {
        const keel::String fl = scene.getProperty(cid, "FaceLighting", mr).toString();
        ds.faceLightingNone = asciiEqualNoCase(fl, "none");
        ds.faceLightingGouraud = asciiEqualNoCase(fl, "gouraud") || asciiEqualNoCase(fl, "phong");
    }
    if (scene.hasProperty(cid, "AmbientStrength")) {
        const keel::f64 v = scene.getProperty(cid, "AmbientStrength", mr).toScalar();
        if (keel::is_finite(v)) ds.ambientStrength = keel::clamp(v, 0.0, 1.0);
    }
    if (scene.hasProperty(cid, "DiffuseStrength")) {
        const keel::f64 v = scene.getProperty(cid, "DiffuseStrength", mr).toScalar();
        if (keel::is_finite(v)) ds.diffuseStrength = keel::clamp(v, 0.0, 1.0);
    }
    if (scene.hasProperty(cid, "SpecularStrength")) {
        const keel::f64 v = scene.getProperty(cid, "SpecularStrength", mr).toScalar();
        if (keel::is_finite(v)) ds.specularStrength = keel::clamp(v, 0.0, 1.0);
    }
    if (scene.hasProperty(cid, "SpecularExponent")) {
        const keel::f64 v = scene.getProperty(cid, "SpecularExponent", mr).toScalar();
        if (keel::is_finite(v) && v > 0.0) ds.specularExponent = v;
    }
}

void initBaseDataset(const GraphicsScene &scene, NodeId cid, RenderDataset &ds, keel::Allocator *mr)
{
    ds.visible = !asciiEqualNoCase(scene.getProperty(cid, "Visible", mr).toString(), "off");
    if (scene.hasProperty(cid, "HandleVisibility"))
        ds.handleVisible = !asciiEqualNoCase(scene.getProperty(cid, "HandleVisibility", mr).toString(), "off");
    if (scene.hasProperty(cid, "DisplayName"))
        ds.label = scene.getProperty(cid, "DisplayName", mr).toString();
    if (scene.hasProperty(cid, "LineWidth"))
        ds.lineWidth = scene.getProperty(cid, "LineWidth", mr).toScalar();
    if (scene.hasProperty(cid, "MarkerSize"))
        ds.markerSize = scene.getProperty(cid, "MarkerSize", mr).toScalar();
    if (scene.rulerAxisOf(cid) == 'Y')
        ds.rightYAxis = true;
    projectDatasetStyle(scene, cid, ds, mr);
    projectLightingProps(scene, cid, ds, mr);
}

void projectSurfaceWithTransform(const GraphicsScene &scene, NodeId cid,
                                 const keel::f64 curM[16], bool isIdent,
                                 RenderAxes &dst, keel::Allocator *mr)
{
    RenderDataset ds;
    initBaseDataset(scene, cid, ds, mr);
    ds.kind = RenderChartKind::Surface;

    const Value xv = scene.getProperty(cid, "XData", mr);
    const Value yv = scene.getProperty(cid, "YData", mr);
    const Value zv = scene.getProperty(cid, "ZData", mr);
    extractMat2DRowMajor(zv, ds.z, ds.zRows, ds.zCols);
    const keel::usize rows = ds.zRows;
    const keel::usize cols = ds.zCols;

    if (rows > 0u && cols > 0u) {
        const bool xIs2D = xv.isNumeric() && xv.dims().rows() == rows && xv.dims().cols() == cols;
        const bool yIs2D = yv.isNumeric() && yv.dims().rows() == rows && yv.dims().cols() == cols;
        if (!isIdent || xIs2D || yIs2D) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto xdv = (xv.isNumeric() && !xv.isEmpty()) ? coerce::viewDouble(xv, scratch) : keel::ArrayRef<keel::f64>{};
            const auto ydv = (yv.isNumeric() && !yv.isEmpty()) ? coerce::viewDouble(yv, scratch) : keel::ArrayRef<keel::f64>{};
            ds.xRows = rows; ds.xCols = cols;
            ds.yRows = rows; ds.yCols = cols;
            ds.x.resize(rows * cols);
            ds.y.resize(rows * cols);
            for (keel::usize r = 0u; r < rows; ++r) {
                for (keel::usize c = 0u; c < cols; ++c) {
                    const keel::usize rmIdx = r * cols + c;
                    const keel::f64 rx = xdv.empty() ? keel::as<keel::f64>(c + 1u)
                        : (xIs2D ? xdv[r + c * rows] : xdv[keel::min(c, xdv.size() - 1u)]);
                    const keel::f64 ry = ydv.empty() ? keel::as<keel::f64>(r + 1u)
                        : (yIs2D ? ydv[r + c * rows] : ydv[keel::min(r, ydv.size() - 1u)]);
                    const keel::f64 rz = ds.z[rmIdx];
                    keel::f64 tx = rx, ty = ry, tz = rz;
                    transformPt4(curM, isIdent, rx, ry, rz, tx, ty, tz);
                    ds.x[rmIdx] = tx;
                    ds.y[rmIdx] = ty;
                    ds.z[rmIdx] = tz;
                }
            }
        } else {
            ds.x = extractVec1D(xv);
            ds.y = extractVec1D(yv);
        }

        if (scene.hasProperty(cid, "CData")) {
            const Value cv = scene.getProperty(cid, "CData", mr);
            if (cv.isNumeric() && !cv.isEmpty() && cv.dims().rows() == rows && cv.dims().cols() == cols) {
                if (cv.dims().ndim() >= 3u && cv.dims().dim(2) == 3u) {
                    ds.cdataCols = 3u;
                    ds.cdata.resize(rows * cols * 3u);
                    const keel::usize plane = rows * cols;
                    const bool isU8 = (cv.type() == ValueType::UINT8);
                    keel::ArenaTemp scratch = keel::get_scratch(mr);
                    const auto cdv = coerce::viewDouble(cv, scratch);
                    for (keel::usize r = 0u; r < rows; ++r) {
                        for (keel::usize c = 0u; c < cols; ++c) {
                            const keel::usize src = r + c * rows;
                            const keel::usize outBase = (r * cols + c) * 3u;
                            for (keel::usize ch = 0u; ch < 3u; ++ch) {
                                const keel::f64 val = cdv[src + ch * plane];
                                ds.cdata[outBase + ch] = isU8 ? (val / 255.0) : val;
                            }
                        }
                    }
                } else if (cv.dims().ndim() == 2u) {
                    keel::usize cRows = 0u, cCols = 0u;
                    extractMat2DRowMajor(cv, ds.cdata, cRows, cCols);
                    ds.cdataCols = 1u;
                    keel::f64 clo = +keel::kInf, chi = -keel::kInf;
                    for (keel::f64 v : ds.cdata) {
                        if (keel::is_finite(v)) {
                            clo = keel::min(clo, v);
                            chi = keel::max(chi, v);
                        }
                    }
                    if (keel::is_finite(clo) && keel::is_finite(chi)) {
                        ds.cmin = clo;
                        ds.cmax = (chi > clo) ? chi : (clo + 1.0);
                    }
                }
            }
        }
    }
    dst.datasets.push_back(keel::move(ds));
}

void projectPatchWithTransform(const GraphicsScene &scene, NodeId cid,
                               const keel::f64 curM[16], bool isIdent,
                               RenderAxes &dst, keel::Allocator *mr)
{
    RenderDataset ds;
    initBaseDataset(scene, cid, ds, mr);

    const Value faces = scene.hasProperty(cid, "Faces") ? scene.getProperty(cid, "Faces", mr) : Value();
    const Value verts = scene.hasProperty(cid, "Vertices") ? scene.getProperty(cid, "Vertices", mr) : Value();
    const Value fvcd = scene.hasProperty(cid, "FaceVertexCData") ? scene.getProperty(cid, "FaceVertexCData", mr) : Value();
    const Value tagV = scene.hasProperty(cid, "Tag") ? scene.getProperty(cid, "Tag", mr) : Value();
    const bool isWaterfall = tagV.isText() && asciiEqualNoCase(tagV.toString(), "waterfall");

    if (faces.isNumeric() && !faces.isEmpty() && verts.isNumeric()
        && verts.dims().rows() > 0u && verts.dims().cols() >= 2u) {
        const keel::usize nf = faces.dims().rows();
        const keel::usize vpf = faces.dims().cols();
        const keel::usize nv = verts.dims().rows();
        const bool hasZ = verts.dims().cols() >= 3u;
        const bool fvcdVertScalar = fvcd.isNumeric() && fvcd.dims().rows() == nv && fvcd.dims().cols() == 1u;
        const bool fvcdVertRgb = fvcd.isNumeric() && fvcd.dims().rows() == nv && fvcd.dims().cols() == 3u;
        const bool fvcdFaceScalar = !fvcdVertScalar && fvcd.isNumeric() && fvcd.dims().rows() == nf && fvcd.dims().cols() == 1u;
        const bool fvcdFaceRgb = !fvcdVertRgb && fvcd.isNumeric() && fvcd.dims().rows() == nf && fvcd.dims().cols() == 3u;
        const bool fvcdU8 = (fvcd.type() == ValueType::UINT8);

        keel::ArenaTemp scratch = keel::get_scratch(mr);
        const auto fv = coerce::viewDouble(faces, scratch);
        const auto vtv = coerce::viewDouble(verts, scratch);
        const auto fvv = (fvcdVertScalar || fvcdVertRgb || fvcdFaceScalar || fvcdFaceRgb)
                             ? coerce::viewDouble(fvcd, scratch)
                             : keel::ArrayRef<keel::f64>{};

        // Marker-only / 1-vertex-per-face Patch (e.g. 3D twinkling lights cloud) -> Scatter
        if (!ds.marker.empty() && ((ds.faceNone && ds.edgeNone) || vpf < 3u)) {
            ds.kind = RenderChartKind::Scatter;
            ds.lineStyle = RenderLineStyle::None;
            const keel::usize total = nf * vpf;
            ds.x.reserve(total);
            ds.y.reserve(total);
            if (hasZ || !isIdent) ds.z.reserve(total);
            if (fvcdVertRgb || fvcdFaceRgb) {
                ds.cdataCols = 3u;
                ds.cdata.reserve(total * 3u);
            } else if (fvcdVertScalar || fvcdFaceScalar) {
                ds.cdataCols = 1u;
                ds.cdata.reserve(total);
            }
            for (keel::usize f = 0u; f < nf; ++f) {
                for (keel::usize k = 0u; k < vpf; ++k) {
                    const keel::f64 rawIdx = fv[f + k * nf];
                    if (!keel::is_finite(rawIdx) || rawIdx < 1.0) continue;
                    const keel::usize vi = keel::min(nv - 1u, keel::as<keel::usize>(rawIdx - 1.0));
                    const keel::f64 rx = vtv[vi + 0u * nv];
                    const keel::f64 ry = vtv[vi + 1u * nv];
                    const keel::f64 rz = hasZ ? vtv[vi + 2u * nv] : 0.0;
                    keel::f64 tx = rx, ty = ry, tz = rz;
                    transformPt4(curM, isIdent, rx, ry, rz, tx, ty, tz);
                    ds.x.push_back(tx);
                    ds.y.push_back(ty);
                    if (hasZ || !isIdent) ds.z.push_back(tz);
                    if (fvcdVertRgb) {
                        const keel::f64 s = fvcdU8 ? (1.0 / 255.0) : 1.0;
                        ds.cdata.push_back(fvv[vi + 0u * nv] * s);
                        ds.cdata.push_back(fvv[vi + 1u * nv] * s);
                        ds.cdata.push_back(fvv[vi + 2u * nv] * s);
                    } else if (fvcdFaceRgb) {
                        const keel::f64 s = fvcdU8 ? (1.0 / 255.0) : 1.0;
                        ds.cdata.push_back(fvv[f + 0u * nf] * s);
                        ds.cdata.push_back(fvv[f + 1u * nf] * s);
                        ds.cdata.push_back(fvv[f + 2u * nf] * s);
                    } else if (fvcdVertScalar) {
                        ds.cdata.push_back(fvv[vi]);
                    } else if (fvcdFaceScalar) {
                        ds.cdata.push_back(fvv[f]);
                    }
                }
            }
            dst.datasets.push_back(keel::move(ds));
            return;
        }

        ds.kind = isWaterfall ? RenderChartKind::Waterfall : RenderChartKind::Polygon;
        ds.xRows = nf;
        ds.xCols = vpf;
        ds.x.reserve(nf * vpf);
        ds.y.reserve(nf * vpf);
        if (hasZ || !isIdent) ds.z.reserve(nf * vpf);
        if (fvcdVertRgb || fvcdFaceRgb) {
            ds.cdataCols = 3u;
            ds.cdata.reserve(nf * vpf * 3u);
        } else if (fvcdVertScalar || fvcdFaceScalar) {
            ds.cdataCols = 1u;
            ds.cdata.reserve(nf * vpf);
        }
        const keel::f64 qnan = keel::Limits<keel::f64>::quiet_nan();
        for (keel::usize f = 0u; f < nf; ++f) {
            for (keel::usize k = 0u; k < vpf; ++k) {
                const keel::f64 rawIdx = fv[f + k * nf];
                if (!keel::is_finite(rawIdx) || rawIdx < 1.0) {
                    ds.x.push_back(qnan);
                    ds.y.push_back(qnan);
                    if (hasZ || !isIdent) ds.z.push_back(qnan);
                    if (ds.cdataCols == 3u) {
                        ds.cdata.push_back(qnan); ds.cdata.push_back(qnan); ds.cdata.push_back(qnan);
                    } else if (ds.cdataCols == 1u) {
                        ds.cdata.push_back(qnan);
                    }
                } else {
                    const keel::usize vi = keel::min(nv - 1u, keel::as<keel::usize>(rawIdx - 1.0));
                    const keel::f64 rx = vtv[vi + 0u * nv];
                    const keel::f64 ry = vtv[vi + 1u * nv];
                    const keel::f64 rz = hasZ ? vtv[vi + 2u * nv] : 0.0;
                    keel::f64 tx = rx, ty = ry, tz = rz;
                    transformPt4(curM, isIdent, rx, ry, rz, tx, ty, tz);
                    ds.x.push_back(tx);
                    ds.y.push_back(ty);
                    if (hasZ || !isIdent) ds.z.push_back(tz);
                    if (fvcdVertRgb) {
                        const keel::f64 s = fvcdU8 ? (1.0 / 255.0) : 1.0;
                        ds.cdata.push_back(fvv[vi + 0u * nv] * s);
                        ds.cdata.push_back(fvv[vi + 1u * nv] * s);
                        ds.cdata.push_back(fvv[vi + 2u * nv] * s);
                    } else if (fvcdFaceRgb) {
                        const keel::f64 s = fvcdU8 ? (1.0 / 255.0) : 1.0;
                        ds.cdata.push_back(fvv[f + 0u * nf] * s);
                        ds.cdata.push_back(fvv[f + 1u * nf] * s);
                        ds.cdata.push_back(fvv[f + 2u * nf] * s);
                    } else if (fvcdVertScalar) {
                        ds.cdata.push_back(fvv[vi]);
                    } else if (fvcdFaceScalar) {
                        ds.cdata.push_back(fvv[f]);
                    }
                }
            }
        }
    } else {
        ds.kind = RenderChartKind::Polygon;
        ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
        ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
        if (scene.hasProperty(cid, "ZData")) {
            const Value zv = scene.getProperty(cid, "ZData", mr);
            if (zv.isNumeric() && !zv.isEmpty()) ds.z = extractVec1D(zv);
        }
        if (!isIdent) {
            const keel::usize n = keel::min(ds.x.size(), ds.y.size());
            const bool hadZ = !ds.z.empty();
            if (!hadZ) ds.z.resize(n, 0.0);
            for (keel::usize k = 0u; k < n; ++k) {
                keel::f64 tx = 0.0, ty = 0.0, tz = 0.0;
                transformPt4(curM, false, ds.x[k], ds.y[k], k < ds.z.size() ? ds.z[k] : 0.0, tx, ty, tz);
                ds.x[k] = tx; ds.y[k] = ty; ds.z[k] = tz;
            }
        }
        if (scene.hasProperty(cid, "CData")) {
            const Value cv = scene.getProperty(cid, "CData", mr);
            if (cv.isNumeric() && !cv.isEmpty()) {
                ds.cdataCols = 1u;
                ds.cdata = extractVec1D(cv);
            }
        }
    }
    dst.datasets.push_back(keel::move(ds));
}

void projectLightNode(const GraphicsScene &scene, NodeId cid,
                      const keel::f64 curM[16], bool isIdent,
                      RenderAxes &dst, keel::Allocator *mr)
{
    if (asciiEqualNoCase(scene.getProperty(cid, "Visible", mr).toString(), "off"))
        return;
    RenderLight lt;
    if (scene.hasProperty(cid, "Style"))
        lt.infinite = !asciiEqualNoCase(scene.getProperty(cid, "Style", mr).toString(), "local");
    if (scene.hasProperty(cid, "Position")) {
        const Value pv = scene.getProperty(cid, "Position", mr);
        if (pv.isNumeric() && pv.numel() >= 3u) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto pd = coerce::viewDouble(pv, scratch);
            keel::f64 dx = pd[0], dy = pd[1], dz = pd[2];
            if (!isIdent) {
                if (lt.infinite) {
                    dx = curM[0] * pd[0] + curM[4] * pd[1] + curM[8] * pd[2];
                    dy = curM[1] * pd[0] + curM[5] * pd[1] + curM[9] * pd[2];
                    dz = curM[2] * pd[0] + curM[6] * pd[1] + curM[10] * pd[2];
                } else {
                    transformPt4(curM, false, pd[0], pd[1], pd[2], dx, dy, dz);
                }
            }
            lt.dir[0] = dx; lt.dir[1] = dy; lt.dir[2] = dz;
        }
    }
    RenderRgb col;
    if (scene.hasProperty(cid, "Color") && extractRgb(scene.getProperty(cid, "Color", mr), col)) {
        lt.color[0] = keel::as<keel::f64>(col.r) / 255.0;
        lt.color[1] = keel::as<keel::f64>(col.g) / 255.0;
        lt.color[2] = keel::as<keel::f64>(col.b) / 255.0;
    }
    dst.lights.push_back(lt);
}

void projectGroupSubtree(const GraphicsScene &scene, NodeId gid,
                         keel::f64 axHeightPt, const keel::f64 parentM[16], bool parentIdent,
                         RenderAxes &dst, keel::Allocator *mr)
{
    if (!scene.hasNode(gid) || asciiEqualNoCase(scene.getProperty(gid, "Visible", mr).toString(), "off"))
        return;

    keel::f64 curM[16];
    for (keel::usize k = 0u; k < 16u; ++k) curM[k] = parentM[k];
    bool curIdent = parentIdent;
    if (scene.classOf(gid) == ClassId::HgTransform && scene.hasProperty(gid, "Matrix")) {
        const Value mv = scene.getProperty(gid, "Matrix", mr);
        if (mv.isNumeric() && mv.numel() == 16u) {
            keel::ArenaTemp scratch = keel::get_scratch(mr);
            const auto md = coerce::viewDouble(mv, scratch);
            mulMat4ColMajor(parentM, md.data(), curM);
            curIdent = false;
        }
    }

    const keel::ArrayRef<NodeId> kids = scene.childIds(gid);
    for (keel::usize i = 0u; i < kids.size(); ++i) {
        const NodeId cid = kids[i];
        if (!scene.hasNode(cid)) continue;
        const ClassId cls = scene.classOf(cid);
        if (cls == ClassId::Group || cls == ClassId::HgTransform) {
            projectGroupSubtree(scene, cid, axHeightPt, curM, curIdent, dst, mr);
        } else if (cls == ClassId::Light) {
            projectLightNode(scene, cid, curM, curIdent, dst, mr);
        } else if (cls == ClassId::Surface) {
            projectSurfaceWithTransform(scene, cid, curM, curIdent, dst, mr);
        } else if (cls == ClassId::Patch) {
            projectPatchWithTransform(scene, cid, curM, curIdent, dst, mr);
        } else if (cls == ClassId::Line || cls == ClassId::FunctionLine || cls == ClassId::ParameterizedFunctionLine) {
            RenderDataset ds;
            initBaseDataset(scene, cid, ds, mr);
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            const Value zd = scene.hasProperty(cid, "ZData") ? scene.getProperty(cid, "ZData", mr) : Value();
            const bool hasZ = !zd.isEmpty();
            if (hasZ) ds.z = extractVec1D(zd);
            else if (!curIdent) ds.z.resize(keel::min(ds.x.size(), ds.y.size()), 0.0);
            const keel::usize n = keel::min(ds.x.size(), ds.y.size());
            bool anyNonZeroZ = hasZ;
            if (!curIdent) {
                for (keel::usize k = 0u; k < n; ++k) {
                    const keel::f64 rz = (k < ds.z.size()) ? ds.z[k] : 0.0;
                    keel::f64 tx = 0.0, ty = 0.0, tz = 0.0;
                    transformPt4(curM, false, ds.x[k], ds.y[k], rz, tx, ty, tz);
                    ds.x[k] = tx; ds.y[k] = ty;
                    if (k < ds.z.size()) ds.z[k] = tz;
                    if (keel::is_finite(tz) && keel::abs(tz) > 1e-12) anyNonZeroZ = true;
                }
            }
            ds.kind = anyNonZeroZ ? RenderChartKind::Plot3 : RenderChartKind::Line;
            if (!anyNonZeroZ) ds.z.clear();
            dst.datasets.push_back(keel::move(ds));
        } else if (cls == ClassId::Scatter) {
            RenderDataset ds;
            initBaseDataset(scene, cid, ds, mr);
            ds.kind = RenderChartKind::Scatter;
            ds.x = extractVec1D(scene.getProperty(cid, "XData", mr));
            ds.y = extractVec1D(scene.getProperty(cid, "YData", mr));
            if (scene.hasProperty(cid, "ZData")) {
                const Value zv = scene.getProperty(cid, "ZData", mr);
                if (zv.isNumeric() && !zv.isEmpty()) ds.z = extractVec1D(zv);
            }
            if (scene.hasProperty(cid, "SizeData"))
                ds.sizes = extractVec1D(scene.getProperty(cid, "SizeData", mr));
            if (!curIdent) {
                const keel::usize n = keel::min(ds.x.size(), ds.y.size());
                if (ds.z.empty()) ds.z.resize(n, 0.0);
                for (keel::usize k = 0u; k < n; ++k) {
                    keel::f64 tx = 0.0, ty = 0.0, tz = 0.0;
                    transformPt4(curM, false, ds.x[k], ds.y[k], k < ds.z.size() ? ds.z[k] : 0.0, tx, ty, tz);
                    ds.x[k] = tx; ds.y[k] = ty; ds.z[k] = tz;
                }
            }
            dst.datasets.push_back(keel::move(ds));
        } else if (cls == ClassId::Text) {
            RenderDataset ds;
            initBaseDataset(scene, cid, ds, mr);
            ds.kind = RenderChartKind::Text;
            const Value pos = scene.getProperty(cid, "Position", mr);
            if (pos.numel() >= 2u) {
                keel::ArenaTemp scratch = keel::get_scratch(mr);
                const auto pv = coerce::viewDouble(pos, scratch);
                keel::f64 tx = pv[0], ty = pv[1], tz = pv.size() >= 3u ? pv[2] : 0.0;
                transformPt4(curM, curIdent, tx, ty, tz, tx, ty, tz);
                ds.x.push_back(tx); ds.y.push_back(ty); ds.z.push_back(tz);
            }
            ds.label = extractMultilineText(scene.getProperty(cid, "String", mr));
            ds.fontSize = bridgeFontSizeInPoints(scene, cid, axHeightPt, mr);
            if (!ds.hasColor) ds.color = RenderRgb(0, 0, 0);
            dst.datasets.push_back(keel::move(ds));
        }
    }
}

} // anonymous namespace

bool tryProject3dOrGroupChild(const GraphicsScene &scene, NodeId cid,
                              keel::f64 axHeightPt, RenderAxes &dst,
                              keel::Allocator *mr)
{
    static constexpr keel::f64 kEye[16] = {
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0
    };
    const ClassId cls = scene.classOf(cid);
    if (cls == ClassId::Light) {
        projectLightNode(scene, cid, kEye, true, dst, mr);
        return true;
    }
    if (cls == ClassId::Group || cls == ClassId::HgTransform) {
        projectGroupSubtree(scene, cid, axHeightPt, kEye, true, dst, mr);
        return true;
    }
    if (cls == ClassId::Surface) {
        projectSurfaceWithTransform(scene, cid, kEye, true, dst, mr);
        return true;
    }
    if (cls == ClassId::Patch) {
        projectPatchWithTransform(scene, cid, kEye, true, dst, mr);
        return true;
    }
    return false;
}

} // namespace numkit::gfx::detail
