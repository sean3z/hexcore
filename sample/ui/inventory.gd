extends PanelContainer

signal closed
signal equip_requested(actor_id: String, instance_id: String, slot: String)
signal unequip_requested(actor_id: String, slot: String)
signal use_requested(actor_id: String, instance_id: String)
signal transfer_requested(actor_id: String, target_id: String, instance_id: String)

@onready var title_label: Label = %TitleLabel
@onready var member_row: HBoxContainer = %MemberRow
@onready var armor_slot: Button = %ArmorSlot
@onready var main_slot: Button = %MainSlot
@onready var off_slot: Button = %OffSlot
@onready var pack_list: ItemList = %PackList
@onready var pack_grid: GridContainer = %PackGrid
@onready var detail_label: Label = %DetailLabel
@onready var equip_button: Button = %EquipButton
@onready var unequip_button: Button = %UnequipButton
@onready var use_button: Button = %UseButton
@onready var transfer_button: Button = %TransferButton
@onready var transfer_target: OptionButton = %TransferTarget
@onready var close_button: Button = %CloseButton
@onready var hint_label: Label = %HintLabel

var icons = load("res://ui/icon_map.gd")
var actor_id := ""
var selected_instance := ""
var selected_slot := ""
var combat_locked := false
var party: Array = []
var current_actor: Dictionary = {}

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	_fit_to_viewport()
	var viewport := get_viewport()
	if viewport != null and not viewport.size_changed.is_connected(_fit_to_viewport):
		viewport.size_changed.connect(_fit_to_viewport)
	modulate.a = 0.0
	var tween := create_tween()
	tween.tween_property(self, "modulate:a", 1.0, 0.16)
	close_button.pressed.connect(func(): closed.emit())
	equip_button.pressed.connect(_on_equip)
	unequip_button.pressed.connect(_on_unequip)
	use_button.pressed.connect(_on_use)
	transfer_button.pressed.connect(_on_transfer)
	pack_list.item_selected.connect(_on_pack_selected)
	armor_slot.pressed.connect(func(): _select_slot("armor"))
	main_slot.pressed.connect(func(): _select_slot("main_hand"))
	off_slot.pressed.connect(func(): _select_slot("off_hand"))
	armor_slot.set_drag_forwarding(_slot_get_drag.bind("armor"), _slot_can_drop, _slot_drop.bind("armor"))
	main_slot.set_drag_forwarding(_slot_get_drag.bind("main_hand"), _slot_can_drop, _slot_drop.bind("main_hand"))
	off_slot.set_drag_forwarding(_slot_get_drag.bind("off_hand"), _slot_can_drop, _slot_drop.bind("off_hand"))
	pack_list.set_drag_forwarding(_pack_get_drag, _pack_can_drop, _pack_drop)

func set_party(actors: Array, selected_id: String, locked: bool) -> void:
	party = actors
	combat_locked = locked
	actor_id = selected_id
	_rebuild_members()
	_show_actor(_find_actor(actor_id))
	hint_label.text = tr("Combat: only a consumable can be used, and it spends an action.") if locked else "Click or drag to equip. Transfer items between party members."
	equip_button.disabled = locked
	unequip_button.disabled = locked
	transfer_button.disabled = locked
	transfer_target.disabled = locked

func _find_actor(id: String) -> Dictionary:
	for actor in party:
		if str(actor.get("id", "")) == id:
			return actor
	return {}

func _rebuild_members() -> void:
	for child in member_row.get_children():
		member_row.remove_child(child)
		child.queue_free()
	transfer_target.clear()
	for actor in party:
		var id := str(actor.get("id", ""))
		var button := Button.new()
		button.text = str(actor.get("name", id))
		button.theme_type_variation = &"ChoiceSelected" if id == actor_id else &"ChoiceButton"
		button.toggle_mode = true
		button.button_pressed = id == actor_id
		button.pressed.connect(func():
			actor_id = id
			_rebuild_members()
			_show_actor(_find_actor(actor_id))
		)
		member_row.add_child(button)
		if id != actor_id:
			transfer_target.add_item(str(actor.get("name", id)))
			transfer_target.set_item_metadata(transfer_target.item_count - 1, id)

func _show_actor(actor: Dictionary) -> void:
	current_actor = actor
	if actor.is_empty():
		return
	title_label.text = "%s   AC %s" % [str(actor.get("name", actor_id)), str(actor.get("ac", 10))]
	var inventory: Dictionary = actor.get("inventory", {})
	var equipped: Dictionary = inventory.get("equipped", {})
	_dress_slot(armor_slot, "armor", str(equipped.get("armor", "")), inventory)
	_dress_slot(main_slot, "weapon", str(equipped.get("main_hand", "")), inventory)
	_dress_slot(off_slot, "shield", str(equipped.get("off_hand", "")), inventory)
	pack_list.clear()
	for child in pack_grid.get_children():
		pack_grid.remove_child(child)
		child.queue_free()
	selected_instance = ""
	for item in inventory.get("items", []):
		var caption := str(item.get("name", item.get("item_id", "")))
		var qty := int(item.get("quantity", 1))
		if qty > 1:
			caption += " x%s" % qty
		pack_list.add_item(caption)
		pack_list.set_item_metadata(pack_list.item_count - 1, str(item.get("instance_id", "")))
		var tile := Button.new()
		tile.theme_type_variation = &"HotbarSlot"
		tile.custom_minimum_size = Vector2(72, 72)
		tile.expand_icon = true
		var item_tex: Texture2D = icons.item_texture(item)
		tile.icon = item_tex
		tile.tooltip_text = caption
		var rarity := str(item.get("rarity", "common"))
		if rarity != "" and rarity != "common":
			tile.modulate = Color(0.95, 0.82, 0.42) if rarity == "uncommon" else Color(0.72, 0.62, 0.95)
		var captured := pack_list.item_count - 1
		tile.pressed.connect(func():
			pack_list.select(captured)
			_on_pack_selected(captured)
		)
		pack_grid.add_child(tile)
	detail_label.text = str(actor.get("armor_note", ""))
	_refresh_buttons()

func _item_icon(item: Dictionary) -> Texture2D:
	var kind := str(item.get("kind", ""))
	var key := "item"
	if kind == "armor":
		key = "armor"
	elif kind == "shield":
		key = "shield"
	elif kind == "consumable":
		key = "potion"
	elif kind == "weapon" or kind == "ammunition":
		key = "weapon"
	var path := "res://assets/ui/icons/%s.png" % key
	if ResourceLoader.exists(path):
		return load(path)
	return null

func _dress_slot(button: Button, icon_key: String, instance_id: String, inventory: Dictionary) -> void:
	button.expand_icon = true
	button.text = ""
	var equipped_item := {}
	for item in inventory.get("items", []):
		if str(item.get("instance_id", "")) == instance_id:
			equipped_item = item
			break
	if not equipped_item.is_empty():
		var slot_tex: Texture2D = icons.item_texture(equipped_item)
		button.icon = slot_tex
	else:
		var path := "res://assets/ui/icons/%s.png" % icon_key
		button.icon = load(path) if ResourceLoader.exists(path) else null
	button.tooltip_text = _slot_caption(icon_key.capitalize(), instance_id, inventory)
	button.modulate = Color(1, 1, 1, 1) if instance_id != "" else Color(0.7, 0.66, 0.58, 1)

func _slot_caption(label: String, instance_id: String, inventory: Dictionary) -> String:
	if instance_id == "":
		return "%s: empty" % label
	for item in inventory.get("items", []):
		if str(item.get("instance_id", "")) == instance_id:
			return "%s: %s" % [label, str(item.get("name", instance_id))]
	return "%s: %s" % [label, instance_id]

func _on_pack_selected(index: int) -> void:
	selected_instance = str(pack_list.get_item_metadata(index))
	selected_slot = ""
	detail_label.text = pack_list.get_item_text(index)
	for item in current_actor.get("inventory", {}).get("items", []):
		if str(item.get("instance_id", "")) == selected_instance and str(item.get("model", "")) != "":
			detail_label.text += "\nModel: %s" % str(item.get("model", "")).get_file()
			break
	_refresh_buttons()

func _select_slot(slot: String) -> void:
	selected_slot = slot
	var inventory: Dictionary = current_actor.get("inventory", {})
	var equipped: Dictionary = inventory.get("equipped", {})
	selected_instance = str(equipped.get(slot, ""))
	_refresh_buttons()

func _selected_item() -> Dictionary:
	var inventory: Dictionary = current_actor.get("inventory", {})
	for item in inventory.get("items", []):
		if str(item.get("instance_id", "")) == selected_instance:
			return item
	return {}

func _refresh_buttons() -> void:
	var item := _selected_item()
	var kind := str(item.get("kind", ""))
	use_button.disabled = kind != "consumable"
	equip_button.disabled = combat_locked or item.is_empty() or kind == "consumable" or kind == "gear" or kind == "ammunition"
	unequip_button.disabled = combat_locked or selected_slot == ""

func _on_equip() -> void:
	if selected_instance == "":
		return
	var item := _selected_item()
	var kind := str(item.get("kind", ""))
	var slot := "main_hand"
	if kind == "armor":
		slot = "armor"
	elif kind == "shield":
		slot = "off_hand"
	equip_requested.emit(actor_id, selected_instance, slot)

func _on_unequip() -> void:
	if selected_slot == "":
		return
	unequip_requested.emit(actor_id, selected_slot)

func _on_use() -> void:
	if selected_instance == "":
		return
	use_requested.emit(actor_id, selected_instance)

func _on_transfer() -> void:
	if selected_instance == "" or transfer_target.item_count == 0:
		return
	var target_id := str(transfer_target.get_item_metadata(transfer_target.selected))
	transfer_requested.emit(actor_id, target_id, selected_instance)

func _pack_get_drag(_at_position: Vector2) -> Variant:
	if pack_list.get_selected_items().is_empty():
		return null
	var index: int = pack_list.get_selected_items()[0]
	var preview := Label.new()
	preview.text = pack_list.get_item_text(index)
	set_drag_preview(preview)
	return {"instance_id": str(pack_list.get_item_metadata(index)), "from": "pack"}

func _pack_can_drop(_at_position: Vector2, data: Variant) -> bool:
	return typeof(data) == TYPE_DICTIONARY

func _pack_drop(_at_position: Vector2, data: Variant) -> void:
	if typeof(data) != TYPE_DICTIONARY:
		return
	var slot := str(data.get("slot", ""))
	if slot != "":
		unequip_requested.emit(actor_id, slot)

func _slot_get_drag(_at_position: Vector2, slot: String) -> Variant:
	var inventory: Dictionary = current_actor.get("inventory", {})
	var equipped: Dictionary = inventory.get("equipped", {})
	var instance_id := str(equipped.get(slot, ""))
	if instance_id == "":
		return null
	var preview := Label.new()
	preview.text = slot
	set_drag_preview(preview)
	return {"instance_id": instance_id, "from": "slot", "slot": slot}

func _slot_can_drop(_at_position: Vector2, data: Variant) -> bool:
	return typeof(data) == TYPE_DICTIONARY and not combat_locked

func _slot_drop(_at_position: Vector2, data: Variant, slot: String) -> void:
	if typeof(data) != TYPE_DICTIONARY:
		return
	var instance_id := str(data.get("instance_id", ""))
	if instance_id == "":
		return
	equip_requested.emit(actor_id, instance_id, slot)

func _fit_to_viewport() -> void:
	var view := get_viewport_rect().size
	var width := minf(920.0, maxf(view.x - 48.0, 320.0))
	var height := minf(640.0, maxf(view.y - 48.0, 280.0))
	set_anchors_preset(Control.PRESET_CENTER)
	anchor_left = 0.5
	anchor_right = 0.5
	anchor_top = 0.5
	anchor_bottom = 0.5
	offset_left = -width * 0.5
	offset_right = width * 0.5
	offset_top = -height * 0.5
	offset_bottom = height * 0.5
	custom_minimum_size = Vector2(minf(width, 560.0), minf(height, 360.0))
	if hint_label != null:
		hint_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		hint_label.clip_text = false
	if detail_label != null:
		detail_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		detail_label.clip_text = false
	if pack_grid != null:
		pack_grid.columns = 4 if width < 760.0 else 6
