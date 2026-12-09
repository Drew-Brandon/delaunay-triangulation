#include <utility>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/core/print_string.hpp>
#include "delaunay_vertex.hpp"

using namespace std;
using namespace godot;
using namespace delaunay;

DelaunayVertex::ClockCompare::ClockCompare(const DelaunayVertex *origin_vertex) : origin_vertex(origin_vertex) {}

real_t uniform_angle(real_t angle) {
    return fmod((float)Math::TAU + angle, (float)Math::TAU);
}

bool DelaunayVertex::ClockCompare::operator()(const DelaunayVertex *left_vertex, const DelaunayVertex *right_vertex) const {
    Vector2 origin_position = origin_vertex == nullptr ? Vector2() : origin_vertex->get_position();
    
    real_t left_angle = origin_position.angle_to_point(left_vertex->get_position());
    real_t right_angle = origin_position.angle_to_point(right_vertex->get_position());

    return uniform_angle(left_angle) < uniform_angle(right_angle);
}

void DelaunayVertex::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_position"), &DelaunayVertex::get_position);
    ClassDB::bind_method(D_METHOD("set_position", "position"), &DelaunayVertex::set_position);
    ClassDB::bind_method(D_METHOD("connect_to", "vertex"), &DelaunayVertex::connect_to_simple);
    ClassDB::bind_method(D_METHOD("disconnect_from", "vertex"), &DelaunayVertex::disconnect_from);
    ClassDB::bind_method(D_METHOD("is_connected_to", "vertex"), &DelaunayVertex::is_connected_to);
    ClassDB::bind_method(D_METHOD("get_connected_vertex_at", "index"), &DelaunayVertex::get_connected_vertex_at);
    ClassDB::bind_method(D_METHOD("get_connected_vertices_count"), &DelaunayVertex::get_connected_vertices_count);
    ClassDB::bind_method(D_METHOD("viable_connection_to", "vertex"), &DelaunayVertex::viable_connection_to);
    ClassDB::bind_static_method("DelaunayVertex", D_METHOD("within_circumcircle", "tri_vertex1", "tri_vertex2", "tri_vertex3", "check_vertex"), &DelaunayVertex::within_circumcircle);
}

DelaunayVertex::DelaunayVertex() : connected_vertices(ClockCompare(this)) {}

DelaunayVertex::DelaunayVertex(Vector2 position) :
    position(position), connected_vertices(ClockCompare(this)) {}

Vector2 DelaunayVertex::get_position() const {
    return position;
}

void DelaunayVertex::set_position(godot::Vector2 position) {
    if (connected_vertices.size() > 0) {
        print_error("Cannot move a delaunay vertex when it has connections.");
        return;
    }

    this->position = position;
}

tuple<bool, DelaunayVertex::Iterator, DelaunayVertex::Iterator> DelaunayVertex::connect_to(Ref<DelaunayVertex> vertex) {
    if (vertex == nullptr) {
        print_error("Cannot connect to null vertex.");
        return {false, connected_vertices.end(), connected_vertices.end()};
    }
    
    pair<Iterator, bool> result1 = connected_vertices.insert(*vertex);
    pair<Iterator, bool> result2 = vertex->connected_vertices.insert(this);

    CRASH_COND_MSG(result1.second != result2.second, "Vertex connection unsuccessful.");
    
    if (result1.second) {
        reference();
        vertex->reference();
    }
    
    return {result1.second, result1.first, result2.first};
}

bool DelaunayVertex::connect_to_simple(Ref<DelaunayVertex> vertex) {
    return std::get<0>(connect_to(vertex));
}

bool DelaunayVertex::disconnect_from(Ref<DelaunayVertex> vertex) {
    if (vertex.is_null()) {
        print_error("Cannot disconnect from a null vertex");
        return false;
    }

    size_t result1 = connected_vertices.erase(*vertex);
    size_t result2 = vertex->connected_vertices.erase(this);

    CRASH_COND_MSG(result1 != result2, vformat("Disconnected %d vertices from vertex, but only %d vertices from the other.", result1, result2));
    CRASH_COND_MSG(result1 > 1, vformat("Disconnected %d vertices, even though only one disconnection should have occured.", result1));

    if (result1 == 1) {
        unreference();
        vertex->unreference();
    }

    return result1 == 1;
}

DelaunayVertex::Iterator DelaunayVertex::disconnect_from_position(Iterator iterator) {
    Ref<DelaunayVertex> disconnected = *iterator;
    Iterator next = connected_vertices.erase(iterator);
    
    size_t result = disconnected->connected_vertices.erase(this);
    CRASH_COND_MSG(result != 1, vformat("Disconnected %d vertices from the other vertex, even though it only should have been one.", result));

    unreference();
    disconnected->unreference();
    return next;
}

bool DelaunayVertex::is_connected_to(Ref<DelaunayVertex> vertex) const {
    if (vertex.is_null()) {
        print_error("Cannot check for a connection to a null vertex.");
        return false;
    }

    return connected_vertices.find(*vertex) != connected_vertices.end();
}

Ref<DelaunayVertex> DelaunayVertex::get_connected_vertex_at(int64_t index) const {
    if (index >= connected_vertices.size() || index < 0) {
        print_error(vformat("Couldn't find connected vertex at index %d.", index));
        return nullptr;
    }

    Iterator iterator = connected_vertices.begin();

    for (int i = 0; i < index; i++) {
        iterator++;
    }

    return *iterator;
}

bool lines_intersect(Vector2 p1, Vector2 q1, Vector2 p2, Vector2 q2)
{
    // Equation of line 1:
    // a1*x + b1*y = c1
    real_t a1 = q1.y - p1.y;
    real_t b1 = p1.x - q1.x;
    real_t c1 = a1 * p1.x + b1 * p1.y;

    // Equation of line 2:
    // a2*x + b2*y = c2
    real_t a2 = q2.y - p2.y;
    real_t b2 = p2.x - q2.x;
    real_t c2 = a2 * p2.x + b2 * p2.y;

    // Determinant of the two line equations.
    // If it is 0, the lines are parallel or collinear.
    real_t det = a1 * b2 - a2 * b1;

    // Handle parallel or collinear lines.
    if (det == 0)
    {
        // The lines are parallel but different.
        if (a1 * p2.x + b1 * p2.y != c1)
            return false;

        // The lines are collinear.
        // Check whether their bounding boxes overlap.
        return !(max(p1.x, q1.x) < min(p2.x, q2.x) || max(p2.x, q2.x) < min(p1.x, q1.x) ||
                 max(p1.y, q1.y) < min(p2.y, q2.y) || max(p2.y, q2.y) < min(p1.y, q1.y));
    }

    // Calculate the numerator of the intersection point.
    // x = xNum / det
    // y = yNum / det
    real_t xNum = b2 * c1 - b1 * c2;
    real_t yNum = a1 * c2 - a2 * c1;

    // Find the bounding box of the first segment.
    real_t minX1 = min(p1.x, q1.x);
    real_t maxX1 = max(p1.x, q1.x);
    real_t minY1 = min(p1.y, q1.y);
    real_t maxY1 = max(p1.y, q1.y);

    // Find the bounding box of the second segment.
    real_t minX2 = min(p2.x, q2.x);
    real_t maxX2 = max(p2.x, q2.x);
    real_t minY2 = min(p2.y, q2.y);
    real_t maxY2 = max(p2.y, q2.y);

    // Make the denominator positive so that
    // all comparisons below use the same direction.
    if (det < 0)
    {
        det = -det;
        xNum = -xNum;
        yNum = -yNum;
    }

    // Check whether the intersection point lies
    // inside both line segments.
    return xNum >= minX1 * det && xNum <= maxX1 * det && yNum >= minY1 * det && yNum <= maxY1 * det &&
           xNum >= minX2 * det && xNum <= maxX2 * det && yNum >= minY2 * det && yNum <= maxY2 * det;
}

bool DelaunayVertex::viable_connection_to(godot::Ref<DelaunayVertex> vertex) const {
    // Get the two connected vertices on either side of the direction vector to the given vertex.
    auto vertex_bound = LoopIterator(
        connected_vertices.lower_bound(*vertex),
        connected_vertices.begin(),
        connected_vertices.end()
    );

    Vector2 upper_position = (*vertex_bound)->position;
    real_t sight_angle = position.angle_to_point(vertex->position);
    real_t upper_angle = position.angle_to_point((*vertex_bound)->position);

    if (Math::is_zero_approx(Math::angle_difference(sight_angle, upper_angle))) {
        return false;
    }

    vertex_bound--;
    Vector2 lower_position = (*vertex_bound)->position;
    real_t lower_angle = position.angle_to_point((*vertex_bound)->position);

    if (Math::abs(Math::angle_difference(lower_angle, upper_angle)) >= Math::PI) {
        return true;
    }

    return !lines_intersect(position, vertex->position, lower_position, upper_position);
}

int64_t DelaunayVertex::get_connected_vertices_count() const {
    return connected_vertices.size();
}

DelaunayVertex::Iterator DelaunayVertex::connections_begin() const {
    return connected_vertices.begin();
}

DelaunayVertex::Iterator DelaunayVertex::connections_end() const {
    return connected_vertices.end();
}

DelaunayVertex::Iterator DelaunayVertex::connections_find(godot::Ref<DelaunayVertex> vertex) const {
    return connected_vertices.find(*vertex);
}

DelaunayVertex::Iterator DelaunayVertex::connections_lower_bound(godot::Ref<DelaunayVertex> vertex) const {
    return connected_vertices.lower_bound(*vertex);
}

DelaunayVertex::Iterator DelaunayVertex::connections_upper_bound(godot::Ref<DelaunayVertex> vertex) const {
    return connected_vertices.upper_bound(*vertex);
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

bool DelaunayVertex::within_circumcircle(godot::Ref<DelaunayVertex> tri_vertex1, godot::Ref<DelaunayVertex> tri_vertex2, godot::Ref<DelaunayVertex> tri_vertex3, godot::Ref<DelaunayVertex> check_vertex) {
    Vector2 tri_pos1 = tri_vertex1->get_position();
    Vector2 tri_pos2 = tri_vertex2->get_position();
    Vector2 tri_pos3 = tri_vertex3->get_position();
    Vector2 check_pos = check_vertex->get_position();

    return determinant_of(
        tri_pos1.x, tri_pos1.y, tri_pos1.x * tri_pos1.x + tri_pos1.y * tri_pos1.y, 1.f,
        tri_pos2.x, tri_pos2.y, tri_pos2.x * tri_pos2.x + tri_pos2.y * tri_pos2.y, 1.f,
        tri_pos3.x, tri_pos3.y, tri_pos3.x * tri_pos3.x + tri_pos3.y * tri_pos3.y, 1.f,
        check_pos.x, check_pos.y, check_pos.x * check_pos.x + check_pos.y * check_pos.y, 1.f
    ) > 0.f;
}
