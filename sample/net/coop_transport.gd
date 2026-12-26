extends Node

## Thin Godot high-level multiplayer transport (ENet listen-server).
## The C++ rules core stays network-agnostic; this node only moves
## versioned protocol bytes between peers.

signal peer_joined(peer_id: int)
signal peer_left(peer_id: int)
signal connected_to_host
signal connection_failed
signal host_disconnected
signal host_message(bytes: PackedByteArray)
signal client_message(peer_id: int, bytes: PackedByteArray)
signal smoke_ack(peer_id: int)
signal smoke_finish

var peer: ENetMultiplayerPeer
var is_host := false
var port := 7777

func host_listen(listen_port: int, max_clients: int) -> Error:
	port = listen_port
	peer = ENetMultiplayerPeer.new()
	var err := peer.create_server(port, max_clients)
	if err != OK:
		return err
	multiplayer.multiplayer_peer = peer
	is_host = true
	if not multiplayer.peer_connected.is_connected(_on_peer_connected):
		multiplayer.peer_connected.connect(_on_peer_connected)
		multiplayer.peer_disconnected.connect(_on_peer_disconnected)
	return OK

func join_host(address: String, join_port: int) -> Error:
	port = join_port
	peer = ENetMultiplayerPeer.new()
	var err := peer.create_client(address, port)
	if err != OK:
		return err
	multiplayer.multiplayer_peer = peer
	is_host = false
	if not multiplayer.connected_to_server.is_connected(_on_connected):
		multiplayer.connected_to_server.connect(_on_connected)
		multiplayer.connection_failed.connect(_on_connection_failed)
		multiplayer.server_disconnected.connect(_on_server_disconnected)
	return OK

func send_to_host(bytes: PackedByteArray) -> void:
	rpc_id(1, "receive_client_bytes", bytes)

func send_smoke_ack() -> void:
	rpc_id(1, "receive_smoke_ack")

func send_smoke_finish() -> void:
	for peer_id in multiplayer.get_peers():
		rpc_id(peer_id, "receive_smoke_finish")

func send_to_peer(peer_id: int, bytes: PackedByteArray) -> void:
	rpc_id(peer_id, "receive_host_bytes", bytes)

func send_to_all_clients(bytes_for_peer: Callable) -> void:
	for peer_id in multiplayer.get_peers():
		send_to_peer(peer_id, bytes_for_peer.call(peer_id))

@rpc("any_peer", "reliable")
func receive_client_bytes(bytes: PackedByteArray) -> void:
	if not is_host:
		return
	client_message.emit(multiplayer.get_remote_sender_id(), bytes)

@rpc("authority", "reliable")
func receive_host_bytes(bytes: PackedByteArray) -> void:
	if is_host:
		return
	host_message.emit(bytes)

@rpc("any_peer", "reliable")
func receive_smoke_ack() -> void:
	if not is_host:
		return
	smoke_ack.emit(multiplayer.get_remote_sender_id())

@rpc("authority", "reliable")
func receive_smoke_finish() -> void:
	if is_host:
		return
	smoke_finish.emit()

func _on_peer_connected(peer_id: int) -> void:
	peer_joined.emit(peer_id)

func _on_peer_disconnected(peer_id: int) -> void:
	peer_left.emit(peer_id)

func _on_connected() -> void:
	connected_to_host.emit()

func _on_connection_failed() -> void:
	connection_failed.emit()

func _on_server_disconnected() -> void:
	host_disconnected.emit()
