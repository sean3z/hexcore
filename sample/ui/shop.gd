extends PanelContainer

signal buy_requested(item_id: String, quantity: int)
signal sell_requested(instance_id: String, quantity: int)
signal give_gold_requested(target_id: String, copper: int)
signal closed

@onready var title_label: Label = %TitleLabel
@onready var gold_label: Label = %GoldLabel
@onready var member_row: HBoxContainer = %MemberRow
@onready var buy_list: ItemList = %BuyList
@onready var sell_list: ItemList = %SellList
@onready var detail_label: Label = %DetailLabel
@onready var buy_button: Button = %BuyButton
@onready var sell_button: Button = %SellButton
@onready var give_target: OptionButton = %GiveTarget
@onready var give_amount: SpinBox = %GiveAmount
@onready var give_button: Button = %GiveButton
@onready var close_button: Button = %CloseButton

var actor_id := ""
var party: Array = []
var shop: Dictionary = {}
var selected_buy := ""
var selected_sell := ""

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	close_button.pressed.connect(func(): closed.emit())
	buy_button.pressed.connect(_on_buy)
	sell_button.pressed.connect(_on_sell)
	give_button.pressed.connect(_on_give)
	buy_list.item_selected.connect(_on_buy_selected)
	sell_list.item_selected.connect(_on_sell_selected)
	give_amount.min_value = 1
	give_amount.max_value = 100000
	give_amount.step = 1
	give_amount.value = 100

func show_shop(shop_state: Dictionary, actors: Array, selected_id: String) -> void:
	shop = shop_state
	party = actors
	actor_id = selected_id
	visible = bool(shop.get("active", false))
	if not visible:
		return
	title_label.text = str(shop.get("name", "Shop"))
	_rebuild_members()
	_refresh_lists()

func _actor(id: String) -> Dictionary:
	for actor in party:
		if str(actor.get("id", "")) == id:
			return actor
	return {}

func _format_copper(copper: int) -> String:
	var gp := copper / 100
	var rest := copper % 100
	var sp := rest / 10
	var cp := rest % 10
	var parts: PackedStringArray = []
	if gp > 0:
		parts.append("%s gp" % gp)
	if sp > 0:
		parts.append("%s sp" % sp)
	if cp > 0 or parts.is_empty():
		parts.append("%s cp" % cp)
	return " ".join(parts)

func _rebuild_members() -> void:
	for child in member_row.get_children():
		member_row.remove_child(child)
		child.queue_free()
	give_target.clear()
	for actor in party:
		var id := str(actor.get("id", ""))
		var button := Button.new()
		button.text = str(actor.get("name", id))
		button.toggle_mode = true
		button.button_pressed = id == actor_id
		button.pressed.connect(func():
			actor_id = id
			_rebuild_members()
			_refresh_lists()
		)
		member_row.add_child(button)
		if id != actor_id:
			give_target.add_item(str(actor.get("name", id)))
			give_target.set_item_metadata(give_target.item_count - 1, id)
	var current := _actor(actor_id)
	gold_label.text = "Purse: %s" % _format_copper(int(current.get("copper", 0)))

func _refresh_lists() -> void:
	buy_list.clear()
	sell_list.clear()
	selected_buy = ""
	selected_sell = ""
	for item in shop.get("stock", []):
		var caption := "%s  %s" % [str(item.get("name", item.get("item_id", ""))), str(item.get("price_text", ""))]
		if bool(item.get("infinite", false)):
			caption += "  (stocked)"
		else:
			caption += "  x%s" % str(item.get("remaining", 0))
		buy_list.add_item(caption)
		buy_list.set_item_metadata(buy_list.item_count - 1, str(item.get("item_id", "")))
	var current := _actor(actor_id)
	var inventory: Dictionary = current.get("inventory", {})
	for item in inventory.get("items", []):
		var caption := str(item.get("name", item.get("item_id", "")))
		var qty := int(item.get("quantity", 1))
		if qty > 1:
			caption += " x%s" % qty
		sell_list.add_item(caption)
		sell_list.set_item_metadata(sell_list.item_count - 1, str(item.get("instance_id", "")))
	detail_label.text = tr("Buy with this character's gold. Sold goods credit the seller.")
	gold_label.text = "Purse: %s" % _format_copper(int(current.get("copper", 0)))

func _on_buy_selected(index: int) -> void:
	selected_buy = str(buy_list.get_item_metadata(index))
	detail_label.text = _item_detail(buy_list.get_item_text(index), _stock_model(selected_buy))

func _on_sell_selected(index: int) -> void:
	selected_sell = str(sell_list.get_item_metadata(index))
	detail_label.text = _item_detail(sell_list.get_item_text(index), _inventory_model(selected_sell))

func _stock_model(item_id: String) -> String:
	for item in shop.get("stock", []):
		if str(item.get("item_id", "")) == item_id:
			return str(item.get("model", ""))
	return ""

func _inventory_model(instance_id: String) -> String:
	var current := _actor(actor_id)
	for item in current.get("inventory", {}).get("items", []):
		if str(item.get("instance_id", "")) == instance_id:
			return str(item.get("model", ""))
	return ""

func _item_detail(caption: String, model: String) -> String:
	if model == "":
		return caption
	return "%s\nModel: %s" % [caption, model.get_file()]

func _on_buy() -> void:
	if selected_buy == "":
		return
	buy_requested.emit(selected_buy, 1)

func _on_sell() -> void:
	if selected_sell == "":
		return
	sell_requested.emit(selected_sell, 1)

func _on_give() -> void:
	if give_target.item_count == 0:
		return
	var target_id := str(give_target.get_item_metadata(give_target.selected))
	give_gold_requested.emit(target_id, int(give_amount.value))
