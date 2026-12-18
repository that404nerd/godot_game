#pragma once

#include <godot_cpp/godot.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/physics_test_motion_parameters3d.hpp>
#include <godot_cpp/classes/physics_test_motion_result3d.hpp>
#include <godot_cpp/classes/ray_cast3d.hpp>
#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/classes/capsule_shape3d.hpp>
#include <godot_cpp/classes/audio_stream_player3d.hpp>

#include "../utils/damped_spring.h"
#include "../states/movement_states.h"
#include "../globals.h"

class CharacterComponent;
class InputCommandSystem;
class StepHandlerComponent;

class MovementStateMachine;
enum class MovementStates;

using namespace godot;

class MovementManager : public Node {
  GDCLASS(MovementManager, Node);

public:
  void _init();
  void _update(double delta);
  void _physics_update(double delta);

public:
  void _idle(double delta);

  void _apply_bob(double delta);

  void _walk_start();
  void _walk(double delta);
  void _walk_end();

  void _sprint_start();
  void _sprint(double delta);
  void _sprint_end();

  void _jump_start();
  void _jump();
  void _jump_end();

  void _fall_start();
  void _fall(double delta);
  void _fall_end();

  void _on_crouch_start();
  void _crouch(double delta);
  void _on_crouch_finished();

  // void _slide_crouch_effect(double delta);
  void _on_slide_start();
  void _slide(double delta);
  void _on_slide_finished();

  void _dash(double delta);

  ~MovementManager();

private:
  void _set_crouch_collider();
  void _set_default_collider();

protected:
  static void _bind_methods();

public:

  bool IsSlideStarted() { return m_MovementStateCtx.IsSlideStarted; }
  bool IsSliding() { return m_MovementStateCtx.IsSliding; }
  bool IsSlideOver() { return m_MovementStateCtx.IsSlideOver; }
  bool IsCrouching() { return m_MovementStateCtx.IsCrouching; }
  bool IsSprinting() { return m_MovementStateCtx.IsSprinting; }
  bool DidPressJump() { return m_MovementStateCtx.DidPressJump; }
  bool DidLandOnGround() { return m_MovementStateCtx.DidLandOnGround; }
  bool IsJumpEnded() { return m_MovementStateCtx.IsJumpEnded; }
  bool IsFalling() { return m_MovementStateCtx.IsFalling; }

  Vector2 get_bob_vector() { return m_BobVector; }
  MovementStateCtx& get_movement_state_ctx() { return m_MovementStateCtx; }
 
private:
  GD_DEFINE_PROPERTY(bool, should_use_step_handler, true);
  GD_DEFINE_PROPERTY(CharacterComponent*, character_component, nullptr);
  GD_DEFINE_PROPERTY(InputCommandSystem*, input_command_system, nullptr);

  GD_DEFINE_PROPERTY(float, sprint_headbob_amp, 0.04f);
  GD_DEFINE_PROPERTY(float, sprint_headbob_freq, 2.0f);
  GD_DEFINE_PROPERTY(float, headbob_transition_value, 2.0f);
  GD_DEFINE_PROPERTY(float, crouch_headbob_amp, 0.04f);
  GD_DEFINE_PROPERTY(float, crouch_headbob_freq, 2.0f);
private:
  RayCast3D *m_StairsBelowRaycast { nullptr }, *m_StairsAheadRayCast { nullptr };
  Ref<Tween> m_CrouchTween { nullptr };
  Node3D* m_CharacterHead { nullptr };

  CollisionShape3D* m_CharCollider { nullptr };
  Ref<CapsuleShape3D> m_CharColliderShape { nullptr };

  StepHandlerComponent* m_StepHandlerComponent { nullptr };

private:
  MovementStateCtx m_MovementStateCtx {};
  DampedSpring m_DampedSpring {};
  Vector3 m_CrouchTranslateVel {};


  float m_LastBobPosX { 0.0f };
  int m_LastBobDirection { 0 };

  float m_HeadbobTime { 0.0f };
  float m_FinalPos { 0.0f };

  Vector2 m_BobVector { Vector2(0.0f, 0.0f) };
  Vector3 m_DashDir { Vector3(0.0f, 0.0f, 0.0f) };
  Vector3 m_OriginalHeadPosition { Vector3(0.0f, 0.0f, 0.0f) };
};
