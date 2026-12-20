extends PanelContainer

signal closed

@onready var title_label: Label = %TitleLabel
@onready var body_label: Label = %BodyLabel
@onready var outcome_label: Label = %OutcomeLabel
@onready var close_button: Button = %CloseButton

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	close_button.pressed.connect(_on_close_pressed)
	visible = false

func _on_close_pressed() -> void:
	hide_ending()
	closed.emit()

func show_ending(title: String, epilogue: String, outcome: String) -> void:
	title_label.text = title if title != "" else "Victory"
	body_label.text = epilogue
	outcome_label.text = "Outcome saved: %s" % (outcome if outcome != "" else "victory")
	visible = true

func hide_ending() -> void:
	visible = false
