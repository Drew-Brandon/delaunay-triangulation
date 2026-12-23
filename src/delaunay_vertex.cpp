#include <utility>
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/core/print_string.hpp>
#include "delaunay_edge.hpp"
#include "delaunay_vertex.hpp"

using namespace std;
using namespace godot;
using namespace delaunay;

bool DelaunayVertex::ConnectionCompare::operator()(Ref<DelaunayEdge> lhs, Ref<DelaunayEdge> rhs) const {
    return **lhs < **rhs;
}

void DelaunayVertex::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_position"), &DelaunayVertex::get_position);
    ClassDB::bind_method(D_METHOD("set_position", "position"), &DelaunayVertex::set_position);
    ClassDB::bind_method(D_METHOD("connect_to", "vertex"), &DelaunayVertex::connect_to_godot);
    ClassDB::bind_method(D_METHOD("disconnect_from", "vertex"), &DelaunayVertex::disconnect_from_godot);
    ClassDB::bind_method(D_METHOD("is_connected_to", "vertex"), &DelaunayVertex::is_connected_to);
    ClassDB::bind_method(D_METHOD("get_edge_at", "index"), &DelaunayVertex::get_edge_at);
    ClassDB::bind_method(D_METHOD("get_connected_vertices_count"), &DelaunayVertex::get_connected_vertices_count);
    ClassDB::bind_static_method("DelaunayVertex", D_METHOD("within_circumcircle", "tri_vertex1", "tri_vertex2", "tri_vertex3", "check_vertex"), &DelaunayVertex::within_circumcircle_circle_godot);
}

DelaunayVertex::DelaunayVertex() : connected_edges() {}

DelaunayVertex::DelaunayVertex(Vector2 position) :
    position(position), connected_edges() {}

Ref<DelaunayEdge> DelaunayVertex::get_edge_to(godot::Ref<DelaunayVertex> vertex) {
    ERR_FAIL_NULL_V(vertex, nullptr);

    Ref<DelaunayEdge> edge = memnew(DelaunayEdge);
    ERR_FAIL_COND_V(!edge->set_vertices(this, vertex), nullptr);
    
    return edge;
}

optional<DelaunayVertex::Iterator> DelaunayVertex::add_edge_to(Ref<DelaunayVertex> vertex) {
    Ref<DelaunayEdge> edge = get_edge_to(vertex);   
    ERR_FAIL_NULL_V(edge, {});

    auto edge_i = connected_edges.lower_bound(edge);

    if (edge_i != connected_edges.end())
    {
        ERR_FAIL_COND_V_MSG(
            edge_i->ptr()->end_vertex == *vertex,
            {},
            "Cannot have multiple edges between two vertices."
        );

        ERR_FAIL_COND_V_MSG(
            Math::is_equal_approx(edge_i->ptr()->angle, edge->angle),
            {},
            "Cannot have multiple edges share the same angle."
        );
    }

    return connected_edges.insert(edge_i, edge);
}

optional<DelaunayVertex::Iterator> DelaunayVertex::remove_edge_to(Ref<DelaunayVertex> vertex) {
    Ref<DelaunayEdge> edge = get_edge_to(vertex);
    ERR_FAIL_NULL_V(edge, {});

    auto edge_i = connected_edges.find(edge);

    ERR_FAIL_COND_V_MSG(
        edge_i == connected_edges.end(),
        {},
        "Cannot remove an edge that doesn't exist."
    );

    return connected_edges.erase(edge_i);
}

Vector2 DelaunayVertex::get_position() const {
    return position;
}

bool DelaunayVertex::set_position(godot::Vector2 position) {
    ERR_FAIL_COND_V_MSG(
        connected_edges.size() > 0,
        false,
        "Cannot move a delaunay vertex when it has connections."
    );

    this->position = position;
    return true;
}

optional<pair<DelaunayVertex::Iterator, DelaunayVertex::Iterator>> DelaunayVertex::connect_to(Ref<DelaunayVertex> vertex) {
    auto this_connection_result = add_edge_to(vertex);
    ERR_FAIL_COND_V(!this_connection_result.has_value(), {});

    auto other_connection_result = vertex->add_edge_to(this);

    if (!other_connection_result.has_value()) {
        remove_edge_to(vertex);
        ERR_FAIL_V({});
    }
    
    return make_pair(this_connection_result.value(), other_connection_result.value());
}

void DelaunayVertex::connect_to_godot(Ref<DelaunayVertex> vertex) {
    auto connection_result = connect_to(vertex);
    CRASH_COND(!connection_result.has_value());
}

optional<pair<DelaunayVertex::Iterator, DelaunayVertex::Iterator>> DelaunayVertex::disconnect_from(Ref<DelaunayVertex> vertex) {
    auto this_disconnection_result = remove_edge_to(vertex);
    ERR_FAIL_COND_V(!this_disconnection_result.has_value(), {});

    auto other_disconnection_result = vertex->remove_edge_to(this);

    if (!other_disconnection_result.has_value()) {
        add_edge_to(vertex);
        ERR_FAIL_V({});
    }

    return make_pair(this_disconnection_result.value(), other_disconnection_result.value());
}

void DelaunayVertex::disconnect_from_godot(godot::Ref<DelaunayVertex> vertex) {
    auto disconnection_result = disconnect_from(vertex);
    CRASH_COND(!disconnection_result.has_value());
}

optional<pair<DelaunayVertex::Iterator, DelaunayVertex::Iterator>> DelaunayVertex::disconnect_from_position(Iterator iterator) {
    Ref<DelaunayEdge> disconnected = *iterator;
    Iterator next = connected_edges.erase(iterator);
    
    auto other_disconnect_result = disconnected->end_vertex->remove_edge_to(this);

    if (!other_disconnect_result.has_value()) {
        connected_edges.insert(next, disconnected);
        ERR_FAIL_V({});
    }
    
    return make_pair(next, other_disconnect_result.value());
}

bool DelaunayVertex::is_connected_to(Ref<DelaunayVertex> vertex) {
    if (vertex.is_null()) {
        print_error("Cannot check for a connection to a null vertex.");
        return false;
    }

    return find_connection_to(vertex) != connected_edges.end();
}

Ref<DelaunayEdge> DelaunayVertex::get_edge_at(int64_t index) const {
    if (index >= connected_edges.size() || index < 0) {
        print_error(vformat("Couldn't find connected vertex at index %d.", index));
        return nullptr;
    }

    Iterator iterator = connected_edges.begin();

    for (int i = 0; i < index; i++) {
        iterator++;
    }

    return (*iterator);
}

int64_t DelaunayVertex::get_connected_vertices_count() const {
    return connected_edges.size();
}

DelaunayVertex::Iterator DelaunayVertex::connections_begin() const {
    return connected_edges.begin();
}

DelaunayVertex::Iterator DelaunayVertex::connections_end() const {
    return connected_edges.end();
}

optional<DelaunayVertex::Iterator> DelaunayVertex::find_connection_to(godot::Ref<DelaunayVertex> vertex) {
    auto edge = get_edge_to(vertex);
    ERR_FAIL_NULL_V(edge, {});

    return connected_edges.find(edge);
}

optional<DelaunayVertex::Iterator> DelaunayVertex::connections_lower_bound(godot::Ref<DelaunayVertex> vertex) {
    auto edge = get_edge_to(vertex);
    ERR_FAIL_NULL_V(edge, {});
    
    return connected_edges.lower_bound(edge);
}

optional<DelaunayVertex::Iterator> DelaunayVertex::connections_upper_bound(godot::Ref<DelaunayVertex> vertex) {
    auto edge = get_edge_to(vertex);
    ERR_FAIL_NULL_V(edge, {});
    
    return connected_edges.upper_bound(edge);
}

real_t determinant_of(real_t val00, real_t val01,
                    real_t val10, real_t val11) {
    return val00 * val11 - val01 * val10;
}

real_t determinant_of(real_t val00, real_t val01, real_t val02,
                    real_t val10, real_t val11, real_t val12,
                    real_t val20, real_t val21, real_t val22) {
    return val00 * determinant_of(
            val11, val12,
            val21, val22
        ) - val01 * determinant_of(
            val10, val12,
            val20, val22
        ) + val02 * determinant_of(
            val10, val11,
            val20, val21
        );
}

real_t determinant_of(real_t val00, real_t val01, real_t val02, real_t val03,
                    real_t val10, real_t val11, real_t val12, real_t val13,
                    real_t val20, real_t val21, real_t val22, real_t val23,
                    real_t val30, real_t val31, real_t val32, real_t val33) {
    return val00 * determinant_of(
            val11, val12, val13,
            val21, val22, val23,
            val31, val32, val33
        ) - val01 * determinant_of(
            val10, val12, val13,
            val20, val22, val23,
            val30, val32, val33
        ) + val02 * determinant_of(
            val10, val11, val13,
            val20, val21, val23,
            val30, val31, val33
        ) - val03 * determinant_of(
            val10, val11, val12,
            val20, val21, val22,
            val30, val31, val32
        );
}

optional<bool> DelaunayVertex::within_circumcircle(
    Ref<DelaunayVertex> tri_vertex1,
    Ref<DelaunayVertex> tri_vertex2,
    Ref<DelaunayVertex> tri_vertex3,
    Ref<DelaunayVertex> check_vertex
) {
    ERR_FAIL_NULL_V(tri_vertex1, {});
    ERR_FAIL_NULL_V(tri_vertex2, {});
    ERR_FAIL_NULL_V(tri_vertex3, {});
    ERR_FAIL_NULL_V(check_vertex, {});

    Vector2 tri_pos1 = tri_vertex1->get_position();
    Vector2 tri_pos2 = tri_vertex2->get_position();
    Vector2 tri_pos3 = tri_vertex3->get_position();
    Vector2 check_pos = check_vertex->get_position();

    auto counterclockwise_check = is_counterclockwise(tri_vertex1, tri_vertex2, tri_vertex3);
    ERR_FAIL_COND_V(!counterclockwise_check.has_value(), {});
    ERR_FAIL_COND_V_MSG(
        !counterclockwise_check.value(),
        {},
        vformat(
            "Triangle wasn't counterclockwise: %s->%s->%s",
            tri_pos1,
            tri_pos2,
            tri_pos3
        )
    );

    real_t determinant = determinant_of(
        tri_pos1.x, -tri_pos1.y, tri_pos1.x * tri_pos1.x + tri_pos1.y * tri_pos1.y, 1.f,
        tri_pos2.x, -tri_pos2.y, tri_pos2.x * tri_pos2.x + tri_pos2.y * tri_pos2.y, 1.f,
        tri_pos3.x, -tri_pos3.y, tri_pos3.x * tri_pos3.x + tri_pos3.y * tri_pos3.y, 1.f,
        check_pos.x, -check_pos.y, check_pos.x * check_pos.x + check_pos.y * check_pos.y, 1.f
    );

    return !Math::is_zero_approx(determinant) && determinant > 0.f;
}

bool DelaunayVertex::within_circumcircle_circle_godot(
    Ref<DelaunayVertex> tri_vertex1,
    Ref<DelaunayVertex> tri_vertex2,
    Ref<DelaunayVertex> tri_vertex3,
    Ref<DelaunayVertex> check_vertex
) {
    auto circumcircle_check = within_circumcircle(tri_vertex1, tri_vertex2, tri_vertex3, check_vertex);
    CRASH_COND(!circumcircle_check.has_value());
    return circumcircle_check.value();
}

optional<bool> DelaunayVertex::is_counterclockwise(
    Ref<DelaunayVertex> tri_vertex1,
    Ref<DelaunayVertex> tri_vertex2,
    Ref<DelaunayVertex> tri_vertex3
) {
    ERR_FAIL_NULL_V(tri_vertex1, {});
    ERR_FAIL_NULL_V(tri_vertex2, {});
    ERR_FAIL_NULL_V(tri_vertex3, {});

    Vector2 tri_pos1 = tri_vertex1->get_position();
    Vector2 tri_pos2 = tri_vertex2->get_position();
    Vector2 tri_pos3 = tri_vertex3->get_position();

    real_t determinant = determinant_of(
        tri_pos1.x, -tri_pos1.y, 1.f,
        tri_pos2.x, -tri_pos2.y, 1.f,
        tri_pos3.x, -tri_pos3.y, 1.f
    );

    return !Math::is_zero_approx(determinant) && determinant > 0.f;
}

bool DelaunayVertex::is_counterclockwise_godot(Ref<DelaunayVertex> tri_vertex1, Ref<DelaunayVertex> tri_vertex2, Ref<DelaunayVertex> tri_vertex3) {
    auto counterclockwise_check = is_counterclockwise(tri_vertex1, tri_vertex2, tri_vertex3);
    CRASH_COND(!counterclockwise_check.has_value());
    return counterclockwise_check.value();
}
