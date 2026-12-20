extends PanelContainer

signal continue_pressed
signal new_game_pressed
signal host_pressed
signal join_pressed(address: String, port: int)
signal campaign_selected(path: String)

@onready var continue_button: Button = %ContinueButton
@onready var new_game_button: Button = %NewGameButton
@onready var host_button: Button = %HostButton
@onready var join_button: Button = %JoinButton
@onready var hint_label: Label = %HintLabel
@onready var campaign_list: ItemList = %CampaignList
@onready var join_address: LineEdit = %JoinAddress
@onready var join_port: LineEdit = %JoinPort
@onready var title_label: Label = %TitleLabel

var _paths: PackedStringArray = PackedStringArray()

func _ready() -> void:
	continue_button.pressed.connect(func(): continue_pressed.emit())
	new_game_button.pressed.connect(func(): new_game_pressed.emit())
	host_button.pressed.connect(func(): host_pressed.emit())
	join_button.pressed.connect(_emit_join)
	campaign_list.item_selected.connect(_on_campaign_selected)
	visible = false

func show_title(can_continue: bool, packs: Array = []) -> void:
	continue_button.disabled = not can_continue
	_fill_campaigns(packs)
	if can_continue:
		hint_label.text = "Choose a campaign, continue a save, or host and join co-op."
	else:
		hint_label.text = "Choose a campaign, start a new game, or host and join co-op."
	visible = true

func hide_title() -> void:
	visible = false

func selected_campaign_path() -> String:
	var selected := campaign_list.get_selected_items()
	if selected.is_empty():
		if _paths.is_empty():
			return ""
		return _paths[0]
	var index := int(selected[0])
	if index < 0 or index >= _paths.size():
		return ""
	return _paths[index]

func campaign_count() -> int:
	return _paths.size()

func campaign_names() -> PackedStringArray:
	var names := PackedStringArray()
	for i in campaign_list.item_count:
		names.append(campaign_list.get_item_text(i))
	return names

func _fill_campaigns(packs: Array) -> void:
	campaign_list.clear()
	_paths = PackedStringArray()
	for pack in packs:
		var name := str(pack.get("name", pack.get("id", "Campaign")))
		var path := str(pack.get("path", ""))
		if path == "":
			continue
		campaign_list.add_item(name)
		_paths.append(path)
	if campaign_list.item_count > 0:
		campaign_list.select(0)
		_on_campaign_selected(0)
	else:
		title_label.text = "Hexcore"
		new_game_button.disabled = true
		host_button.disabled = true

func _on_campaign_selected(index: int) -> void:
	if index < 0 or index >= _paths.size():
		return
	title_label.text = campaign_list.get_item_text(index)
	new_game_button.disabled = false
	host_button.disabled = false
	campaign_selected.emit(_paths[index])

func _emit_join() -> void:
	var address := join_address.text.strip_edges()
	if address == "":
		address = "127.0.0.1"
	var port := int(join_port.text.strip_edges())
	if port <= 0:
		port = 7777
	join_pressed.emit(address, port)
