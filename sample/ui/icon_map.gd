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
}

static func texture_for(action_id: String, fallback: String = "spell") -> Texture2D:
	var key := action_id
	if action_id.begins_with("attack:"):
		key = "attack"
		if "bow" in action_id.to_lower() or "arrow" in action_id.to_lower():
			key = "bow"
	elif action_id.begins_with("cast:"):
		key = _spell_icon(action_id.get_slice(":", 1))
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

static func _spell_icon(spell_id: String) -> String:
	var name := spell_id.get_slice(".", 1).to_lower()
	if "fire" in name or "flame" in name or "burn" in name:
		return "fire"
	if "heal" in name or "cure" in name or "aid" in name:
		return "heart"
	if "shield" in name or "armor" in name or "ward" in name:
		return "abjuration"
	if "bolt" in name or "missile" in name:
		return "evocation"
	return "spell"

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
