#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include "delaunay_plane.hpp"
#include "delaunay_slice.hpp"

using namespace std;
using namespace godot;
using namespace delaunay;

void DelaunayPlane::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_vertex_count"), &DelaunayPlane::get_vertex_count);
    ClassDB::bind_method(D_METHOD("get_vertex_at", "index"), &DelaunayPlane::get_vertex_at);
    ClassDB::bind_method(D_METHOD("set_vertices", "vertices"), &DelaunayPlane::set_vertices);
    ClassDB::bind_method(D_METHOD("triangulate"), &DelaunayPlane::triangulate);
}

DelaunayPlane::DelaunayPlane(const Array &array) {
    set_vertices(array);
}

int64_t DelaunayPlane::get_vertex_count() const {
    return vertex_count;
}

Ref<DelaunayVertex> DelaunayPlane::get_vertex_at(int64_t index) const {
    if (index >= vertex_count || index < 0) {
        print_error(vformat("Couldn't find vertex at index %d.", index));
        return nullptr;
    }

    return vertices[index];
}

void DelaunayPlane::set_vertices(const PackedVector2Array& vertices) {
    vertex_count = vertices.size();

    if (vertex_count == 0) {
        this->vertices.reset();
        return;
    }

    this->vertices = unique_ptr<Ref<DelaunayVertex>[]>(new Ref<DelaunayVertex>[vertex_count]);
    
    for (int64_t i = 0; i < vertices.size(); i++) {
        this->vertices[i] = memnew(DelaunayVertex);
        this->vertices[i]->set_position(static_cast<Vector2>(vertices[i]));
    }
}

DelaunaySlice DelaunayPlane::triangulate_slice(int64_t start, int64_t end) {
    int64_t slice_size = end - start;

    switch (slice_size) {
        case 3:
            return DelaunaySlice(vertices[start], vertices[start + 1], vertices[start + 2]);
        
        case 2:
            return DelaunaySlice(vertices[start], vertices[start + 1]);

        default:
            int64_t middle = slice_size / 2 + start;
            DelaunaySlice slice1 = triangulate_slice(start, middle);
            DelaunaySlice slice2 = triangulate_slice(middle, end);

            return DelaunaySlice::merge(slice1, slice2);
    }
}

void DelaunayPlane::triangulate() {
    if (vertex_count <= 2) {
        return;
    }

    triangulate_slice(0, vertex_count);
}
