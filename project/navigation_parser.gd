extends Resource
class_name NavigationParser

@export
var offset_radius: float = 16.0

@export_flags_2d_physics
var obstacle_layer

func get_offset_vertex(
	previous_vertex: Vector2,
	current_vertex: Vector2,
	next_vertex: Vector2
	) -> Vector2:
	var next_vertex_angle = next_vertex.direction_to(current_vertex).angle()
	var previous_vertex_angle = previous_vertex.direction_to(current_vertex).angle()
	var turn_angle = angle_difference(previous_vertex_angle, next_vertex_angle)
	var normal = Vector2.from_angle(previous_vertex_angle + turn_angle / 2.0)
	return current_vertex + normal * offset_radius

func get_vertices_from_polygon(polygon_node: CollisionPolygon2D) -> Array[DelaunayVertex]:
	var polygon: PackedVector2Array = polygon_node.polygon
	var vertices: Array[DelaunayVertex] = []
	
	for i in range(0, polygon.size()):
		var previous_vertex = polygon.get(posmod((i - 1), polygon.size()))
		var current_vertex = polygon.get(i)
		var next_vertex = polygon.get(posmod((i + 1), polygon.size()))
		
		var offset_vertex = get_offset_vertex(previous_vertex, current_vertex, next_vertex)
		var vertex_query = PhysicsShapeQueryParameters2D.new()
		vertex_query.collision_mask = obstacle_layer
		
		var circle_shape = CircleShape2D.new()
		circle_shape.radius = offset_radius
		vertex_query.shape = circle_shape
		
		var cast_results: Array[Dictionary] = polygon_node.get_world_2d().direct_space_state.intersect_shape(vertex_query)
		
		if cast_results.size() == 0:
			return []
	
	return vertices

func get_vertices_from_root(root_node: Node) -> Array[DelaunayVertex]:
	var vertices: Array[DelaunayVertex] = []
	
	for i in range(0, root_node.get_child_count()):
		var polygon_node: CollisionPolygon2D = root_node.get_child(i) as CollisionPolygon2D
		
		if polygon_node != null:
			vertices.append_array(get_vertices_from_polygon(polygon_node))
	
	return vertices
