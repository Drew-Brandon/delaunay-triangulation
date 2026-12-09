#pragma once

#include <set>
#include <tuple>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include "loop_iterator.hpp"

namespace delaunay {

class DelaunayVertex : public godot::RefCounted {
    GDCLASS(DelaunayVertex, godot::RefCounted);

public:
    class ClockCompare {
    private:
        const DelaunayVertex *origin_vertex;

    public:
        ClockCompare() = default;
        ClockCompare(const DelaunayVertex *origin_vertex);
        
        bool operator()(const DelaunayVertex *left_vertex, const DelaunayVertex *right_vertex) const;
    };

    typedef typename std::set<DelaunayVertex *, ClockCompare>::iterator Iterator;
    typedef LoopIterator<Iterator, Iterator::reference> LoopIterator;

private:
    godot::Vector2 position;
    std::set<DelaunayVertex *, ClockCompare> connected_vertices;

protected:
    static void _bind_methods();
    
public:
    DelaunayVertex();
    DelaunayVertex(godot::Vector2 position);

    godot::Vector2 get_position() const;
    void set_position(godot::Vector2 position);

    std::tuple<bool, Iterator, Iterator> connect_to(godot::Ref<DelaunayVertex> vertex);
    bool connect_to_simple(godot::Ref<DelaunayVertex> vertex);
    bool disconnect_from(godot::Ref<DelaunayVertex> vertex);
    Iterator disconnect_from_position(Iterator iterator);

    bool is_connected_to(godot::Ref<DelaunayVertex> vertex) const;
    godot::Ref<DelaunayVertex> get_connected_vertex_at(int64_t index) const;
    int64_t get_connected_vertices_count() const;
    bool viable_connection_to(godot::Ref<DelaunayVertex> vertex) const;

    Iterator connections_begin() const;
    Iterator connections_end() const;
    
    Iterator connections_find(godot::Ref<DelaunayVertex> vertex) const;
    Iterator connections_lower_bound(godot::Ref<DelaunayVertex> vertex) const;
    Iterator connections_upper_bound(godot::Ref<DelaunayVertex> vertex) const;

    static bool within_circumcircle(godot::Ref<DelaunayVertex> tri_vertex1, godot::Ref<DelaunayVertex> tri_vertex2, godot::Ref<DelaunayVertex> tri_vertex3, godot::Ref<DelaunayVertex> check_vertex);
};

}
