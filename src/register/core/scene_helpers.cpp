// src/register/core/scene_helpers.cpp
//
// Canonical Name-Value argument parsing shared across all graphics registration units.

#include "register/scene_helpers.hpp"

#include <numkit/value/error.hpp>
#include <numkit/value/struct_ops.hpp>

namespace numkit::gfx::detail {

void applyNameValuePairs(GraphicsScene &scene, NodeId id,
                         keel::ArrayRef<Value> args, keel::usize startIdx,
                         keel::Allocator *mr, bool skipParent)
{
    for (keel::usize i = startIdx; i < args.size();) {
        if (args[i].isStruct()) {
            const auto fields = numkit::structs::fieldNamesInOrder(args[i], mr);
            for (const auto &fn : fields) {
                if (skipParent && asciiEqualNoCase(fn, "Parent"))
                    continue;
                scene.setProperty(id, fn, numkit::structs::field(args[i], fn), mr);
            }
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
        if (!skipParent || !asciiEqualNoCase(args[i].toString(), "Parent"))
            scene.setProperty(id, args[i].toString(), args[i + 1], mr);
        i += 2;
    }
}

void applyNameValuePairsToAll(GraphicsScene &scene, keel::ArrayRef<NodeId> ids,
                              keel::ArrayRef<Value> args, keel::usize startIdx,
                              keel::Allocator *mr)
{
    for (NodeId id : ids)
        applyNameValuePairs(scene, id, args, startIdx, mr);
}

} // namespace numkit::gfx::detail
