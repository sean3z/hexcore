extends Node

const POOL_2D := 8
const POOL_3D := 8

var players_2d: Array = []
var players_3d: Array = []
var next_2d := 0
var next_3d := 0
var master_volume := 0.8
var sfx_volume := 0.85
var rng := RandomNumberGenerator.new()
var enabled := true

func _ready() -> void:
	rng.randomize()
	for i in POOL_2D:
		players_2d.append(_make_player_2d("Sfx2D%d" % i))
	for i in POOL_3D:
		players_3d.append(_make_player_3d("Sfx3D%d" % i))

func _make_player_2d(player_name: String) -> AudioStreamPlayer:
	var player := AudioStreamPlayer.new()
	player.name = player_name
	player.bus = "Master"
	add_child(player)
	return player

func _make_player_3d(player_name: String) -> AudioStreamPlayer3D:
	var player := AudioStreamPlayer3D.new()
	player.name = player_name
	player.bus = "Master"
	player.max_distance = 48.0
	player.unit_size = 8.0
	add_child(player)
	return player

func set_volumes(master: float, sfx: float) -> void:
	master_volume = clampf(master, 0.0, 1.0)
	sfx_volume = clampf(sfx, 0.0, 1.0)

func play_cue(cue: Dictionary, world: Vector3 = Vector3.ZERO) -> void:
	if not enabled:
		return
	var files: Array = cue.get("files", [])
	if files.is_empty():
		return
	var path := str(files[rng.randi_range(0, files.size() - 1)])
	var stream := _load_stream(path)
	if stream == null:
		return
	var pitch_jitter := float(cue.get("pitch_jitter", 0.0))
	var volume_jitter := float(cue.get("volume_jitter", 0.0))
	var pitch := 1.0 + rng.randf_range(-pitch_jitter, pitch_jitter)
	var cue_volume := float(cue.get("volume", 1.0))
	var jittered := cue_volume * (1.0 + rng.randf_range(-volume_jitter, volume_jitter))
	var linear := clampf(master_volume * sfx_volume * jittered, 0.0001, 1.5)
	var spatial := bool(cue.get("spatial", true))
	if spatial:
		var player: AudioStreamPlayer3D = players_3d[next_3d]
		next_3d = (next_3d + 1) % players_3d.size()
		player.stop()
		player.stream = stream
		player.pitch_scale = maxf(0.5, pitch)
		player.volume_db = linear_to_db(linear)
		player.global_position = world
		player.play()
	else:
		var player2: AudioStreamPlayer = players_2d[next_2d]
		next_2d = (next_2d + 1) % players_2d.size()
		player2.stop()
		player2.stream = stream
		player2.pitch_scale = maxf(0.5, pitch)
		player2.volume_db = linear_to_db(linear)
		player2.play()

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
