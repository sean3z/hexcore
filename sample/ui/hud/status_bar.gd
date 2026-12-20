extends PanelContainer

@onready var status_label: Label = %StatusLabel
@onready var mode_label: Label = %ModeLabel

func set_status(text: String) -> void:
	status_label.text = text

func set_mode(text: String) -> void:
	mode_label.text = text
