#include <godot_cpp/core/print_string.hpp>
#include "delaunay_vertex.hpp"
#include "delaunay_slice.hpp"
#include "delaunay_plane.hpp"
#include "delaunay_edge.hpp"

using namespace std;
using namespace godot;
using namespace delaunay;

DelaunaySlice::DelaunaySlice(Ref<DelaunayVertex> vertex1, Ref<DelaunayVertex> vertex2) {
    ERR_FAIL_NULL(vertex1);
    ERR_FAIL_NULL(vertex2);

    Vector2 vertex1_position = vertex1->get_position();
    Vector2 vertex2_position = vertex2->get_position();

    if (Math::is_equal_approx(vertex1_position.x, vertex2_position.x)) {
        ERR_FAIL_COND_MSG(
            vertex1_position.y > vertex2_position.y,
            "Vertices should be ordered from bottom to top when their x-coordinates are equal for slices."
        );
    } else {
        ERR_FAIL_COND_MSG(
            vertex1_position.x > vertex2_position.x,
            "Vertices should be ordered from left to right for slices."
        );
    }

    auto connection_result = vertex1->connect_to(vertex2);
    ERR_FAIL_COND(!connection_result.has_value());

    auto [left_edge_i, right_edge_i] = connection_result.value();
    left_edge = *left_edge_i;
    right_edge = *right_edge_i;
}

DelaunaySlice::DelaunaySlice(Ref<DelaunayVertex> vertex1, Ref<DelaunayVertex> vertex2, Ref<DelaunayVertex> vertex3) {
    ERR_FAIL_NULL(vertex1);
    ERR_FAIL_NULL(vertex2);
    ERR_FAIL_NULL(vertex3);

    Vector2 vertex1_position = vertex1->get_position();
    Vector2 vertex2_position = vertex2->get_position();
    Vector2 vertex3_position = vertex3->get_position();

    if (Math::is_equal_approx(vertex1_position.x, vertex2_position.x)) {
        ERR_FAIL_COND_MSG(
            vertex1_position.y > vertex2_position.y,
            "Vertices should be ordered from bottom to top when their x-coordinates are equal for slices."
        );
    } else {
        ERR_FAIL_COND_MSG(
            vertex1_position.x > vertex2_position.x,
            "Vertices should be ordered from left to right for slices."
        );
    }

    if (Math::is_equal_approx(vertex2_position.x, vertex3_position.x)) {
        ERR_FAIL_COND_MSG(
            vertex2_position.y > vertex3_position.y,
            "Vertices should be ordered from bottom to top when their x-coordinates are equal for slices."
        );
    } else {
        ERR_FAIL_COND_MSG(
            vertex2_position.x > vertex3_position.x,
            "Vertices should be ordered from left to right for slices."
        );
    }
    
    auto connection_1_result = vertex1->connect_to(vertex2);
    ERR_FAIL_COND(!connection_1_result.has_value());

    auto connection_2_result = vertex2->connect_to(vertex3);
    ERR_FAIL_COND(!connection_2_result.has_value());
    
    auto counterclockwise_check = DelaunayVertex::is_counterclockwise(vertex1, vertex2, vertex3);
    ERR_FAIL_COND(!counterclockwise_check.has_value());

    if (counterclockwise_check.value()) {
        auto connection_3_result = vertex3->connect_to(vertex1);
        ERR_FAIL_COND(!connection_3_result.has_value());

        auto left_edge_i = connection_1_result.value().first;
        auto right_edge_i = connection_2_result.value().second;

        left_edge = *left_edge_i;
        right_edge = *right_edge_i;
        return;
    }

    counterclockwise_check = DelaunayVertex::is_counterclockwise(vertex1, vertex3, vertex2);
    ERR_FAIL_COND(!counterclockwise_check.has_value());

    if (counterclockwise_check.value()) {
        auto connection_3_result = vertex3->connect_to(vertex1);
        ERR_FAIL_COND(!connection_3_result.has_value());

        auto [right_edge_i, left_edge_i] = connection_3_result.value();
        left_edge = *left_edge_i;
        right_edge = *right_edge_i;
        return;
    }

    auto left_edge_i = connection_1_result.value().first;
    auto right_edge_i = connection_2_result.value().second;

    left_edge = *left_edge_i;
    right_edge = *right_edge_i;
}

optional<pair<Ref<DelaunayEdge>, Ref<DelaunayEdge>>> find_base_edge(
    Ref<DelaunayEdge> inner_left_edge,
    Ref<DelaunayEdge> inner_right_edge
) {
    while (true) {
        auto left_check = inner_left_edge->on_left(inner_right_edge->get_start_vertex());
        ERR_FAIL_COND_V(!left_check.has_value(), {});

        if (left_check.value()) {
            inner_left_edge = inner_left_edge->get_next_left();
            ERR_FAIL_NULL_V(inner_left_edge, {});
            continue;
        }
        
        auto right_check = inner_right_edge->on_right(inner_left_edge->get_start_vertex());
        ERR_FAIL_COND_V(!right_check.has_value(), {});
        
        if (right_check.value()) {
            inner_right_edge = inner_right_edge->get_previous_right();
            ERR_FAIL_NULL_V(inner_right_edge, {});
        } else {
            break;
        }
    }

    return make_pair(inner_left_edge, inner_right_edge);
}

template<bool on_right>
optional<Ref<DelaunayVertex>> get_candidate(
    Ref<DelaunayVertex> origin_base_vertex,
    Ref<DelaunayVertex> other_base_vertex
) {
    auto find_result = origin_base_vertex->find_connection_to(other_base_vertex);
    ERR_FAIL_COND_V(!find_result.has_value(), {});

    auto start = DelaunayVertex::LoopIterator(
        find_result.value(),
        origin_base_vertex->connections_begin(),
        origin_base_vertex->connections_end()
    );

    if constexpr (on_right) {
        start++;
    } else {
        start--;
    }

    Vector2 opposite_direction = other_base_vertex->get_position().direction_to(origin_base_vertex->get_position());
    Ref<DelaunayVertex> dummy_opposite_vertex = memnew(DelaunayVertex);
    dummy_opposite_vertex->set_position(origin_base_vertex->get_position() + opposite_direction);
    auto closest_result = origin_base_vertex->get_closest_connection<!on_right>(dummy_opposite_vertex);
    ERR_FAIL_COND_V(!closest_result.has_value(), {});
    
    Ref<DelaunayEdge> stop = *closest_result.value();

    if (*start == stop) {
        return nullptr;
    }

    auto current_candidate = start, next_candidate = start;
    
    if constexpr (on_right) {
        next_candidate++;
    } else {
        next_candidate--;
    }

    Ref<DelaunayVertex> left_vertex, right_vertex;

    if constexpr (on_right) {
        left_vertex = other_base_vertex;
        right_vertex = origin_base_vertex;
    } else {
        left_vertex = origin_base_vertex;
        right_vertex = other_base_vertex;
    }

    while (*next_candidate != stop) {
        optional<bool> circumcircle_check;
        
        if constexpr (on_right) {
            circumcircle_check = DelaunayVertex::within_circumcircle(
                left_vertex,
                right_vertex,
                (*current_candidate)->get_end_vertex(),
                (*next_candidate)->get_end_vertex()
            );
        } else {
            circumcircle_check = DelaunayVertex::within_circumcircle(
                (*current_candidate)->get_end_vertex(),
                left_vertex,
                right_vertex,
                (*next_candidate)->get_end_vertex()
            );
        }
        
        ERR_FAIL_COND_V(!circumcircle_check.has_value(), {});

        if (!circumcircle_check.value()) {
            break;
        }

        auto disconnection_result = origin_base_vertex->disconnect_from_position(current_candidate);
        ERR_FAIL_COND_V(!disconnection_result.has_value(), {});
        
        current_candidate = DelaunayVertex::LoopIterator(
            disconnection_result.value().first,
            origin_base_vertex->connections_begin(),
            origin_base_vertex->connections_end()
        );

        if constexpr (on_right) {
            next_candidate = current_candidate;
            next_candidate++;
        } else {
            next_candidate = --current_candidate;
            next_candidate--;
        }
    }
    
    return (*current_candidate)->get_end_vertex();
}

DelaunaySlice::DelaunaySlice(const DelaunaySlice &left_slice, const DelaunaySlice &right_slice) {
    Ref<DelaunayEdge> outter_left_edge = left_slice.left_edge;
    Ref<DelaunayEdge> outter_right_edge = right_slice.right_edge;

    auto base_result = find_base_edge(
        left_slice.right_edge,
        right_slice.left_edge
    );
    ERR_FAIL_COND(!base_result.has_value());

    auto [inner_left_edge, inner_right_edge] = base_result.value();
    Ref<DelaunayVertex> left_base_vertex = inner_left_edge->get_start_vertex();
    Ref<DelaunayVertex> right_base_vertex = inner_right_edge->get_start_vertex();
    
    auto connection_result = right_base_vertex->connect_to(left_base_vertex);
    ERR_FAIL_COND(!connection_result.has_value());
    auto [right_base_edge_i, left_base_edge_i] = connection_result.value();

    if (left_base_vertex == outter_left_edge->get_start_vertex()) {
        outter_left_edge = *left_base_edge_i;
    }

    if (right_base_vertex == outter_right_edge->get_start_vertex()) {
        outter_right_edge = *right_base_edge_i;
    }

    while (true) {
        auto left_candidate_result = get_candidate<false>(left_base_vertex, right_base_vertex);
        ERR_FAIL_COND(!left_candidate_result.has_value());
        Ref<DelaunayVertex> left_candidate = left_candidate_result.value();
        
        auto right_candidate_result = get_candidate<true>(right_base_vertex, left_base_vertex);
        ERR_FAIL_COND(!right_candidate_result.has_value());
        Ref<DelaunayVertex> right_candidate = right_candidate_result.value();

        if (left_candidate == nullptr && right_candidate == nullptr) {
            break;
        } else if (right_candidate == nullptr) {
            connection_result = right_base_vertex->connect_to(left_candidate);
            left_base_vertex = left_candidate;
        } else if (left_candidate == nullptr) {
            connection_result = left_base_vertex->connect_to(right_candidate);
            right_base_vertex = right_candidate;
        } else {
            auto circumcircle_check = DelaunayVertex::within_circumcircle(
                left_candidate,
                left_base_vertex,
                right_base_vertex,
                right_candidate
            );
            
            ERR_FAIL_COND(!circumcircle_check.has_value());

            if (circumcircle_check.value()) {
                connection_result = left_base_vertex->connect_to(right_candidate);
                right_base_vertex = right_candidate;
            } else {
                connection_result = right_base_vertex->connect_to(left_candidate);
                left_base_vertex = left_candidate;
            }
        }

        ERR_FAIL_COND(!connection_result.has_value());
    }

    left_edge = outter_left_edge;
    right_edge = outter_right_edge;
}

optional<DelaunaySlice> DelaunaySlice::create_from_2_vertices(Ref<DelaunayVertex> vertex1, Ref<DelaunayVertex> vertex2) {
    DelaunaySlice slice(vertex1, vertex2);
    ERR_FAIL_COND_V(slice.left_edge == nullptr || slice.right_edge == nullptr, {});
    return slice;
}

optional<DelaunaySlice> DelaunaySlice::create_from_3_vertices(Ref<DelaunayVertex> vertex1, Ref<DelaunayVertex> vertex2, Ref<DelaunayVertex> vertex3) {
    DelaunaySlice slice(vertex1, vertex2, vertex3);
    ERR_FAIL_COND_V(slice.left_edge == nullptr || slice.right_edge == nullptr, {});
    return slice;
}

optional<DelaunaySlice> DelaunaySlice::merge(const DelaunaySlice &left_slice, const DelaunaySlice &right_slice) {
    DelaunaySlice slice(left_slice, right_slice);
    ERR_FAIL_COND_V(slice.left_edge == nullptr || slice.right_edge == nullptr, {});
    return slice;
}
