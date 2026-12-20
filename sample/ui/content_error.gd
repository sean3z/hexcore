extends PanelContainer

@onready var title_label: Label = %TitleLabel
@onready var error_list: RichTextLabel = %ErrorList

func show_errors(text: String) -> void:
	error_list.text = text
	visible = true

func hide_errors() -> void:
	visible = false
