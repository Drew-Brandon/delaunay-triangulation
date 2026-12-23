#include "delaunay_edge.hpp"
#include "delaunay_vertex.hpp"

using namespace std;
using namespace godot;
using namespace delaunay;

void DelaunayEdge::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_angle"), &DelaunayEdge::get_angle);
    ClassDB::bind_method(D_METHOD("get_start_vertex"), &DelaunayEdge::get_start_vertex);
    ClassDB::bind_method(D_METHOD("get_end_vertex"), &DelaunayEdge::get_end_vertex);
}

bool DelaunayEdge::set_vertices(Ref<DelaunayVertex> start_vertex, Ref<DelaunayVertex> end_vertex) {
    ERR_FAIL_NULL_V(start_vertex, false);
    ERR_FAIL_NULL_V(end_vertex, false);
    ERR_FAIL_COND_V_MSG(*start_vertex == *end_vertex, false, "Cannot have an edge that connects a vertex to itself.");
    
    angle = fmod(
        (real_t)Math::TAU + start_vertex->position.angle_to_point(end_vertex->position),
        (real_t)Math::TAU
    );

    this->start_vertex = *start_vertex;
    this->end_vertex = *end_vertex;
    return true;
}

real_t DelaunayEdge::get_angle() const {
    return angle;
}

Ref<DelaunayVertex> DelaunayEdge::get_start_vertex() const {
    return start_vertex;
}

Ref<DelaunayVertex> DelaunayEdge::get_end_vertex() const {
    return end_vertex;
}

optional<bool> DelaunayEdge::on_left(Ref<DelaunayVertex> vertex) const {
    return on_side<false>(vertex);
}

optional<bool> DelaunayEdge::on_right(Ref<DelaunayVertex> vertex) const {
    return on_side<true>(vertex);
}

Ref<DelaunayEdge> DelaunayEdge::get_next_left() const {
    return get_edge_in<false>();
}

Ref<DelaunayEdge> DelaunayEdge::get_previous_right() const {
    return get_edge_in<true>();
}

bool DelaunayEdge::operator<(const DelaunayEdge &rhs) const {
    return !Math::is_equal_approx(angle, rhs.angle) && angle < rhs.angle;
}

bool DelaunayEdge::operator==(const DelaunayEdge &rhs) const {
    return Math::is_equal_approx(angle, rhs.angle);
}

bool DelaunayEdge::operator>(const DelaunayEdge &rhs) const {
    return !Math::is_equal_approx(angle, rhs.angle) && angle > rhs.angle;
}
