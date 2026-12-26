extends PanelContainer

@onready var status_label: Label = %StatusLabel
@onready var mode_label: Label = %ModeLabel

func _ready() -> void:
	status_label.visible = false
	status_label.clip_text = false
	status_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	mode_label.clip_text = false
	mode_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	fit_to_width(168.0)

func set_status(text: String) -> void:
	status_label.text = text
	var transient := text in ["Saved", "Campaign saved"] or text.begins_with("Failed") or text.begins_with("Connecting")
	status_label.visible = transient
	if transient:
		mode_label.visible = false
	else:
		mode_label.visible = true
	fit_to_width(custom_minimum_size.x if custom_minimum_size.x > 1.0 else 168.0)

func set_mode(text: String) -> void:
	mode_label.text = text.replace("Mode: ", "")
	if not status_label.visible:
		mode_label.visible = true
	fit_to_width(custom_minimum_size.x if custom_minimum_size.x > 1.0 else 168.0)

func fit_to_width(width: float) -> void:
	var inner := maxf(width - 40.0, 72.0)
	mode_label.custom_minimum_size = Vector2(inner, 0)
	status_label.custom_minimum_size = Vector2(inner, 0)
	custom_minimum_size = Vector2(width, 0)
	reset_size()
