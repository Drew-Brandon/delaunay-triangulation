#pragma once

#include <set>
#include <tuple>
#include <optional>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include "loop_iterator.hpp"

namespace delaunay {

class DelaunayEdge;

class DelaunayVertex : public godot::RefCounted {
    GDCLASS(DelaunayVertex, godot::RefCounted);
    friend class DelaunayEdge;

private:
    struct ConnectionCompare {
        bool operator()(godot::Ref<DelaunayEdge> lhs, godot::Ref<DelaunayEdge> rhs) const;
    };

public:
    typedef typename std::set<godot::Ref<DelaunayEdge>, ConnectionCompare>::iterator Iterator;
    typedef LoopIterator<Iterator, Iterator::reference> LoopIterator;

private:
    godot::Vector2 position;
    std::set<godot::Ref<DelaunayEdge>, ConnectionCompare> connected_edges;
    
    godot::Ref<DelaunayEdge> get_edge_to(godot::Ref<DelaunayVertex> vertex);
    std::optional<Iterator> add_edge_to(godot::Ref<DelaunayVertex> vertex);
    std::optional<Iterator> remove_edge_to(godot::Ref<DelaunayVertex> vertex);

protected:
    static void _bind_methods();
    
public:
    DelaunayVertex();
    DelaunayVertex(godot::Vector2 position);

    godot::Vector2 get_position() const;
    bool set_position(godot::Vector2 position);

    std::optional<std::pair<Iterator, Iterator>> connect_to(godot::Ref<DelaunayVertex> vertex);
    void connect_to_godot(godot::Ref<DelaunayVertex> vertex);

    std::optional<std::pair<Iterator, Iterator>> disconnect_from(godot::Ref<DelaunayVertex> vertex);
    void disconnect_from_godot(godot::Ref<DelaunayVertex> vertex);
    std::optional<std::pair<Iterator, Iterator>> disconnect_from_position(Iterator iterator);

    bool is_connected_to(godot::Ref<DelaunayVertex> vertex);
    godot::Ref<DelaunayEdge> get_edge_at(int64_t index) const;
    int64_t get_connected_vertices_count() const;

    Iterator connections_begin() const;
    Iterator connections_end() const;
    
    std::optional<Iterator> find_connection_to(godot::Ref<DelaunayVertex> vertex);
    std::optional<Iterator> connections_lower_bound(godot::Ref<DelaunayVertex> vertex);
    std::optional<Iterator> connections_upper_bound(godot::Ref<DelaunayVertex> vertex);

    template<bool counterclockwise>
    std::optional<LoopIterator> get_closest_connection(godot::Ref<DelaunayVertex> vertex) {
        ERR_FAIL_COND_V(connected_edges.size() == 0, {});
        ERR_FAIL_NULL_V(vertex, {});

        godot::Ref<DelaunayEdge> edge = get_edge_to(vertex);
        ERR_FAIL_NULL_V(edge, {});

        LoopIterator closest(
            connected_edges.lower_bound(edge),
            connected_edges.begin(),
            connected_edges.end()
        );

        if constexpr (counterclockwise) {
            if (***closest == **edge) {
                return closest;
            } else {
                return --closest;
            }
        } else {
            return closest;
        }
    }

    static std::optional<bool> within_circumcircle(godot::Ref<DelaunayVertex> tri_vertex1, godot::Ref<DelaunayVertex> tri_vertex2, godot::Ref<DelaunayVertex> tri_vertex3, godot::Ref<DelaunayVertex> check_vertex);
    static bool within_circumcircle_circle_godot(godot::Ref<DelaunayVertex> tri_vertex1, godot::Ref<DelaunayVertex> tri_vertex2, godot::Ref<DelaunayVertex> tri_vertex3, godot::Ref<DelaunayVertex> check_vertex);

    static std::optional<bool> is_counterclockwise(godot::Ref<DelaunayVertex> tri_vertex1, godot::Ref<DelaunayVertex> tri_vertex2, godot::Ref<DelaunayVertex> tri_vertex3);
    static bool is_counterclockwise_godot(godot::Ref<DelaunayVertex> tri_vertex1, godot::Ref<DelaunayVertex> tri_vertex2, godot::Ref<DelaunayVertex> tri_vertex3);
};

}
