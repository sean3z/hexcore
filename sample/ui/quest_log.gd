extends PanelContainer

signal closed

@onready var quest_list: ItemList = %QuestList
@onready var detail_label: Label = %DetailLabel
@onready var close_button: Button = %CloseButton

var quests: Array = []

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	close_button.pressed.connect(func(): closed.emit())
	quest_list.item_selected.connect(_on_selected)

func show_quests(entries: Array) -> void:
	quests = entries
	quest_list.clear()
	for quest in quests:
		var status := str(quest.get("status", "inactive"))
		if status == "inactive":
			continue
		quest_list.add_item("%s  (%s)" % [str(quest.get("name", quest.get("id", "Quest"))), status.capitalize()])
	if quest_list.item_count == 0:
		detail_label.text = tr("No active quests.")
	else:
		quest_list.select(0)
		_on_selected(0)

func _on_selected(index: int) -> void:
	var shown := 0
	for quest in quests:
		if str(quest.get("status", "inactive")) == "inactive":
			continue
		if shown == index:
			var lines: PackedStringArray = PackedStringArray()
			lines.append(str(quest.get("name", "")))
			lines.append(str(quest.get("description", quest.get("summary", ""))))
			for objective in quest.get("objectives", []):
				lines.append("- %s (%s/%s)" % [
					str(objective.get("text", objective.get("id", ""))),
					str(objective.get("have", 0)),
					str(objective.get("count", 1)),
				])
			detail_label.text = tr("\n").join(lines)
			return
		shown += 1
