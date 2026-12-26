extends Label

func setup(text_value: String, color: Color) -> void:
	text = text_value
	modulate = color
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	z_index = 20
