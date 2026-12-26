extends HBoxContainer

@export var chip_scene: PackedScene = preload("res://ui/hud/initiative_chip.tscn")

var last_entries: Array = []
var chip_width := 64.0
var badge_totals: Dictionary = {}
var badge_until_ms := 0

func set_order(entries: Array) -> void:
	last_entries = entries.duplicate(true)
	_rebuild()

var available_width := 720.0

func fit_available(width: float) -> void:
	available_width = width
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
		_apply_badge(chip, str(entry.get("actor", {}).get("id", "")))
	_fit_active_caption()

func show_initiative_badges(totals: Dictionary) -> void:
	badge_totals = totals.duplicate()
	badge_until_ms = Time.get_ticks_msec() + 3200
	for child in get_children():
		if child.has_method("show_initiative"):
			var id := str(child.get("actor_id"))
			if badge_totals.has(id):
				child.show_initiative(int(badge_totals[id]), 2.5)

func _apply_badge(chip: Node, actor_id: String) -> void:
	if badge_totals.is_empty() or Time.get_ticks_msec() >= badge_until_ms:
		return
	if not badge_totals.has(actor_id) or not chip.has_method("show_initiative"):
		return
	var remain := float(badge_until_ms - Time.get_ticks_msec()) / 1000.0
	chip.show_initiative(int(badge_totals[actor_id]), maxf(0.2, remain - 0.7))

func _fit_active_caption() -> void:
	var gap := float(get_theme_constant(&"separation", &"HBoxContainer"))
	var used := 0.0
	var active_chip: Control = null
	for child in get_children():
		if child is Control:
			used += (child as Control).get_combined_minimum_size().x
			if (child as Control).custom_minimum_size.x > chip_width + 1.0:
				active_chip = child as Control
	used += float(maxi(get_child_count() - 1, 0)) * gap
	if active_chip == null or used <= available_width:
		return
	var overflow := used - available_width
	var inactive := 0
	for child in get_children():
		if child is Control and child != active_chip:
			inactive += 1
	if inactive <= 0:
		return
	var shrink := ceilf(overflow / float(inactive))
	for child in get_children():
		if child is Control and child != active_chip:
			var chip := child as Control
			chip.custom_minimum_size.x = maxf(48.0, chip.custom_minimum_size.x - shrink)
