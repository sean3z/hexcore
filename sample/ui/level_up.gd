extends PanelContainer

signal closed
signal confirmed(choice: Dictionary)

@onready var title: Label = %Title
@onready var body: VBoxContainer = %Body
@onready var close_button: Button = %CloseButton
@onready var confirm_button: Button = %ConfirmButton
@onready var error_label: Label = %ErrorLabel

var flow
var choice: Dictionary = {}
var buttons_bound := false

func bind(controller) -> void:
	flow = controller
	if not buttons_bound:
		close_button.pressed.connect(func(): closed.emit())
		confirm_button.pressed.connect(_confirm)
		buttons_bound = true
	_reset_choice()
	_rebuild()

func _reset_choice() -> void:
	choice = {
		"roll_hp": false,
		"class_id": "",
		"subclass": "",
		"take_feat": false,
		"feat": "",
		"asi_one": "con",
		"asi_one_amount": 0,
		"asi_two": "dex",
		"asi_two_amount": 0,
		"new_cantrips": [],
		"new_spells": [],
		"prepared_spells": [],
	}
	if flow != null:
		choice["prepared_spells"] = flow.sheet.get("spells", []).duplicate()

func _current_level() -> int:
	return int(flow.sheet.get("level", 1))

func _next_level() -> int:
	return _current_level() + 1

func _class_info() -> Dictionary:
	var class_id := str(choice.get("class_id", ""))
	if class_id == "":
		class_id = str(flow.sheet.get("class", ""))
	return flow.creator.get_class(class_id)

func _asi_at_level(levels: Array, next: int) -> bool:
	for item in levels:
		if int(item) == next:
			return true
	return false

func _rebuild() -> void:
	for child in body.get_children():
		child.queue_free()
	var name := str(flow.sheet.get("name", ""))
	if name == "":
		name = "%s %s" % [str(flow.sheet.get("race", "")).capitalize(), str(flow.sheet.get("class", "")).capitalize()]
	title.text = "%s: Level %d -> %d" % [name, _current_level(), _next_level()]
	error_label.text = tr("")
	_add_hp_choices()
	_add_class_choices()
	_add_subclass_choices()
	_add_asi_choices()
	_add_spell_choices()
	_add_prepared_choices()

func _add_section(text: String) -> void:
	var label := Label.new()
	label.theme_type_variation = &"SectionLabel"
	label.text = text
	label.horizontal_alignment = HORIZONTAL_ALIGNMENT_LEFT
	body.add_child(label)

func _add_button(text: String, pressed: bool, callback: Callable) -> void:
	var button := Button.new()
	button.text = text
	button.toggle_mode = true
	button.button_pressed = pressed
	button.alignment = HORIZONTAL_ALIGNMENT_LEFT
	button.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	button.custom_minimum_size = Vector2(0, 28)
	button.theme_type_variation = &"ChoiceSelected" if pressed else &"ChoiceButton"
	button.pressed.connect(callback)
	body.add_child(button)

func _add_hp_choices() -> void:
	_add_section("Hit Points")
	_add_button("Average HP", not bool(choice.get("roll_hp", false)), func():
		choice["roll_hp"] = false
		_rebuild()
	)
	_add_button("Roll HP", bool(choice.get("roll_hp", false)), func():
		choice["roll_hp"] = true
		_rebuild()
	)

func _max_spell_level() -> int:
	return clampi(int((_next_level() + 1) / 2), 1, 5)

func _add_class_choices() -> void:
	if flow == null or flow.creator == null:
		return
	if not flow.creator.multiclassing_enabled() and not bool(flow.get("force_multiclass")):
		return
	_add_section(tr("Class for this level"))
	var current := str(flow.sheet.get("class", ""))
	_add_button(tr("Continue %s") % current.capitalize(), str(choice.get("class_id", "")) == "", func():
		choice["class_id"] = ""
		_rebuild()
	)
	for class_id in ["barbarian", "bard", "cleric", "druid", "fighter", "monk", "paladin", "ranger", "rogue", "sorcerer", "warlock", "wizard"]:
		if class_id == current:
			continue
		_add_button(tr("Multiclass %s") % class_id.capitalize(), str(choice.get("class_id", "")) == class_id, func():
			choice["class_id"] = class_id
			_rebuild()
		)

func _add_subclass_choices() -> void:
	var class_info := _class_info()
	var class_level := _next_level()
	if str(choice.get("class_id", "")) != "":
		class_info = flow.creator.get_class(str(choice.get("class_id", "")))
		class_level = 1
	if int(class_info.get("subclass_level", 0)) != class_level:
		return
	_add_section("Subclass")
	for subclass in class_info.get("subclasses", []):
		var id := str(subclass)
		_add_button(id.capitalize(), str(choice.get("subclass", "")) == id, func():
			choice["subclass"] = id
			_rebuild()
		)

func _add_asi_choices() -> void:
	var class_info := _class_info()
	var asi_levels: Array = class_info.get("asi_levels", [])
	if not _asi_at_level(asi_levels, _next_level()):
		return
	_add_section("Ability Score Improvement / Feat")
	for key in ["str", "dex", "con", "int", "wis", "cha"]:
		_add_button("+2 %s" % key.to_upper(), int(choice.get("asi_one_amount", 0)) == 2 and str(choice.get("asi_one", "")) == key and not bool(choice.get("take_feat", false)), func():
			choice["take_feat"] = false
			choice["asi_one"] = key
			choice["asi_one_amount"] = 2
			choice["asi_two_amount"] = 0
			_rebuild()
		)
	if flow.creator.feats_enabled():
		_add_button("Feat: Grappler", bool(choice.get("take_feat", false)), func():
			choice["take_feat"] = true
			choice["feat"] = "grappler"
			choice["asi_one_amount"] = 0
			_rebuild()
		)

func _add_spell_choices() -> void:
	var class_id := str(flow.sheet.get("class", ""))
	var class_info := _class_info()
	if str(class_info.get("spellcasting", "none")) == "none":
		return
	var next := _next_level()
	var known: Array = class_info.get("cantrips_known", [])
	var gained := 0
	if known.size() >= next and known.size() >= next - 1:
		gained = int(known[next - 1]) - int(known[next - 2])
	if gained > 0:
		var picked: Array = choice.get("new_cantrips", [])
		_add_section("Cantrips  Choose %d cantrip (%d/%d)" % [gained, picked.size(), gained])
		for spell in flow.creator.list_spells(class_id, 0):
			var id := str(spell.get("id", ""))
			if flow.sheet.get("cantrips", []).has(id):
				continue
			_add_button(str(spell.get("name", id)), picked.has(id), func():
				var selected: Array = choice.get("new_cantrips", []).duplicate()
				if selected.has(id):
					selected.erase(id)
				elif selected.size() < gained:
					selected.append(id)
				choice["new_cantrips"] = selected
				_rebuild()
			)
	if class_id == "wizard":
		var book: Array = class_info.get("spellbook_spells", [])
		var add := 0
		if book.size() >= next:
			add = int(book[next - 1]) - int(book[next - 2])
		if add <= 0:
			return
		var selected: Array = choice.get("new_spells", [])
		_add_section("Spells  Add %d spells (%d/%d)" % [add, selected.size(), add])
		var max_level := _max_spell_level()
		for level in range(1, max_level + 1):
			for spell in flow.creator.list_spells(class_id, level):
				var id := str(spell.get("id", ""))
				if flow.sheet.get("spellbook", []).has(id):
					continue
				_add_button(str(spell.get("name", id)), selected.has(id), func():
					var current: Array = choice.get("new_spells", []).duplicate()
					if current.has(id):
						current.erase(id)
					elif current.size() < add:
						current.append(id)
					choice["new_spells"] = current
					_rebuild()
				)

func _prepared_limit() -> int:
	var class_info := _class_info()
	var formula := str(class_info.get("spells_prepared_formula", ""))
	if formula == "":
		return 0
	var abilities: Dictionary = flow.sheet.get("abilities", {})
	var key := "int"
	if formula.begins_with("wis"):
		key = "wis"
	elif formula.begins_with("cha"):
		key = "cha"
	var score := int(abilities.get(key, 10))
	var modifier := int(floor((score - 10) / 2.0))
	var level := _next_level()
	if formula.ends_with("half_level"):
		return maxi(1, modifier + int(level / 2))
	return maxi(1, modifier + level)

func _add_prepared_choices() -> void:
	var class_id := str(flow.sheet.get("class", ""))
	var class_info := _class_info()
	if str(class_info.get("spellcasting", "none")) == "none":
		return
	var limit := _prepared_limit()
	if limit <= 0:
		return
	var pool: Array = []
	if class_id == "wizard":
		pool = flow.sheet.get("spellbook", []).duplicate()
		for id in choice.get("new_spells", []):
			if not pool.has(id):
				pool.append(id)
	else:
		var max_level := _max_spell_level()
		for level in range(1, max_level + 1):
			for spell in flow.creator.list_spells(class_id, level):
				pool.append(str(spell.get("id", "")))
	var prepared: Array = choice.get("prepared_spells", []).duplicate()
	var kept: Array = []
	for id in prepared:
		if pool.has(id) and kept.size() < limit:
			kept.append(id)
	for id in pool:
		if kept.size() >= limit:
			break
		if not kept.has(id):
			kept.append(id)
	choice["prepared_spells"] = kept
	_add_section("Prepared Spells  Prepare %d (%d/%d)" % [limit, kept.size(), limit])
	for id in pool:
		var spell_name := str(id)
		for level in range(1, _max_spell_level() + 1):
			for spell in flow.creator.list_spells(class_id, level):
				if str(spell.get("id", "")) == str(id):
					spell_name = str(spell.get("name", id))
		_add_button(spell_name, kept.has(id), func():
			var current: Array = choice.get("prepared_spells", []).duplicate()
			if current.has(id):
				current.erase(id)
			elif current.size() < limit:
				current.append(id)
			choice["prepared_spells"] = current
			_rebuild()
		)

func section_texts() -> PackedStringArray:
	var texts := PackedStringArray()
	for child in body.get_children():
		if child is Label:
			texts.append(str(child.text))
	return texts

func choice_button_texts() -> PackedStringArray:
	var texts := PackedStringArray()
	for child in body.get_children():
		if child is Button:
			texts.append(str(child.text))
	return texts

func _confirm() -> void:
	confirmed.emit(choice)
