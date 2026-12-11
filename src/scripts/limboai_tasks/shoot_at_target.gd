extends BTAction

var ai_character_comp: AICharacterComponent
var ai_manager: AIManager

func _setup() -> void:
	ai_character_comp = get_agent() as AICharacterComponent
	
func _enter() -> void:
	ai_manager = ai_character_comp.get_ai_manager()
	
func _tick(delta: float) -> Status:
	return ai_manager._shoot(delta)
