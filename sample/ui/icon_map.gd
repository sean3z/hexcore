extends RefCounted

const ICONS := {
	"mode:move": "move",
	"dash": "dash",
	"disengage": "disengage",
	"dodge": "dodge",
	"hide": "hide",
	"stand": "stand",
	"help": "help",
	"ready": "ready",
	"shove": "shove",
	"grapple": "grapple",
	"offhand_attack": "offhand_attack",
	"search": "search",
	"disarm_trap": "disarm_trap",
	"short_rest": "short_rest",
	"long_rest": "long_rest",
	"spend_hit_die": "spend_hit_die",
	"recenter": "recenter",
	"level_up": "level_up",
	"end_turn": "end_turn",
	"save": "save",
	"settings": "settings",
	"second_wind": "heart",
	"action_surge": "dash",
	"channel_divinity": "cleric",
	"breath_weapon": "fire",
}

const CRESTS := {
	"fighter": "fighter",
	"wizard": "wizard",
	"cleric": "cleric",
	"rogue": "rogue",
	"barbarian": "barbarian",
	"goblin": "goblin",
	"bugbear": "bugbear",
	"skeleton": "skeleton",
	"zombie": "zombie",
	"wolf": "wolf",
	"dire_wolf": "wolf",
	"worg": "wolf",
	"knight": "fighter",
	"mage": "wizard",
	"rogue_hooded": "rogue",
}


static func texture_for(action_id: String, fallback: String = "spell") -> Texture2D:
	var key := action_id
	if action_id.begins_with("attack:"):
		key = _weapon_key(action_id.get_slice(":", 1))
	elif action_id.begins_with("cast:"):
		key = _spell_key(action_id.get_slice(":", 1))
	elif action_id.begins_with("lead:"):
		key = "lead"
	elif ICONS.has(action_id):
		key = str(ICONS[action_id])
	elif action_id in ["str", "dex", "con", "int", "wis", "cha"]:
		key = action_id
	var path := "res://assets/ui/icons/%s.png" % key
	if ResourceLoader.exists(path):
		return load(path)
	var fallback_path := "res://assets/ui/icons/%s.png" % fallback
	if ResourceLoader.exists(fallback_path):
		return load(fallback_path)
	return null


static func item_texture(item: Dictionary) -> Texture2D:
	var item_id := str(item.get("item_id", "")).get_slice(".", 1)
	if item_id == "":
		item_id = str(item.get("item_id", ""))
	var kind := str(item.get("kind", ""))
	var key := "item"
	if kind == "weapon":
		key = "weapon_" + item_id.replace(" ", "_").to_lower()
	elif kind == "armor":
		key = "armor_" + item_id.replace(" ", "_").to_lower()
	elif kind == "ammunition":
		key = "ammo_" + item_id.replace(" ", "_").to_lower()
	elif kind == "consumable":
		key = "potion"
	elif kind == "shield" or item_id.begins_with("shield"):
		key = "armor_" + item_id if item_id != "" else "shield"
	var path := "res://assets/ui/icons/%s.png" % key
	if ResourceLoader.exists(path):
		return load(path)
	if kind == "armor" and ResourceLoader.exists("res://assets/ui/icons/armor.png"):
		return load("res://assets/ui/icons/armor.png")
	if kind == "weapon" and ResourceLoader.exists("res://assets/ui/icons/weapon.png"):
		return load("res://assets/ui/icons/weapon.png")
	if ResourceLoader.exists("res://assets/ui/icons/item.png"):
		return load("res://assets/ui/icons/item.png")
	return null


static func crest_for(actor: Dictionary) -> Texture2D:
	var candidates: Array = [
		str(actor.get("class", "")).to_lower(),
		str(actor.get("id", "")).to_lower(),
		str(actor.get("model", "")).get_file().get_basename().to_lower(),
		str(actor.get("name", "")).to_lower().replace(" ", "_"),
	]
	for candidate in candidates:
		if candidate == "":
			continue
		var key := str(CRESTS.get(candidate, candidate))
		for token in ["goblin", "bugbear", "skeleton", "zombie", "wolf", "cleric", "wizard", "fighter", "rogue", "barbarian"]:
			if token in candidate:
				key = token
				break
		var path := "res://assets/ui/crests/%s.png" % key
		if ResourceLoader.exists(path):
			return load(path)
	var fallback := "res://assets/ui/crests/humanoid.png"
	if ResourceLoader.exists(fallback):
		return load(fallback)
	return null


static func tooltip_for(action: Dictionary) -> String:
	var label := str(action.get("label", action.get("id", "")))
	var tip := str(action.get("tooltip", label))
	var cost := str(action.get("cost", ""))
	var range_text := str(action.get("range", ""))
	var parts: PackedStringArray = [label]
	if cost != "":
		parts.append(cost)
	if range_text != "":
		parts.append(range_text)
	if tip != "" and tip != label:
		parts.append(tip)
	return "\n".join(parts)


static func _spell_key(spell_id: String) -> String:
	var slug := spell_id.get_slice(".", 1)
	if slug == "":
		slug = spell_id
	var path := "spell_%s" % slug
	if ResourceLoader.exists("res://assets/ui/icons/%s.png" % path):
		return path
	return "spell"


static func _weapon_key(weapon_name: String) -> String:
	var slug := weapon_name.strip_edges().to_lower().replace(" ", "_").replace("+", "plus_")
	slug = slug.replace("__", "_")
	var path := "weapon_%s" % slug
	if ResourceLoader.exists("res://assets/ui/icons/%s.png" % path):
		return path
	if "bow" in slug or "arrow" in slug:
		return "bow"
	return "attack"
