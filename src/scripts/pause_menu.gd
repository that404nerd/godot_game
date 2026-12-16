extends Control

func _ready():
	pass
	
func _resume():
	Input.set_mouse_mode(Input.MOUSE_MODE_CAPTURED)
	visible = false
	get_tree().paused = false
	
func _pause():
	Input.set_mouse_mode(Input.MOUSE_MODE_VISIBLE)
	visible = true
	get_tree().paused = true
	
func _input(event: InputEvent) -> void:
	if Input.is_action_just_pressed("pause_game") && !get_tree().paused:
		_pause()
		
	elif Input.is_action_just_pressed("pause_game") && get_tree().paused:
		_resume()


func _on_resume_button_pressed() -> void:
	_resume()

func _on_restart_button_pressed() -> void:
	get_tree().reload_current_scene()

func _on_quit_button_pressed() -> void:
	get_tree().quit()

func _on_escape_button_pressed() -> void:
	_resume()
