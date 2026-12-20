extends PanelContainer

signal accepted
signal declined

@onready var load_button: Button = %LoadButton
@onready var cancel_button: Button = %CancelButton

func _ready() -> void:
	load_button.pressed.connect(func(): accepted.emit())
	cancel_button.pressed.connect(func(): declined.emit())
	visible = false

func show_warning() -> void:
	visible = true

func hide_warning() -> void:
	visible = false
