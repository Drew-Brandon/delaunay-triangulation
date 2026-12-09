#pragma once

#include <memory>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include "delaunay_vertex.hpp"

namespace delaunay {

class DelaunaySlice;

class DelaunayPlane : public godot::RefCounted {
    GDCLASS(DelaunayPlane, godot::RefCounted);

private:
    bool triangulated;
    int64_t vertex_count;
    std::unique_ptr<godot::Ref<DelaunayVertex>[]> vertices;

    DelaunaySlice triangulate_slice(int64_t start, int64_t end);

protected:
    static void _bind_methods();

public:
    DelaunayPlane() = default;
    DelaunayPlane(const godot::Array &array);

    int64_t get_vertex_count() const;
    godot::Ref<DelaunayVertex> get_vertex_at(int64_t index) const;
    void set_vertices(const godot::PackedVector2Array& vertices);
    void triangulate();
};

}
