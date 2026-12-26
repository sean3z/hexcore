extends PanelContainer

@onready var status_label: Label = %StatusLabel
@onready var mode_label: Label = %ModeLabel

func _ready() -> void:
	status_label.visible = false
	status_label.clip_text = false
	mode_label.clip_text = false
	custom_minimum_size = Vector2(196, 40)
	_fit_width()

func set_status(text: String) -> void:
	status_label.text = text
	var transient := text in ["Saved", "Campaign saved"] or text.begins_with("Failed") or text.begins_with("Connecting")
	status_label.visible = transient
	if transient:
		mode_label.visible = false
	else:
		mode_label.visible = true
	_fit_width()

func set_mode(text: String) -> void:
	mode_label.text = text.replace("Mode: ", "")
	if not status_label.visible:
		mode_label.visible = true
	_fit_width()

func _fit_width() -> void:
	var width := 212.0
	custom_minimum_size = Vector2(width, 40)
