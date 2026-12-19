extends "res://ui/steps/step_base.gd"

const ABILITY_KEYS := ["str", "dex", "con", "int", "wis", "cha"]

@onready var method_list: VBoxContainer = %MethodList
@onready var score_list: VBoxContainer = %ScoreList

func refresh() -> void:
	for child in method_list.get_children():
		child.queue_free()
	for child in score_list.get_children():
		child.queue_free()
	var current := str(flow.draft.get("ability_method", "standard_array"))
	for method in ["standard_array", "point_buy", "rolled"]:
		var button := _option_button(method.replace("_", " ").capitalize(), method == current)
		button.pressed.connect(func():
			flow.set_choice("ability_method", method)
			if method == "rolled":
				var rolled: Dictionary = flow.creator.roll_ability_scores()
				flow.set_choice("rolled_scores", rolled.get("scores", []))
				var scores: Array = flow.draft.get("rolled_scores", [])
				if scores.size() == 6:
					flow.set_choice("abilities", {"str": scores[0], "dex": scores[1], "con": scores[2], "int": scores[3], "wis": scores[4], "cha": scores[5]})
			elif method == "point_buy":
				flow.set_choice("abilities", {"str": 15, "dex": 14, "con": 13, "int": 12, "wis": 10, "cha": 8})
			elif method == "standard_array":
				flow.set_choice("abilities", {"str": 15, "dex": 14, "con": 13, "int": 8, "wis": 12, "cha": 10})
			refresh()
		)
		method_list.add_child(button)
	var abilities: Dictionary = flow.draft.get("abilities", {})
	for key in ABILITY_KEYS:
		var row := HBoxContainer.new()
		var label := Label.new()
		label.text = "%s  %s" % [key.to_upper(), abilities.get(key, 10)]
		label.custom_minimum_size = Vector2(90, 0)
		row.add_child(label)
		var minus := Button.new()
		minus.text = "-"
		minus.custom_minimum_size = Vector2(40, 32)
		minus.pressed.connect(func():
			abilities[key] = int(abilities.get(key, 10)) - 1
			flow.set_choice("abilities", abilities)
			refresh()
		)
		row.add_child(minus)
		var plus := Button.new()
		plus.text = "+"
		plus.custom_minimum_size = Vector2(40, 32)
		plus.pressed.connect(func():
			abilities[key] = int(abilities.get(key, 10)) + 1
			flow.set_choice("abilities", abilities)
			refresh()
		)
		row.add_child(plus)
		score_list.add_child(row)
