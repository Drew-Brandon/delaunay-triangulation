#pragma once

#include <optional>
#include <godot_cpp/classes/ref.hpp>
#include "delaunay_edge.hpp"

namespace delaunay {

class DelaunayVertex;
class DelaunayPlane;

class DelaunaySlice {
private:
    godot::Ref<DelaunayEdge> left_edge, right_edge;

    DelaunaySlice(godot::Ref<DelaunayVertex> vertex1, godot::Ref<DelaunayVertex> vertex2);
    DelaunaySlice(godot::Ref<DelaunayVertex> vertex1, godot::Ref<DelaunayVertex> vertex2, godot::Ref<DelaunayVertex> vertex3);
    DelaunaySlice(const DelaunaySlice &left_slice, const DelaunaySlice &right_slice);
public:
    static std::optional<DelaunaySlice> create_from_2_vertices(godot::Ref<DelaunayVertex> vertex1, godot::Ref<DelaunayVertex> vertex2);
    static std::optional<DelaunaySlice> create_from_3_vertices(godot::Ref<DelaunayVertex> vertex1, godot::Ref<DelaunayVertex> vertex2, godot::Ref<DelaunayVertex> vertex3);
    static std::optional<DelaunaySlice> merge(const DelaunaySlice &left_slice, const DelaunaySlice &right_slice);
};

}
