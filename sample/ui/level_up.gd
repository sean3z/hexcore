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
		"subclass": "",
		"take_feat": false,
		"feat": "",
		"asi_one": "con",
		"asi_one_amount": 0,
		"asi_two": "dex",
		"asi_two_amount": 0,
		"new_cantrips": [],
		"new_spells": [],
	}

func _rebuild() -> void:
	for child in body.get_children():
		child.queue_free()
	title.text = "Level up %s (%s)" % [flow.sheet.get("name", ""), flow.sheet.get("level", 1)]
	error_label.text = ""
	_add_hp_choices()
	_add_subclass_choices()
	_add_asi_choices()
	_add_spell_choices()

func _add_button(text: String, pressed: bool, callback: Callable) -> void:
	var button := Button.new()
	button.text = text
	button.toggle_mode = true
	button.button_pressed = pressed
	button.custom_minimum_size = Vector2(280, 36)
	button.pressed.connect(callback)
	body.add_child(button)

func _add_hp_choices() -> void:
	var label := Label.new()
	label.text = "Hit points"
	body.add_child(label)
	_add_button("Average HP", not bool(choice.get("roll_hp", false)), func():
		choice["roll_hp"] = false
		_rebuild()
	)
	_add_button("Roll HP", bool(choice.get("roll_hp", false)), func():
		choice["roll_hp"] = true
		_rebuild()
	)

func _add_subclass_choices() -> void:
	var class_info: Dictionary = flow.creator.get_class(str(flow.sheet.get("class", "")))
	var next := int(flow.sheet.get("level", 1)) + 1
	if int(class_info.get("subclass_level", 0)) != next:
		return
	var label := Label.new()
	label.text = "Subclass"
	body.add_child(label)
	for subclass in class_info.get("subclasses", []):
		var id := str(subclass)
		_add_button(id.capitalize(), str(choice.get("subclass", "")) == id, func():
			choice["subclass"] = id
			_rebuild()
		)

func _add_asi_choices() -> void:
	var class_info: Dictionary = flow.creator.get_class(str(flow.sheet.get("class", "")))
	var next := int(flow.sheet.get("level", 1)) + 1
	var asi_levels: Array = class_info.get("asi_levels", [])
	if not asi_levels.has(next):
		return
	var label := Label.new()
	label.text = "Ability Score Improvement"
	body.add_child(label)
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
	var class_info: Dictionary = flow.creator.get_class(class_id)
	if str(class_info.get("spellcasting", "none")) == "none":
		return
	var next := int(flow.sheet.get("level", 1)) + 1
	var known: Array = class_info.get("cantrips_known", [])
	var gained := 0
	if known.size() >= next and known.size() >= next - 1:
		gained = int(known[next - 1]) - int(known[next - 2])
	if gained > 0:
		var label := Label.new()
		label.text = "New cantrip"
		body.add_child(label)
		for spell in flow.creator.list_spells(class_id, 0):
			var id := str(spell.get("id", ""))
			if flow.sheet.get("cantrips", []).has(id):
				continue
			_add_button(str(spell.get("name", id)), choice.get("new_cantrips", []).has(id), func():
				choice["new_cantrips"] = [id]
				_rebuild()
			)
	if class_id == "wizard":
		var book: Array = class_info.get("spellbook_spells", [])
		var add := 0
		if book.size() >= next:
			add = int(book[next - 1]) - int(book[next - 2])
		var label := Label.new()
		label.text = "Add %d spells" % add
		body.add_child(label)
		var max_level := 1
		if next >= 5:
			max_level = 3
		elif next >= 3:
			max_level = 2
		for level in range(1, max_level + 1):
			for spell in flow.creator.list_spells(class_id, level):
				var id := str(spell.get("id", ""))
				if flow.sheet.get("spellbook", []).has(id):
					continue
				var selected: Array = choice.get("new_spells", []).duplicate()
				_add_button(str(spell.get("name", id)), selected.has(id), func():
					if selected.has(id):
						selected.erase(id)
					elif selected.size() < add:
						selected.append(id)
					choice["new_spells"] = selected
					_rebuild()
				)

func _confirm() -> void:
	confirmed.emit(choice)
