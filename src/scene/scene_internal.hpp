// Internal helpers shared across graphics_scene implementation TUs.
#pragma once

#include <keel/core.h>
#include <keel/memory.h>
#include <keel/ref.h>
#include <keel/string.h>

#include <numkit/graphics/graphics_scene.hpp>
#include "scene/scene_state.hpp"

namespace numkit::gfx {

struct UiSceneAccess {
    static GraphicsScene::Impl &impl(GraphicsScene &s) noexcept;
    static const GraphicsScene::Impl &impl(const GraphicsScene &s) noexcept;
};

namespace detail {

inline constexpr keel::StringRef kPlaceholderClass = "matlab.graphics.GraphicsPlaceholder";

keel::String makeDefaultMapKey(const ClassSchema &target, const PropertySpec &spec);
Value makeHandleWithScene(keel::StringRef className, NodeId id, keel::i32 numericVal,
                          bool isHandle, keel::Allocator *mr);
keel::StringRef resolveHiddenPropAlias(const GraphicsScene &scene,
                                       const GraphicsNode *n,
                                       keel::StringRef rawProp) noexcept;
bool isLegacyNoOpProp(ClassId cls, keel::StringRef rawProp) noexcept;

Value makeVec3Local(keel::f64 a, keel::f64 b, keel::f64 c, keel::Allocator *mr);
Value makeVec4Local(keel::f64 a, keel::f64 b, keel::f64 c, keel::f64 d, keel::Allocator *mr);
void figureSizePx(const GraphicsScene &scene, NodeId anyId,
                  keel::f64 &figW, keel::f64 &figH, keel::Allocator *res);
void buildNiceTicks(keel::f64 lo, keel::f64 hi, bool isLog,
                    keel::f64 axisPt, bool isHorizontal,
                    Value &ticksOut, Value &labelsOut, keel::Allocator *mr);

void scanNumericBounds(const Value &v, keel::f64 &lo, keel::f64 &hi, bool &any) noexcept;
void computeNiceLimitRange(keel::f64 dmin, keel::f64 dmax, keel::StringRef method,
                           bool isLog, keel::f64 axisPt, bool isHorizontal,
                           keel::f64 &loOut, keel::f64 &hiOut,
                           bool snapAllEdges = false) noexcept;

keel::StringRef effectiveNodeClassName(const GraphicsNode &n) noexcept;
void validateUiParentForClass(const GraphicsScene &scene, ClassId childCls,
                              const GraphicsNode *parentNode, keel::StringRef caller);
void onUiChildAttached(GraphicsScene &scene, NodeId parentId, NodeId childId, keel::Allocator *mr);
void onUiChildDetached(GraphicsScene &scene, NodeId oldParentId, NodeId childId, keel::Allocator *mr);
bool tryGetUiDynamicProperty(const GraphicsScene &scene, const GraphicsNode &n,
                             keel::StringRef prop, Value &out, keel::Allocator *mr);
bool trySetUiDynamicProperty(GraphicsScene &scene, GraphicsNode &n,
                             keel::StringRef prop, const Value &val, keel::Allocator *mr);
void extendUiGridTrackCellIfNeeded(GraphicsNode &gridNode, keel::StringRef propName,
                                   keel::usize minCount, keel::Allocator *mr);

struct ScannedAxesBounds {
    bool hasImage = false;
    bool hasNonImage = false;
    bool hasHistogram = false;
    bool hasNonHistChart = false;
    bool hasQuiver = false;
    bool hasNonQuiverChart = false;
    bool hasContour = false;
    bool hasNonContourChart = false;
    bool hasStem = false;
    bool hasNonStemChart = false;
    bool barCatAxisX = false;
    bool barCatAxisY = false;
    bool hasBaseZero = false;
    bool anyX = false, anyY = false, anyZ = false, anyC = false;
    bool isView3D = false;
    keel::f64 viewAz = 0.0, viewEl = 90.0;
    keel::f64 baseVal = 0.0;
    keel::f64 xmin = 0.0, xmax = 0.0;
    keel::f64 ymin = 0.0, ymax = 0.0;
    keel::f64 zmin = 0.0, zmax = 0.0;
    keel::f64 cmin = 0.0, cmax = 0.0;
};

} // namespace detail
} // namespace numkit::gfx
