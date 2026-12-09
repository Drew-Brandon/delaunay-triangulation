#include <godot_cpp/core/print_string.hpp>
#include "delaunay_slice.hpp"
#include "delaunay_plane.hpp"

using namespace std;
using namespace godot;
using namespace delaunay;

DelaunaySlice::DelaunaySlice(const DelaunaySlice &left_slice, const DelaunaySlice &right_slice) : vertex_count(left_slice.vertex_count + right_slice.vertex_count), vertices(new Ref<DelaunayVertex>[vertex_count]) {
    int64_t merge_i = 0, left_i = 0, right_i = 0, remaining_i;
    const DelaunaySlice *remaining_slice;

    while (true) {
        if (left_slice.vertices[left_i]->get_position().y < right_slice.vertices[right_i]->get_position().y) {
            vertices[merge_i] = left_slice.vertices[left_i];
            left_i++;
        } else {
            vertices[merge_i] = right_slice.vertices[right_i];
            right_i++;
        }

        merge_i++;

        if (left_i >= left_slice.vertex_count) {
            remaining_i = right_i;
            remaining_slice = &right_slice;
            break;
        } else if (right_i >= right_slice.vertex_count) {
            remaining_i = left_i;
            remaining_slice = &left_slice;
            break;
        }
    }

    for (; remaining_i < remaining_slice->vertex_count; remaining_i++) {
        vertices[merge_i] = remaining_slice->vertices[remaining_i];
        merge_i++;
    }
}

DelaunaySlice::DelaunaySlice(Ref<DelaunayVertex> vertex1, Ref<DelaunayVertex> vertex2) : vertex_count(2), vertices(new Ref<DelaunayVertex>[2]) {
    vertex1->connect_to(vertex2);
    
    if (vertex1->get_position().y < vertex2->get_position().y) {
        vertices[0] = vertex1;
        vertices[1] = vertex2;
    } else {
        vertices[0] = vertex2;
        vertices[1] = vertex1;
    }
}

DelaunaySlice::DelaunaySlice(Ref<DelaunayVertex> vertex1, Ref<DelaunayVertex> vertex2, Ref<DelaunayVertex> vertex3) : vertex_count(3), vertices(new Ref<DelaunayVertex> [3]) {
    vertex1->connect_to(vertex2);
    vertex2->connect_to(vertex3);
    vertex3->connect_to(vertex1);
    
    Ref<DelaunayVertex> not_highest, not_lowest;

    if (vertex1->get_position().y < vertex2->get_position().y) {
        not_highest = vertex1;
        not_lowest = vertex2;
    } else {
        not_highest = vertex2;
        not_lowest = vertex1;
    }

    if (not_highest->get_position().y < vertex3->get_position().y) {
        vertices[0] = not_highest;
    } else {
        vertices[0] = vertex3;
        vertices[1] = not_highest;
        vertices[2] = not_lowest;
        return;
    }

    if (vertex3->get_position().y < not_lowest->get_position().y) {
        vertices[1] = vertex3;
        vertices[2] = not_lowest;
    } else {
        vertices[1] = not_lowest;
        vertices[2] = vertex3;
    }
}

int64_t DelaunaySlice::get_vertex_count() const {
    return vertex_count;
}

Ref<DelaunayVertex> DelaunaySlice::get_vertex_at(int64_t index) const {
    return vertices[index];
}

pair<Ref<DelaunayVertex>, Ref<DelaunayVertex>> DelaunaySlice::find_base_edge(DelaunaySlice &left_slice, DelaunaySlice &right_slice) {
    int64_t left_i = 0, right_i = 0;
    
    while (left_i < left_slice.vertex_count || right_i < right_slice.vertex_count) {
        Ref<DelaunayVertex> left_vertex = left_slice.vertices[left_i];
        Ref<DelaunayVertex> right_vertex = right_slice.vertices[right_i];

        if (left_vertex->viable_connection_to(right_vertex) &&
            right_vertex->viable_connection_to(left_vertex)) {
            return make_pair(left_vertex, right_vertex);
        }

        if (left_i >= left_slice.vertex_count || right_i >= right_slice.vertex_count) {
            if (left_i >= left_slice.vertex_count) {
                right_i++;
            } else {
                left_i++;
            }
            
            continue;
        }

        if (left_vertex->get_position().y < right_vertex->get_position().y) {
            left_i++;
        } else {
            right_i++;
        }
    }

    return make_pair(nullptr, nullptr);
}

Ref<DelaunayVertex> get_candidate(
    Ref<DelaunayVertex> origin_base_vertex,
    Ref<DelaunayVertex> other_base_vertex,
    Ref<DelaunayVertex> left_vertex,
    Ref<DelaunayVertex> right_vertex,
    bool turn_right
) {
    // Get the positions of the first and last potential candidates.
    const auto connections_begin = origin_base_vertex->connections_begin(), connections_end = origin_base_vertex->connections_end();
    auto start = DelaunayVertex::LoopIterator(
        origin_base_vertex->connections_find(other_base_vertex),
        connections_begin,
        connections_end
    );

    if (turn_right) {
        start--;
    } else {
        start++;
    }

    Vector2 opposite_direction = other_base_vertex->get_position().direction_to(origin_base_vertex->get_position());
    Ref<DelaunayVertex> dummy_opposite_vertex = memnew(DelaunayVertex);
    dummy_opposite_vertex->set_position(origin_base_vertex->get_position() + opposite_direction);

    auto stop = DelaunayVertex::LoopIterator(
        origin_base_vertex->connections_lower_bound(dummy_opposite_vertex),
        connections_begin,
        connections_end
    );

    float angle_to_dummy = origin_base_vertex->get_position().angle_to_point(dummy_opposite_vertex->get_position());
    float angle_to_stop = origin_base_vertex->get_position().angle_to_point((*stop)->get_position());

    if (turn_right && !Math::is_zero_approx(Math::angle_difference(angle_to_dummy, angle_to_stop))) {
        stop--;
    }

    if (start == stop) {
        return nullptr;
    }

    // Loop through connected vertices clockwise.
    auto current_candidate = start, next_candidate = start;
    
    if (turn_right) {
        next_candidate--;
    } else {
        next_candidate++;
    }

    while (next_candidate != stop && DelaunayVertex::within_circumcircle(
            Ref<DelaunayVertex>(*current_candidate),
            left_vertex,
            right_vertex,
            Ref<DelaunayVertex>(*next_candidate)
        )) {
        current_candidate = DelaunayVertex::LoopIterator(
            origin_base_vertex->disconnect_from_position(current_candidate),
            origin_base_vertex->connections_begin(),
            origin_base_vertex->connections_end()
        );

        if (turn_right) {
            next_candidate = --current_candidate;
            next_candidate--;
        } else {
            next_candidate = current_candidate;
            next_candidate++;
        }
    }
    
    return Ref<DelaunayVertex>(*current_candidate);
}

Ref<DelaunayVertex> get_left_candidate(Ref<DelaunayVertex> left_vertex, Ref<DelaunayVertex> right_vertex) {
    return get_candidate(left_vertex, right_vertex, left_vertex, right_vertex, false);
}

Ref<DelaunayVertex> get_right_candidate(Ref<DelaunayVertex> left_vertex, Ref<DelaunayVertex> right_vertex) {
    return get_candidate(right_vertex, left_vertex, left_vertex, right_vertex, true);
}

DelaunaySlice DelaunaySlice::merge(DelaunaySlice &left_slice, DelaunaySlice &right_slice) {
    auto [left_base_vertex, right_base_vertex] = find_base_edge(left_slice, right_slice);

    if (left_base_vertex.is_null() || right_base_vertex.is_null()) {
        return DelaunaySlice(left_slice, right_slice);
    }

    auto connect_result = left_base_vertex->connect_to(right_base_vertex);

    if (!std::get<0>(connect_result)) {
        print_error("Failed to connect base edge during merge.");
        return DelaunaySlice(left_slice, right_slice);
    }

    while (true) {
        Ref<DelaunayVertex> left_candidate = get_left_candidate(left_base_vertex, right_base_vertex); 
        Ref<DelaunayVertex> right_candidate = get_right_candidate(left_base_vertex, right_base_vertex);
        
        if (left_candidate.is_null() && right_candidate.is_null()) {
            break;
        } else if (right_candidate.is_null()) {
            right_base_vertex->connect_to(left_candidate);
            left_base_vertex = left_candidate;
        } else if (left_candidate.is_null()) {
            left_base_vertex->connect_to(right_candidate);
            right_base_vertex = right_candidate;
        } else if (DelaunayVertex::within_circumcircle(left_candidate, left_base_vertex, right_base_vertex, right_candidate)) {
            left_base_vertex->connect_to(right_candidate);
            right_base_vertex = right_candidate;
        } else {
            right_base_vertex->connect_to(left_candidate);
            left_base_vertex = left_candidate;
        }
    }

    return DelaunaySlice(left_slice, right_slice);
}
