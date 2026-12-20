extends PanelContainer

@onready var error_list: RichTextLabel = %ErrorList
@onready var quit_button: Button = %QuitButton

func _ready() -> void:
	quit_button.pressed.connect(func(): get_tree().quit(1))

func show_errors(text: String) -> void:
	error_list.text = text
	visible = true

func hide_errors() -> void:
	visible = false
