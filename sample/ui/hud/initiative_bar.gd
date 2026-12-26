extends HBoxContainer

@export var chip_scene: PackedScene = preload("res://ui/hud/initiative_chip.tscn")

var last_entries: Array = []
var chip_width := 64.0

func set_order(entries: Array) -> void:
	last_entries = entries.duplicate(true)
	_rebuild()

func fit_available(width: float) -> void:
	var count := maxi(last_entries.size(), 1)
	var next := 64.0
	if count * 72.0 > width:
		next = maxf(48.0, floor((width - float(count - 1) * 8.0) / float(count)))
	if not is_equal_approx(next, chip_width):
		chip_width = next
		if not last_entries.is_empty():
			_rebuild()

func _rebuild() -> void:
	for child in get_children():
		remove_child(child)
		child.queue_free()
	for entry in last_entries:
		var chip: Node = chip_scene.instantiate()
		add_child(chip)
		if chip is Control:
			var active := bool(entry.get("active", false))
			(chip as Control).custom_minimum_size = Vector2(maxf(chip_width, 88.0 if active else chip_width), chip_width + (36.0 if active else 12.0))
		if chip.has_method("apply"):
			chip.apply(entry.get("actor", {}), bool(entry.get("active", false)), entry.get("color"))
