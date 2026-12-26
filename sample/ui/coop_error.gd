extends PanelContainer

@onready var title_label: Label = %TitleLabel
@onready var error_list: RichTextLabel = %ErrorList
@onready var close_button: Button = %CloseButton

signal closed

func _ready() -> void:
	close_button.pressed.connect(_on_close)
	visible = false

func show_error(text: String) -> void:
	title_label.text = tr("Could not join the host")
	error_list.text = text
	visible = true

func hide_error() -> void:
	visible = false

func _on_close() -> void:
	visible = false
	closed.emit()
	if DisplayServer.get_name() == "headless":
		get_tree().quit(1)
