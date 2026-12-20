extends PanelContainer

signal accepted
signal declined

@onready var prompt_label: Label = %PromptLabel
@onready var accept_button: Button = %AcceptButton
@onready var decline_button: Button = %DeclineButton

func _ready() -> void:
	accept_button.pressed.connect(func(): accepted.emit())
	decline_button.pressed.connect(func(): declined.emit())
	visible = false

func set_prompt_text(text: String) -> void:
	prompt_label.text = text

func prompt_text() -> String:
	return prompt_label.text

func show_prompt(text: String) -> void:
	prompt_label.text = text
	visible = true

func hide_prompt() -> void:
	visible = false
