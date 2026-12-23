extends Node

@export
var edge_marker_scene: PackedScene

func reset_edges():
	for child in get_children():
		child.queue_free()

func add_edge_marker(from: Vector2, to: Vector2):
	var edge_marker: Line2D = edge_marker_scene.instantiate()
	add_child(edge_marker)
	edge_marker.points = [from, to]

func triangulate(vertices: PackedVector2Array):
	reset_edges()
	vertices.sort()
	var delaunay_plane = DelaunayPlane.new()
	delaunay_plane.set_vertices(vertices)
	delaunay_plane.triangulate()
	
	for i in range(0, delaunay_plane.get_vertex_count()):
		var vertex: DelaunayVertex = delaunay_plane.get_vertex_at(i)
		
		for j in range(0, vertex.get_connected_vertices_count()):
			var connected: DelaunayVertex = vertex.get_edge_at(j).get_end_vertex()
			add_edge_marker(vertex.get_position(), connected.get_position())
