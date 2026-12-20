extends PanelContainer

signal continue_pressed
signal new_game_pressed

@onready var continue_button: Button = %ContinueButton
@onready var new_game_button: Button = %NewGameButton
@onready var hint_label: Label = %HintLabel

func _ready() -> void:
	continue_button.pressed.connect(func(): continue_pressed.emit())
	new_game_button.pressed.connect(func(): new_game_pressed.emit())
	visible = false

func show_title(can_continue: bool) -> void:
	continue_button.disabled = not can_continue
	if can_continue:
		hint_label.text = "Continue a saved Briarwatch Manor run, or start a new game."
	else:
		hint_label.text = "No campaign save found. Start a new game."
	visible = true

func hide_title() -> void:
	visible = false
