extends PanelContainer

@onready var status_label: Label = %StatusLabel
@onready var mode_label: Label = %ModeLabel

func _ready() -> void:
	custom_minimum_size = Vector2(280, 72)

func set_status(text: String) -> void:
	status_label.text = text
	_fit_width()

func set_mode(text: String) -> void:
	mode_label.text = text
	_fit_width()

func _fit_width() -> void:
	var view := get_viewport_rect().size
	var width := clampf(view.x * 0.34, 280.0, 560.0)
	offset_right = offset_left + width
	custom_minimum_size.x = width
