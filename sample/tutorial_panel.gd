extends PanelContainer

signal dismissed

func _ready() -> void:
	theme = load("res://ui/theme_select.gd").load_active_theme()
	set_anchors_preset(Control.PRESET_CENTER)
	offset_left = -280
	offset_top = -120
	offset_right = 280
	offset_bottom = 120
	z_index = 30
	var box := VBoxContainer.new()
	add_child(box)
	var label := Label.new()
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	label.text = tr("Click the ground to walk. Esc pauses. I opens inventory. F1 lists controls.")
	box.add_child(label)
	var button := Button.new()
	button.text = tr("Dismiss tutorial")
	button.pressed.connect(_dismiss)
	box.add_child(button)

func _dismiss() -> void:
	var cfg := ConfigFile.new()
	cfg.set_value("tutorial", "dismissed", true)
	cfg.save("user://hexcore_tutorial.cfg")
	dismissed.emit()
	queue_free()

static func should_show() -> bool:
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_tutorial.cfg") != OK:
		return true
	return not bool(cfg.get_value("tutorial", "dismissed", false))
