extends PanelContainer

signal skipped

@onready var title_label: Label = %TitleLabel
@onready var body_label: Label = %BodyLabel
@onready var skip_button: Button = %SkipButton

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	visible = false
	skip_button.pressed.connect(_skip)
	_place_above_actions()
	var viewport := get_viewport()
	if viewport != null and not viewport.size_changed.is_connected(_place_above_actions):
		viewport.size_changed.connect(_place_above_actions)

func _place_above_actions() -> void:
	set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	grow_horizontal = Control.GROW_DIRECTION_BOTH
	grow_vertical = Control.GROW_DIRECTION_BEGIN
	offset_left = -340.0
	offset_right = 340.0
	offset_bottom = -212.0
	offset_top = -452.0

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
