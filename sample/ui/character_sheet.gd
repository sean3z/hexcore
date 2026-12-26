extends PanelContainer

signal closed

const SKILLS := [
	["athletics", "str"],
	["acrobatics", "dex"],
	["sleight_of_hand", "dex"],
	["stealth", "dex"],
	["arcana", "int"],
	["history", "int"],
	["investigation", "int"],
	["nature", "int"],
	["religion", "int"],
	["animal_handling", "wis"],
	["insight", "wis"],
	["medicine", "wis"],
	["perception", "wis"],
	["survival", "wis"],
	["deception", "cha"],
	["intimidation", "cha"],
	["performance", "cha"],
	["persuasion", "cha"],
]
const SAVES := ["str", "dex", "con", "int", "wis", "cha"]

var actor: Dictionary = {}
var sheet: Dictionary = {}
var feature_catalog: Dictionary = {}
var body: VBoxContainer
var tabs: TabContainer

func _ready() -> void:
	theme = load("res://ui/theme_select.gd").load_active_theme()
	theme_type_variation = &"OpaquePanel"
	modulate.a = 0.0
	var tween := create_tween()
	tween.tween_property(self, "modulate:a", 1.0, 0.16)
	mouse_filter = Control.MOUSE_FILTER_STOP
	_fit_to_viewport()
	call_deferred("_fit_to_viewport")
	var viewport := get_viewport()
	if viewport != null and not viewport.size_changed.is_connected(_fit_to_viewport):
		viewport.size_changed.connect(_fit_to_viewport)
	_load_features()
	var root := VBoxContainer.new()
	add_child(root)
	var header := HBoxContainer.new()
	root.add_child(header)
	var title := Label.new()
	title.theme_type_variation = &"TitleLabel"
	title.text = tr("Character Sheet")
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	header.add_child(title)
	var close := Button.new()
	close.text = tr("Close")
	close.pressed.connect(func(): closed.emit())
	header.add_child(close)
	tabs = TabContainer.new()
	tabs.size_flags_vertical = Control.SIZE_EXPAND_FILL
	root.add_child(tabs)
	_build_tabs()

func _hotbar_top() -> float:
	var view_h := get_viewport_rect().size.y
	var hud := get_tree().root.find_child("HudRoot", true, false)
	if hud != null and hud.has_method("slot"):
		var hotbar: Variant = hud.slot("hotbar")
		if hotbar is Control and (hotbar as Control).visible:
			var top := (hotbar as Control).get_global_rect().position.y
			if top > 80.0:
				return top
	return view_h - 16.0

func _fit_to_viewport() -> void:
	var view := get_viewport_rect().size
	var top := 16.0
	var bottom := _hotbar_top() - 12.0
	var width := minf(1000.0, maxf(view.x - 48.0, 320.0))
	var height := minf(760.0, maxf(bottom - top, 240.0))
	set_anchors_preset(Control.PRESET_CENTER_TOP)
	anchor_left = 0.5
	anchor_right = 0.5
	anchor_top = 0.0
	anchor_bottom = 0.0
	offset_left = -width * 0.5
	offset_right = width * 0.5
	offset_top = top
	offset_bottom = top + height
	custom_minimum_size = Vector2(minf(width, 640.0), minf(height, 280.0))
	if tabs != null:
		for child in tabs.get_children():
			if child is ScrollContainer:
				(child as ScrollContainer).custom_minimum_size = Vector2(240, 120)

func _unhandled_input(event: InputEvent) -> void:
	if not visible:
		return
	if event is InputEventKey and event.pressed and not event.echo:
		if event.keycode == KEY_ESCAPE or event.keycode == KEY_C:
			closed.emit()
			get_viewport().set_input_as_handled()

func show_actor(next_actor: Dictionary, next_sheet: Dictionary = {}) -> void:
	actor = next_actor
	sheet = next_sheet
	_rebuild()

func _load_features() -> void:
	feature_catalog.clear()
	var path := "res://../data/srd51/features.yaml"
	var fs_path := ProjectSettings.globalize_path("res://").path_join("..").path_join("data").path_join("srd51").path_join("features.yaml")
	if not FileAccess.file_exists(fs_path):
		fs_path = ProjectSettings.globalize_path("res://").path_join("data").path_join("srd51").path_join("features.yaml")
	if not FileAccess.file_exists(fs_path):
		return
	var text := FileAccess.get_file_as_string(fs_path)
	var current := ""
	for line in text.split("\n"):
		var stripped := line.strip_edges()
		if stripped.begins_with("- id:"):
			current = stripped.get_slice(":", 1).strip_edges()
			feature_catalog[current] = {"name": current, "description": ""}
		elif current != "" and stripped.begins_with("name:"):
			feature_catalog[current]["name"] = stripped.get_slice(":", 1).strip_edges()
		elif current != "" and stripped.begins_with("description:"):
			feature_catalog[current]["description"] = stripped.get_slice(":", 1).strip_edges()

func _build_tabs() -> void:
	for title in [tr("Overview"), tr("Skills"), tr("Features"), tr("Spells"), tr("Gear")]:
		var scroll := ScrollContainer.new()
		scroll.name = title
		scroll.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
		scroll.custom_minimum_size = Vector2(240, 120)
		scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
		scroll.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
		var box := VBoxContainer.new()
		box.name = "Body"
		box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		box.custom_minimum_size = Vector2(0, 0)
		scroll.add_child(box)
		tabs.add_child(scroll)

func _tab_body(index: int) -> VBoxContainer:
	return tabs.get_child(index).get_node("Body")

func _clear(box: VBoxContainer) -> void:
	for child in box.get_children():
		box.remove_child(child)
		child.free()

func _label(text: String, variation: String = "") -> Label:
	var label := Label.new()
	label.text = text
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	label.clip_text = false
	label.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	if variation != "":
		label.theme_type_variation = variation
	return label

func _mod(score: int) -> int:
	return int(floor((score - 10) / 2.0))

func _fmt_mod(value: int) -> String:
	return ("%+d" % value)

func _ability_score(key: String) -> int:
	var abilities: Dictionary = actor.get("abilities", sheet.get("abilities", {}))
	return int(abilities.get(key, abilities.get(key.to_upper(), 10)))

func _proficient_skill(skill: String) -> bool:
	var skills: Array = actor.get("skills", sheet.get("skills", []))
	for item in skills:
		if str(item).to_lower() == skill:
			return true
	return false

func _proficient_save(key: String) -> bool:
	var saves: Array = actor.get("save_proficiencies", sheet.get("save_proficiencies", []))
	for item in saves:
		if str(item).to_lower() == key:
			return true
	return false

func _rebuild() -> void:
	for i in tabs.get_child_count():
		_clear(_tab_body(i))
	_fill_overview()
	_fill_skills()
	_fill_features()
	_fill_spells()
	_fill_gear()

func _fill_overview() -> void:
	var box := _tab_body(0)
	var row := HBoxContainer.new()
	box.add_child(row)
	var frame := PanelContainer.new()
	frame.theme_type_variation = &"PortraitFrame"
	frame.custom_minimum_size = Vector2(148, 148)
	var portrait := TextureRect.new()
	portrait.custom_minimum_size = Vector2(136, 136)
	portrait.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	portrait.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	var icons = load("res://ui/icon_map.gd")
	var crest_tex: Texture2D = icons.crest_for(actor if not actor.is_empty() else sheet)
	portrait.texture = crest_tex
	frame.add_child(portrait)
	row.add_child(frame)
	var ident := VBoxContainer.new()
	ident.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	row.add_child(ident)
	ident.add_child(_label(str(actor.get("name", sheet.get("name", tr("Character")))), "TitleLabel"))
	var race := str(actor.get("race", sheet.get("race", ""))).capitalize()
	var class_line := _class_line()
	var level := int(actor.get("level", sheet.get("level", 1)))
	ident.add_child(_label("%s  ·  %s  ·  %s %d" % [race, class_line, tr("Level"), level], "SectionLabel"))
	var xp := int(actor.get("xp", sheet.get("xp", 0)))
	var next_xp := 0
	if level < 20:
		next_xp = _xp_for(level + 1)
	ident.add_child(_label("%s %d    %s %d" % [tr("XP"), xp, tr("Next"), next_xp]))
	var stats := HBoxContainer.new()
	box.add_child(stats)
	for pair in [
		[tr("AC"), str(actor.get("ac", sheet.get("armor_class", 10)))],
		[tr("HP"), "%s / %s" % [str(actor.get("hp", sheet.get("hp", 1))), str(actor.get("max_hp", sheet.get("max_hp", 1)))]],
		[tr("Speed"), str(actor.get("speed", sheet.get("speed", 30)))],
		[tr("Initiative"), _fmt_mod(int(actor.get("initiative", _mod(_ability_score("dex")))))],
		[tr("Proficiency"), _fmt_mod(int(actor.get("proficiency_bonus", sheet.get("proficiency_bonus", 2))))],
	]:
		var cell := VBoxContainer.new()
		cell.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		cell.add_child(_label(str(pair[0]), "SectionLabel"))
		cell.add_child(_label(str(pair[1]), "StatValue"))
		stats.add_child(cell)
	box.add_child(_label(tr("Abilities"), "SectionLabel"))
	var abilities := HBoxContainer.new()
	box.add_child(abilities)
	for key in SAVES:
		var score := _ability_score(key)
		var cell := VBoxContainer.new()
		cell.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		var icon := TextureRect.new()
		icon.custom_minimum_size = Vector2(36, 36)
		icon.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		icon.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
		var icon_path := "res://assets/ui/icons/%s.png" % key
		if ResourceLoader.exists(icon_path):
			icon.texture = load(icon_path)
		cell.add_child(icon)
		cell.add_child(_label(key.to_upper(), "SectionLabel"))
		cell.add_child(_label(str(score), "StatValue"))
		cell.add_child(_label(_fmt_mod(_mod(score))))
		abilities.add_child(cell)
	var conditions: Array = actor.get("conditions", [])
	var conditions_label := _label(tr("Conditions"), "SectionLabel")
	conditions_label.autowrap_mode = TextServer.AUTOWRAP_OFF
	conditions_label.clip_text = false
	conditions_label.custom_minimum_size = Vector2(120, 22)
	box.add_child(conditions_label)
	if conditions.is_empty():
		box.add_child(_label(tr("None")))
	else:
		var cond_row := HBoxContainer.new()
		box.add_child(cond_row)
		for condition in conditions:
			var chip := HBoxContainer.new()
			var cond_icon := TextureRect.new()
			cond_icon.custom_minimum_size = Vector2(24, 24)
			cond_icon.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
			var cond_key := str(condition).to_lower()
			var cond_path := "res://assets/ui/icons/%s.png" % cond_key
			if not ResourceLoader.exists(cond_path):
				cond_path = "res://assets/ui/icons/condition.png"
			if ResourceLoader.exists(cond_path):
				cond_icon.texture = load(cond_path)
			chip.add_child(cond_icon)
			chip.add_child(_label(str(condition).capitalize()))
			cond_row.add_child(chip)

func _class_line() -> String:
	var classes: Array = sheet.get("classes", [])
	if classes.is_empty():
		return str(actor.get("class", sheet.get("class", ""))).capitalize()
	var parts: PackedStringArray = []
	for row in classes:
		if row is Dictionary:
			parts.append("%s %s" % [str(row.get("class", "")).capitalize(), str(row.get("level", 1))])
	return " / ".join(parts)

func _xp_for(level: int) -> int:
	var table := [0, 0, 300, 900, 2700, 6500, 14000, 23000, 34000, 48000, 64000, 85000, 100000, 120000, 140000, 165000, 195000, 225000, 265000, 305000, 355000]
	if level < 1:
		return 0
	if level > 20:
		return table[20]
	return table[level]

func _fill_skills() -> void:
	var box := _tab_body(1)
	var prof := int(actor.get("proficiency_bonus", sheet.get("proficiency_bonus", 2)))
	box.add_child(_label(tr("Saving Throws"), "SectionLabel"))
	for key in SAVES:
		var bonus := _mod(_ability_score(key))
		var mark := "●" if _proficient_save(key) else "○"
		if _proficient_save(key):
			bonus += prof
		box.add_child(_label("%s  %s  %s" % [mark, key.to_upper(), _fmt_mod(bonus)]))
	box.add_child(_label(tr("Skills"), "SectionLabel"))
	for pair in SKILLS:
		var skill := str(pair[0])
		var ability := str(pair[1])
		var bonus := _mod(_ability_score(ability))
		var proficient := _proficient_skill(skill)
		if proficient:
			bonus += prof
		var mark := "●" if proficient else "○"
		box.add_child(_label("%s  %s  %s" % [mark, skill.capitalize().replace("_", " "), _fmt_mod(bonus)]))

func _feature_name(id: String) -> String:
	if feature_catalog.has(id) and str(feature_catalog[id].get("name", "")) != "":
		return str(feature_catalog[id]["name"])
	return tr(id.replace("_", " ").capitalize())

func _feature_description(id: String) -> String:
	if feature_catalog.has(id):
		return str(feature_catalog[id].get("description", ""))
	return tr(id.replace("_", " ").capitalize())

func _fill_features() -> void:
	var box := _tab_body(2)
	var features: Array = actor.get("features", sheet.get("features", []))
	if features.is_empty():
		box.add_child(_label(tr("None")))
		return
	for feature in features:
		var id := str(feature)
		var button := Button.new()
		button.theme_type_variation = &"ChoiceButton"
		button.text = _feature_name(id)
		button.tooltip_text = _feature_description(id)
		button.alignment = HORIZONTAL_ALIGNMENT_LEFT
		box.add_child(button)
	var traits: Array = actor.get("traits", sheet.get("traits", []))
	if not traits.is_empty():
		box.add_child(_label(tr("Traits"), "SectionLabel"))
		for trait_name in traits:
			box.add_child(_label(str(trait_name).replace("_", " ").capitalize()))

func _fill_spells() -> void:
	var box := _tab_body(3)
	var slots: Array = actor.get("slots", sheet.get("spell_slots", []))
	var spells: Array = actor.get("spells", sheet.get("spells", []))
	if slots.is_empty() and spells.is_empty():
		box.add_child(_label(tr("No spells")))
		return
	box.add_child(_label(tr("Spell Slots"), "SectionLabel"))
	for i in slots.size():
		if int(slots[i]) > 0:
			box.add_child(_label("%s %d: %d" % [tr("Level"), i, int(slots[i])]))
	box.add_child(_label(tr("Spells"), "SectionLabel"))
	for spell in spells:
		var spell_row := HBoxContainer.new()
		var spell_icon := TextureRect.new()
		spell_icon.custom_minimum_size = Vector2(24, 24)
		spell_icon.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		var icons = load("res://ui/icon_map.gd")
		var spell_tex: Texture2D = icons.texture_for("cast:" + str(spell))
		spell_icon.texture = spell_tex
		spell_row.add_child(spell_icon)
		spell_row.add_child(_label(str(spell).get_slice(".", 1).replace("_", " ").capitalize()))
		box.add_child(spell_row)

func _fill_gear() -> void:
	var box := _tab_body(4)
	var inventory: Dictionary = actor.get("inventory", {})
	var equipped: Dictionary = inventory.get("equipped", {})
	box.add_child(_label(tr("Equipped"), "SectionLabel"))
	for slot in ["main_hand", "off_hand", "armor"]:
		var instance := str(equipped.get(slot, ""))
		var name := tr("Empty")
		for item in inventory.get("items", []):
			if str(item.get("instance_id", "")) == instance:
				name = str(item.get("name", instance))
		box.add_child(_label("%s: %s" % [slot.replace("_", " ").capitalize(), name]))
