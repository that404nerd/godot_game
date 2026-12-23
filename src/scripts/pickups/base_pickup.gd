class_name BasePickup extends Area3D

@onready var player: Player = get_tree().get_first_node_in_group("player")
@onready var weapon_manager: WeaponManager
@onready var audio_stream_player_3d: AudioStreamPlayer3D = $AudioStreamPlayer3D

func _ready() -> void:
	weapon_manager = player.get_weapon_manager()
	body_entered.connect(_on_pickup)
	audio_stream_player_3d.finished.connect(_on_ammo_collected)
	
func _on_pickup(body: Node3D) -> void:
	if not body is Player:
		return
		
	if can_pickup():
		apply_pickup()
		if audio_stream_player_3d.stream != null:
			audio_stream_player_3d.play()
		
func _on_ammo_collected() -> void:
	queue_free()
		
func can_pickup() -> bool:
	return true
	
func apply_pickup() -> void:
	pass
