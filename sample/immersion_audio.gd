extends Node

var ambient_a: AudioStreamPlayer
var ambient_b: AudioStreamPlayer
var music_a: AudioStreamPlayer
var music_b: AudioStreamPlayer
var ambient_using_a := true
var music_using_a := true
var current_ambient := ""
var current_music := ""
var master_volume := 0.8
var ambient_volume := 0.7
var music_volume := 0.55
var sfx_volume := 0.85
var fade_seconds := 1.1

func _ready() -> void:
	ambient_a = _make_player("AmbientA")
	ambient_b = _make_player("AmbientB")
	music_a = _make_player("MusicA")
	music_b = _make_player("MusicB")
	_load_settings()

func _make_player(player_name: String) -> AudioStreamPlayer:
	var player := AudioStreamPlayer.new()
	player.name = player_name
	player.bus = "Music" if player_name.begins_with("Music") else "Ambience"
	add_child(player)
	return player

func _load_settings() -> void:
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_audio.cfg") == OK:
		master_volume = float(cfg.get_value("audio", "master", master_volume))
		ambient_volume = float(cfg.get_value("audio", "ambient", ambient_volume))
		music_volume = float(cfg.get_value("audio", "music", music_volume))
		sfx_volume = float(cfg.get_value("audio", "sfx", sfx_volume))
	_apply_volumes()
	var parent := get_parent()
	if parent != null:
		var sfx := parent.get_node_or_null("SfxAudio")
		if sfx != null and sfx.has_method("set_volumes"):
			sfx.set_volumes(master_volume, sfx_volume)

func save_settings() -> void:
	var cfg := ConfigFile.new()
	cfg.set_value("audio", "master", master_volume)
	cfg.set_value("audio", "ambient", ambient_volume)
	cfg.set_value("audio", "music", music_volume)
	cfg.set_value("audio", "sfx", sfx_volume)
	cfg.save("user://hexcore_audio.cfg")

func set_volumes(master: float, ambient: float, music: float, sfx: float = -1.0) -> void:
	master_volume = clampf(master, 0.0, 1.0)
	ambient_volume = clampf(ambient, 0.0, 1.0)
	music_volume = clampf(music, 0.0, 1.0)
	if sfx >= 0.0:
		sfx_volume = clampf(sfx, 0.0, 1.0)
	_apply_volumes()
	var parent := get_parent()
	if parent != null:
		var sfx_node := parent.get_node_or_null("SfxAudio")
		if sfx_node != null and sfx_node.has_method("set_volumes"):
			sfx_node.set_volumes(master_volume, sfx_volume)
	save_settings()

func play_room(ambient_path: String, music_path: String) -> void:
	_crossfade(true, ambient_path)
	_crossfade(false, music_path)

func _crossfade(ambient: bool, path: String) -> void:
	var current := current_ambient if ambient else current_music
	if path == current:
		return
	var outgoing: AudioStreamPlayer = (ambient_a if ambient_using_a else ambient_b) if ambient else (music_a if music_using_a else music_b)
	var incoming: AudioStreamPlayer = (ambient_b if ambient_using_a else ambient_a) if ambient else (music_b if music_using_a else music_a)
	if ambient:
		ambient_using_a = not ambient_using_a
		current_ambient = path
	else:
		music_using_a = not music_using_a
		current_music = path
	incoming.stop()
	var stream: AudioStream = _load_stream(path)
	if stream != null:
		if stream is AudioStreamOggVorbis:
			(stream as AudioStreamOggVorbis).loop = true
		incoming.stream = stream
		incoming.volume_db = -80.0
		incoming.play()
	var target_db := linear_to_db(maxf(0.0001, master_volume * (ambient_volume if ambient else music_volume)))
	var tween := create_tween()
	tween.tween_method(func(v: float): outgoing.volume_db = v, outgoing.volume_db, -80.0, fade_seconds)
	if incoming.playing:
		tween.parallel().tween_method(func(v: float): incoming.volume_db = v, -80.0, target_db, fade_seconds)
	tween.tween_callback(func():
		outgoing.stop()
	)

func _load_stream(path: String) -> AudioStream:
	if path == "":
		return null
	if ResourceLoader.exists(path):
		var loaded: Resource = load(path)
		if loaded is AudioStream:
			return loaded as AudioStream
	var fs_path := path
	if path.begins_with("res://"):
		fs_path = ProjectSettings.globalize_path(path)
	if fs_path.ends_with(".ogg") and FileAccess.file_exists(fs_path):
		return AudioStreamOggVorbis.load_from_file(fs_path)
	return null

func _apply_volumes() -> void:
	var ambient_db := linear_to_db(maxf(0.0001, master_volume * ambient_volume))
	var music_db := linear_to_db(maxf(0.0001, master_volume * music_volume))
	for player in [ambient_a, ambient_b]:
		if player != null and player.playing:
			player.volume_db = ambient_db
	for player in [music_a, music_b]:
		if player != null and player.playing:
			player.volume_db = music_db
