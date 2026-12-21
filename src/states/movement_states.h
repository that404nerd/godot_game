#pragma once

#include <godot_cpp/godot.hpp>
#include <godot_cpp/classes/property_tweener.hpp>

#include "state.h"

class InputCommandSystem;
class MovementManager;
class MovementStateMachine;
struct MoveCommand;
struct MovementStateData;
enum class MovementStates;

using namespace godot;

// This struct contains data that is persistent and depends on the state of the character
struct MovementStateCtx
{
  Vector3 CharacterSlideVector = Vector3(0.0f, 0.0f, 0.0f);
  Vector3 CharacterHeadPos = Vector3(0.0f, 0.0f, 0.0f);

  uint64_t LastFrameOnFloor = -INFINITY;

  float CharacterSprintSpeed = 0.0f;
  float CharacterOriginalCapsuleHeight = 0.0f;
  float CharacterCurrentCapsuleHeight = 0.0f;
  float FallThreshold = -2.0f;
  float SlideTimer = 0.0f;

  bool IsOnFloor = false;

  bool IsSprinting = false;
  bool IsWalking = false;
  bool IsCrouching = false;

  bool IsFalling = false;
  
  bool IsSlideStarted = false;
  bool IsSliding = false;
  bool IsSlideOver = false;

  bool DidPressJump = false;
  bool DidLandOnGround = false;
  bool IsJumpEnded = false;

  bool IsCrouchPressed = false;
  bool IsCrouchRayCastColliding = false;

  bool CanDash = true;
};

class BaseMovementState : public State {
public:
  BaseMovementState(MovementStates movementState, const MovementStateData& movementStateData);

protected:
  MovementStateMachine* m_MovementStateMachine { nullptr };
  MovementManager* m_MovementManager { nullptr };
  InputCommandSystem* m_InputCmdSystem { nullptr };

  const MoveCommand& m_MoveCmd;
  const MovementStateCtx& m_MovementStateCtx;
};

///////////////////////////// Movement States Declaration //////////////////////////////////
class IdleMovementState : public BaseMovementState {
public:
  IdleMovementState(const MovementStateData& movementStateMachine);

  void _enter() override;
  void _handle_input(const Ref<InputEvent>& event) override;
  void _physics_update(double delta) override;
  void _exit() override;
};

class WalkMovementState : public BaseMovementState {
public:
  WalkMovementState(const MovementStateData& movementStateMachine);

  void _enter() override;
  void _handle_input(const Ref<InputEvent>& event) override;
  void _physics_update(double delta) override;
  void _exit() override;
};

class SprintMovementState : public BaseMovementState {
public:
  SprintMovementState(const MovementStateData& movementStateMachine);

  void _enter() override;
  void _handle_input(const Ref<InputEvent>& event) override;
  void _physics_update(double delta) override;
  void _exit() override;
};

class JumpMovementState : public BaseMovementState {
public:
  JumpMovementState(const MovementStateData& movementStateMachine);

  void _enter() override;
  void _handle_input(const Ref<InputEvent>& event) override;
  void _physics_update(double delta) override;
  void _exit() override;

};

class FallMovementState : public BaseMovementState {
public:
  FallMovementState(const MovementStateData& movementStateMachine);

  void _enter() override;
  void _handle_input(const Ref<InputEvent>& event) override;
  void _physics_update(double delta) override;
  void _exit() override;

};

class CrouchMovementState : public BaseMovementState {
public:
  CrouchMovementState(const MovementStateData& movementStateMachine);

  void _enter() override;
  void _handle_input(const Ref<InputEvent>& event) override;
  void _physics_update(double delta) override;
  void _exit() override;

};

class SlideMovementState : public BaseMovementState {
public:
  SlideMovementState(const MovementStateData& movementStateMachine);

  void _enter() override;
  void _handle_input(const Ref<InputEvent>& event) override;
  void _physics_update(double delta) override;
  void _exit() override;

};

class DashMovementState : public BaseMovementState {
public:
  DashMovementState(const MovementStateData& movementStateMachine);

  void _enter() override;
  void _handle_input(const Ref<InputEvent>& event) override;
  void _physics_update(double delta) override;
  void _exit() override;
};