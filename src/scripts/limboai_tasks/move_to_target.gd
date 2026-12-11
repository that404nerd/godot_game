extends BTAction

enum MOVE_TYPE { WALK, RUN }
@export_enum("Walk", "Run") var move_type: int
@export var should_rotate_towards_player: bool
@export var should_move_to_player: bool

var ai_character_comp: AICharacterComponent
var ai_manager: AIManager

func _setup() -> void:
	ai_character_comp = get_agent() as AICharacterComponent
	
func _enter() -> void:
	ai_manager = ai_character_comp.get_ai_manager()
	
func _tick(delta: float) -> Status:
	if move_type == MOVE_TYPE.WALK:
		return ai_manager._patrol(delta, should_rotate_towards_player, should_move_to_player)
	elif move_type == MOVE_TYPE.RUN:
		return ai_manager._chase(delta, should_rotate_towards_player, should_move_to_player)
	
	return FAILURE
