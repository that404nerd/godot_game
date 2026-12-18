#include "camera_controller.h"
#include "../components/character_component.h"
#include "../managers/movement_manager.h"
#include "../systems/input_command_system.h"
#include "godot_cpp/core/math.hpp"

void CameraController::_ready()
{
  m_CharacterHead = character_component->get_character_head();

  m_OriginalFOV = character_camera->get_fov();
  m_BaseRot = get_rotation();
}

void CameraController::_unhandled_input(const Ref<InputEvent>& event)
{
  Ref<InputEventMouseMotion> mouse_event = event;
  if(event->is_class("InputEventMouseMotion")) {

    if(Input::get_singleton()->get_mouse_mode() == Input::MOUSE_MODE_CAPTURED)
    {
      character_component->rotate_y(-mouse_event->get_relative().x * character_component->get_mouse_sensitivity());
      character_camera->rotate_x(-mouse_event->get_relative().y * character_component->get_mouse_sensitivity());
      
      Vector3 camRot = character_camera->get_rotation();
      camRot.x = Math::clamp(camRot.x, Math::deg_to_rad(-89.0f), Math::deg_to_rad(89.0f));
      character_camera->set_rotation(Vector3(camRot.x, camRot.y, 0.0f));
    }
  }
}

void CameraController::_bind_methods() 
{
  GD_BIND_CUSTOM_PROPERTY(CameraController, MovementManager, movement_manager, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(CameraController, InputCommandSystem, input_command_system, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(CameraController, Camera3D, character_camera, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(CameraController, CharacterComponent, character_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);

  ADD_GROUP("Tilt Rot Settings", "");
  GD_BIND_PROPERTY(CameraController, side_tilt_transition_value, Variant::FLOAT);
  GD_BIND_PROPERTY(CameraController, slide_tilt_angle, Variant::FLOAT);
  GD_BIND_PROPERTY(CameraController, slide_tilt_transition_value, Variant::FLOAT);
  GD_BIND_PROPERTY(CameraController, slide_tilt_ang_freq, Variant::FLOAT);
  GD_BIND_PROPERTY(CameraController, slide_tilt_damping_ratio, Variant::FLOAT);

  ADD_GROUP("Headbob Settings", "");
  GD_BIND_PROPERTY(CameraController, headbob_transition_value, Variant::FLOAT);
}

void CameraController::_headbob_effect(double delta)
{
  Vector3 currentPos = m_CharacterHead->get_position();

  Vector2 bob_vector = movement_manager->get_bob_vector();

  m_HeadBobPos = Vector3(
    Utils::exp_decay(currentPos.x, bob_vector.x, headbob_transition_value, (float)delta),
    Utils::exp_decay(currentPos.y, bob_vector.y, headbob_transition_value, (float)delta), 
    0.0f
  );
}

void CameraController::_tilt_player(double delta)
{
  m_SideTiltRot = get_rotation();

  if(movement_manager->IsSprinting())
  {
    m_SideTiltRot.z = Utils::exp_decay(m_SideTiltRot.z, Math::deg_to_rad(side_tilt_angle) * -input_command_system->get_input_dir().x, side_tilt_transition_value, (float)delta);
  } else if(movement_manager->IsSliding())
  {
    m_SlideTiltRot.z = Math::deg_to_rad(slide_tilt_angle);

    m_DampedSpring.CalcDampedSpringMotionParams(delta, slide_tilt_ang_freq, slide_tilt_damping_ratio);
    m_DampedSpring.UpdateDampedSpringMotion(m_SlideTiltRot, m_SlideTiltRotVel, m_SlideTiltRot);
  } 

  m_SideTiltRot.z = Utils::exp_decay(m_SideTiltRot.z, 0.0f, (float)delta, side_tilt_transition_value);
  m_SlideTiltRot.z = Utils::exp_decay(m_SlideTiltRot.z, 0.0f, (float)delta, slide_tilt_transition_value);
}

void CameraController::_land_shake(double delta)
{
  // if(movement_manager->DidLandOnGround())
  // {
  //   m_LandShakePos += Vector3(0.0f, Math::deg_to_rad(10.0f), Math::deg_to_rad(10.0f));
  // }

  // m_DampedSpring.CalcDampedSpringMotionParams(delta, 35.0f, 0.7f);
  // m_DampedSpring.UpdateDampedSpringMotion(m_LandShakePos, m_LandShakeVel, Vector3(0.0f, 0.0f, 0.0f));
}

void CameraController::_physics_process(double delta) 
{
  _tilt_player(delta);
  _headbob_effect(delta);
  _land_shake(delta);
  
  m_FinalPos = m_BasePos + m_HeadBobPos + m_LandShakePos;
  m_FinalRot = m_BaseRot + m_SideTiltRot + m_SlideTiltRot;

  m_CharacterHead->set_position(m_FinalPos);

  set_rotation(m_FinalRot);
}