extends RefCounted

static func parse(value: Variant, fallback: Color) -> Color:
	var text := str(value).strip_edges()
	if text.begins_with("\"") and text.ends_with("\"") and text.length() >= 2:
		text = text.substr(1, text.length() - 2).strip_edges()
	if text == "":
		return fallback
	if Color.html_is_valid(text):
		return Color.html(text)
	return Color.from_string(text, fallback)
