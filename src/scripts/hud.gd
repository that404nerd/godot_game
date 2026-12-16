extends Control

@export var is_debug: bool

@onready var player: Player = get_tree().get_first_node_in_group("player")

@onready var weapon_manager: WeaponManager = player.get_weapon_manager()
@onready var movementStateMachine: MovementStateMachine = player.get_movement_state_machine()
@onready var weaponStateMachine : WeaponStateMachine = player.get_weapon_state_machine()
@onready var weaponComponent : WeaponComponent = player.get_weapon_component()
@onready var healthComponent : HealthComponent = player.get_node("HealthComponent")

@onready var fps_label: Label = %FPSLabel
@onready var movement_state_name_label: Label = %PlayerStateNameLabel
@onready var weapon_state_name_label: Label = %WeaponStateNameLabel
@onready var weapon_name_label: Label = %WeaponNameLabel
@onready var current_ammo_label: Label = %CurrentAmmoLabel
@onready var reserve_ammo_label: Label = %ReserveAmmoLabel
@onready var health_label: Label = %HealthLabel
@onready var crosshair: TextureRect = $Crosshair

var current_ammo_text : int
var reserve_ammo_text : int
var current_weapon_text : StringName
var frames_per_second : StringName
var movement_state_name : StringName
var weapon_state_name : StringName
var player_health: int

var current_weapon_name: StringName

@export var crosshair_types: Dictionary[StringName, Dictionary] = {
	"pistol": {
		"resource": preload("res://assets/textures/ui_textures/crosshair.png"),
		"modulation_color": Color(1, 1, 1, 1)
	},
	"rifle": {
		"resource": preload("res://assets/textures/ui_textures/rifle_crosshair.png"),
		"modulation_color": Color(1, 1, 1, 1)
	},
	"shotgun": {
		"resource": preload("res://assets/textures/ui_textures/shotgun_crosshair.png"),
		"modulation_color": Color(0.49, 0.49, 0.49, 1.0)
	},
}

func _ready():
	# This is a problem if we have a main menu (for future ref)
	visible = true
	crosshair.texture = null
	
	EventBus.weapon_equip.connect(_on_weapon_equip)
	print_rich("[color=GREEN]HUD Initialized")
	
func _on_weapon_equip(weaponData: WeaponEventData):
	current_weapon_name = weaponData.get_currentWeaponName()
	print(current_weapon_name)
	
	crosshair.texture = crosshair_types[current_weapon_name.to_lower()]["resource"]
	crosshair.modulate = crosshair_types[current_weapon_name.to_lower()]["modulation_color"]

func _process(_delta: float):
	
	if is_debug:
		fps_label.visible = true
		movement_state_name_label.visible = true
		weapon_state_name_label.visible = true
		weapon_name_label.visible = true
		
		frames_per_second = str(Engine.get_frames_per_second())
		current_weapon_text = weapon_manager.get_current_weapon_name()
		movement_state_name = movementStateMachine.get_current_state_name()
		weapon_state_name = weaponStateMachine.get_current_state_name()
		
		fps_label.set_text("FPS: " + str(frames_per_second))
		weapon_name_label.set_text("Weapon: " + current_weapon_text)
		movement_state_name_label.set_text("Player State: " + movement_state_name)
		weapon_state_name_label.set_text("Weapon State: " + weapon_state_name)
	else:
		fps_label.visible = false
		movement_state_name_label.visible = false
		weapon_state_name_label.visible = false
		weapon_name_label.visible = false
	
	current_ammo_text = weapon_manager.get_current_weapon_ammo()
	reserve_ammo_text = weapon_manager.get_current_reserve_ammo()
	player_health = healthComponent.get_current_health()
	
	current_ammo_label.set_text(str(current_ammo_text))
	reserve_ammo_label.set_text(str(reserve_ammo_text))
	health_label.set_text(str(player_health))
