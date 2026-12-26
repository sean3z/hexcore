extends PanelContainer

signal closed
signal take_all_requested(container_id: String)

@onready var title_label: Label = %TitleLabel
@onready var contents_list: ItemList = %ContentsList
@onready var take_button: Button = %TakeButton
@onready var close_button: Button = %CloseButton

var container_id := ""

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	close_button.pressed.connect(func(): closed.emit())
	take_button.pressed.connect(func(): take_all_requested.emit(container_id))

func show_container(container: Dictionary) -> void:
	container_id = str(container.get("id", ""))
	title_label.text = str(container.get("name", "Chest"))
	contents_list.clear()
	for item in container.get("contents", []):
		var caption := str(item.get("name", item.get("item_id", "")))
		var qty := int(item.get("quantity", 1))
		if qty > 1:
			caption += " x%s" % qty
		contents_list.add_item(caption)
	visible = true
