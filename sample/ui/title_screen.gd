extends PanelContainer

signal continue_pressed
signal new_game_pressed
signal host_pressed
signal join_pressed(address: String, port: int)
signal rejoin_pressed(address: String, port: int)
signal campaign_selected(path: String)

@onready var continue_button: Button = %ContinueButton
@onready var new_game_button: Button = %NewGameButton
@onready var host_button: Button = %HostButton
@onready var join_button: Button = %JoinButton
@onready var rejoin_button: Button = %RejoinButton
@onready var hint_label: Label = %HintLabel
@onready var campaign_list: ItemList = %CampaignList
@onready var join_address: LineEdit = %JoinAddress
@onready var join_port: LineEdit = %JoinPort
@onready var title_label: Label = %TitleLabel
@onready var empty_label: Label = %EmptyLabel

var _paths: PackedStringArray = PackedStringArray()
var _ok: Array = []

func _ready() -> void:
	continue_button.pressed.connect(func(): continue_pressed.emit())
	new_game_button.pressed.connect(func(): new_game_pressed.emit())
	host_button.pressed.connect(func(): host_pressed.emit())
	join_button.pressed.connect(_emit_join)
	rejoin_button.pressed.connect(_emit_rejoin)
	campaign_list.item_selected.connect(_on_campaign_selected)
	campaign_list.focus_mode = Control.FOCUS_ALL
	visible = false

func show_title(can_continue: bool, packs: Array = []) -> void:
	continue_button.disabled = not can_continue
	_fill_campaigns(packs)
	if _paths.is_empty():
		hint_label.text = tr("No campaigns found.")
	elif can_continue:
		hint_label.text = tr("Choose a campaign, continue a save, or host and join co-op.")
	else:
		hint_label.text = tr("Choose a campaign, start a new game, or host and join co-op.")
	visible = true
	if campaign_list.item_count > 0:
		campaign_list.grab_focus()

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
	_ok = []
	for pack in packs:
		var name := str(pack.get("name", pack.get("id", "Campaign")))
		var path := str(pack.get("path", ""))
		if path == "":
			continue
		var label := name
		var usable := bool(pack.get("ok", true)) and not bool(pack.get("duplicate", false))
		if not bool(pack.get("ok", true)):
			label += " (broken)"
			usable = false
		elif bool(pack.get("duplicate", false)):
			label += " (duplicate id)"
		elif bool(pack.get("modded", false)):
			label += " (Modded)"
		campaign_list.add_item(label)
		_paths.append(path)
		_ok.append(usable)
	empty_label.visible = campaign_list.item_count == 0
	campaign_list.visible = campaign_list.item_count > 0
	if campaign_list.item_count > 0:
		var pick := 0
		for i in _ok.size():
			if bool(_ok[i]):
				pick = i
				break
		campaign_list.select(pick)
		_on_campaign_selected(pick)
	else:
		title_label.text = tr("Hexcore")
		new_game_button.disabled = true
		host_button.disabled = true
		empty_label.text = tr("No campaigns found. Put a pack folder or .zip in campaigns/ next to the game.")

func _emit_rejoin() -> void:
	rejoin_pressed.emit(join_address.text, int(join_port.text))

func _on_campaign_selected(index: int) -> void:
	if index < 0 or index >= _paths.size():
		return
	title_label.text = campaign_list.get_item_text(index)
	var usable := index < _ok.size() and bool(_ok[index])
	new_game_button.disabled = not usable
	host_button.disabled = not usable
	if usable:
		campaign_selected.emit(_paths[index])

func _unhandled_input(event: InputEvent) -> void:
	if not visible or campaign_list.item_count == 0:
		return
	if event.is_action_pressed("ui_down") or event.is_action_pressed("ui_up"):
		var selected := campaign_list.get_selected_items()
		var index := 0 if selected.is_empty() else int(selected[0])
		if event.is_action_pressed("ui_down"):
			index = mini(index + 1, campaign_list.item_count - 1)
		else:
			index = maxi(index - 1, 0)
		campaign_list.select(index)
		_on_campaign_selected(index)
		campaign_list.accept_event()

func _emit_join() -> void:
	var address := join_address.text.strip_edges()
	if address == "":
		address = "127.0.0.1"
	var port := int(join_port.text.strip_edges())
	if port <= 0:
		port = 7777
	join_pressed.emit(address, port)
