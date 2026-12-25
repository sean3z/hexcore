extends PanelContainer

@onready var faces_box: HBoxContainer = %FacesBox
@onready var caption: Label = %Caption

var last_sequence := 0
var showing := false

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	visible = false
	place_above_controls(null)

func place_above_controls(hotbar: Control) -> void:
	var view := get_viewport().get_visible_rect().size
	var bar_top := view.y - 176.0
	if hotbar != null and hotbar.visible:
		bar_top = hotbar.get_global_rect().position.y
	var tray_height := maxf(size.y, 88.0)
	var gap := 10.0
	var bottom := bar_top - gap
	set_anchors_preset(Control.PRESET_TOP_RIGHT)
	offset_left = -332.0
	offset_right = -16.0
	offset_top = 120.0
	offset_bottom = 120.0 + tray_height

func present_host_rolls(entries: Array) -> void:
	if entries.is_empty():
		return
	var latest: Dictionary = entries.back()
	var sequence := int(latest.get("sequence", 0))
	if sequence <= last_sequence:
		return
	last_sequence = sequence
	for child in faces_box.get_children():
		child.queue_free()
	var faces: Array = latest.get("dice", [])
	if faces.is_empty():
		faces = [int(latest.get("total", 0))]
	for face in faces:
		var chip := PanelContainer.new()
		chip.theme_type_variation = &"DiceFace"
		chip.custom_minimum_size = Vector2(44, 44)
		var label := Label.new()
		label.theme_type_variation = &"DiceFaceLabel"
		label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		label.text = str(face)
		chip.add_child(label)
		faces_box.add_child(chip)
		chip.modulate.a = 0.2
		chip.rotation_degrees = -18.0
		var tween := create_tween()
		tween.tween_property(chip, "modulate:a", 1.0, 0.18)
		tween.parallel().tween_property(chip, "rotation_degrees", 0.0, 0.22)
	caption.text = "%s = %s" % [str(latest.get("notation", "")), str(latest.get("total", 0))]
	visible = true
	showing = true
	var hide_tween := create_tween()
	hide_tween.tween_interval(1.6)
	hide_tween.tween_callback(func():
		visible = false
		showing = false
	)
