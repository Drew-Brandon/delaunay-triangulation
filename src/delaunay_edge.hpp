#pragma once
#include <optional>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace delaunay {

class DelaunayVertex;

class DelaunayEdge : public godot::RefCounted {
    GDCLASS(DelaunayEdge, godot::RefCounted);
    friend class DelaunayVertex;

private:
    real_t angle;
    DelaunayVertex *start_vertex;
    DelaunayVertex *end_vertex;

    bool set_vertices(godot::Ref<DelaunayVertex> start_vertex, godot::Ref<DelaunayVertex> end_vertex);    

    template<bool on_right>
    godot::Ref<DelaunayEdge> get_edge_in() const {
        auto connection_i = end_vertex->find_connection_to(start_vertex);
        ERR_FAIL_COND_V(!connection_i.has_value(), nullptr);
        ERR_FAIL_COND_V_MSG(
            connection_i == end_vertex->connections_end(),
            nullptr,
            "Couldn't find connection."
        );

        DelaunayVertex::LoopIterator connection_i_looped(
            connection_i.value(),
            end_vertex->connections_begin(),
            end_vertex->connections_end()
        );

        if constexpr (on_right) {
            connection_i_looped--;
        } else {
            connection_i_looped++;
        }

        return *connection_i_looped;
    }

    template<bool on_right>
    std::optional<bool> on_side(godot::Ref<DelaunayVertex> vertex) const {
        ERR_FAIL_NULL_V(vertex, {});

        std::optional<bool> counterclockwise_check;

        if constexpr (on_right) {
            counterclockwise_check = DelaunayVertex::is_counterclockwise(vertex, end_vertex, start_vertex);
        } else {
            counterclockwise_check = DelaunayVertex::is_counterclockwise(vertex, start_vertex, end_vertex);
        }

        ERR_FAIL_COND_V(!counterclockwise_check.has_value(), {});

        return counterclockwise_check.value();
    }

protected:
    static void _bind_methods();

public:
    DelaunayEdge() = default;

    real_t get_angle() const;
    godot::Ref<DelaunayVertex> get_start_vertex() const;
    godot::Ref<DelaunayVertex> get_end_vertex() const;

    std::optional<bool> on_left(godot::Ref<DelaunayVertex> vertex) const;
    std::optional<bool> on_right(godot::Ref<DelaunayVertex> vertex) const;
    godot::Ref<DelaunayEdge> get_next_left() const;
    godot::Ref<DelaunayEdge> get_previous_right() const;

    bool operator<(const DelaunayEdge &rhs) const;
    bool operator==(const DelaunayEdge &rhs) const;
    bool operator>(const DelaunayEdge &rhs) const;
};

}
