#pragma once

#include <memory>
#include <utility>
#include <godot_cpp/classes/ref.hpp>
#include "delaunay_vertex.hpp"

namespace delaunay {

class DelaunayPlane;

class DelaunaySlice {
private:
    int64_t vertex_count;
    std::unique_ptr<godot::Ref<DelaunayVertex>[]> vertices;

    DelaunaySlice(const DelaunaySlice &left_slice, const DelaunaySlice &right_slice);

    static std::pair<godot::Ref<DelaunayVertex>, godot::Ref<DelaunayVertex>> find_base_edge(DelaunaySlice &left_slice, DelaunaySlice &right_slice);
public:
    DelaunaySlice(godot::Ref<DelaunayVertex> vertex1, godot::Ref<DelaunayVertex> vertex2);
    DelaunaySlice(godot::Ref<DelaunayVertex> vertex1, godot::Ref<DelaunayVertex> vertex2, godot::Ref<DelaunayVertex> vertex3);

    int64_t get_vertex_count() const;
    godot::Ref<DelaunayVertex> get_vertex_at(int64_t index) const;

    static DelaunaySlice merge(DelaunaySlice &left_slice, DelaunaySlice &right_slice);
};

}
