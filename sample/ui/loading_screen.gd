extends PanelContainer

@onready var status_label: Label = %StatusLabel
@onready var progress_bar: ProgressBar = %ProgressBar

func _ready() -> void:
	visible = false
	mouse_filter = Control.MOUSE_FILTER_STOP

func show_loading(message: String, ratio: float = 0.0) -> void:
	if status_label != null:
		status_label.text = message
	if progress_bar != null:
		progress_bar.value = clampf(ratio, 0.0, 1.0) * 100.0
	visible = true

func set_progress(message: String, ratio: float) -> void:
	show_loading(message, ratio)

func hide_loading() -> void:
	visible = false
