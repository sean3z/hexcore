extends HBoxContainer

@export var chip_scene: PackedScene = preload("res://ui/hud/initiative_chip.tscn")

func set_order(entries: Array) -> void:
	for child in get_children():
		remove_child(child)
		child.queue_free()
	for entry in entries:
		var chip: Node = chip_scene.instantiate()
		add_child(chip)
		if chip.has_method("apply"):
			chip.apply(entry.get("actor", {}), bool(entry.get("active", false)), entry.get("color"))
