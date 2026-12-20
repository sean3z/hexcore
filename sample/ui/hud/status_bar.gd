extends VBoxContainer

signal save_pressed

@onready var status_label: Label = %StatusLabel
@onready var mode_label: Label = %ModeLabel
@onready var save_button: Button = %SaveButton

func _ready() -> void:
	save_button.pressed.connect(func(): save_pressed.emit())

func set_status(text: String) -> void:
	status_label.text = text

func set_mode(text: String) -> void:
	mode_label.text = text

func set_save_visible(shown: bool) -> void:
	save_button.visible = shown

