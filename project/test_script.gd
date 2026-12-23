extends Node

func _ready() -> void:
	var direction1: Vector2 = Vector2(0, 1)
	var direction2: Vector2 = Vector2(-1, -1)
	print(direction1.cross(direction2))
