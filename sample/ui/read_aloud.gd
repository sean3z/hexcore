extends PanelContainer

signal skipped

@onready var title_label: Label = %TitleLabel
@onready var body_label: Label = %BodyLabel
@onready var skip_button: Button = %SkipButton

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	visible = false
	skip_button.pressed.connect(_skip)

func show_text(room_name: String, text: String) -> void:
	title_label.text = room_name
	body_label.text = text
	visible = text.strip_edges() != ""

func hide_text() -> void:
	visible = false

func _skip() -> void:
	visible = false
	skipped.emit()

func _unhandled_input(event: InputEvent) -> void:
	if not visible:
		return
	if event.is_action_pressed("ui_cancel") or event.is_action_pressed("ui_accept"):
		_skip()
		get_viewport().set_input_as_handled()
