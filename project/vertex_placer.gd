extends Node2D

var vertices: Dictionary[Vector2, Node] = {}

@export
var vertex_grid_snap: float

@export
var vertex_marker_scene: PackedScene

signal placements_confirmed(vertices: PackedVector2Array)

func reset_placements():
	for vertex_marker in vertices.values():
		vertex_marker.queue_free()
	
	vertices.clear()

func confirm_placements():
	var packed_vertices: PackedVector2Array = []
	
	for vertex_position in vertices.keys():
		packed_vertices.append(vertex_position)
	
	placements_confirmed.emit(packed_vertices)

func place_vertex(position: Vector2):
	var snapped_position = snapped(position, Vector2.ONE * vertex_grid_snap)
	
	if vertices.has(snapped_position):
		vertices[snapped_position].queue_free()
		vertices.erase(snapped_position)
		return
	
	if vertex_marker_scene == null:
		printerr("Vertex marker was null and thus cannot be instantiated.")
		return
	
	var vertex_marker: Node2D = vertex_marker_scene.instantiate()
	add_child(vertex_marker)
	vertex_marker.global_position = snapped_position
	vertices.set(snapped_position, vertex_marker)

func _unhandled_input(event: InputEvent) -> void:
	var mouse_button_event = event as InputEventMouseButton
	
	if mouse_button_event != null and mouse_button_event.pressed and mouse_button_event.button_index == MOUSE_BUTTON_LEFT:
		place_vertex(get_global_mouse_position())
