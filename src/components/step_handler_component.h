#pragma once

#include <godot_cpp/godot.hpp>

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/classes/physics_test_motion_result3d.hpp>
#include <godot_cpp/classes/physics_test_motion_parameters3d.hpp>
#include <godot_cpp/classes/ray_cast3d.hpp>

class CharacterComponent;
class MovementManager;
enum class MovementStates;
struct MovementStateCtx;
struct MoveCommand;

using namespace godot;

struct StepHandlerData
{
  CharacterComponent* CharacterCompInst = nullptr;
  RayCast3D* StairsBelowRaycast = nullptr;
  RayCast3D* StairsAheadRaycast = nullptr;
  const MovementStateCtx& MovementCtx;
  const MoveCommand& MoveCmd;
};

class StepHandlerComponent
{
public:

  StepHandlerComponent(StepHandlerData stepHandlerData);

  bool is_surface_too_steep(Vector3 normal);
  bool _run_body_test_motion(Transform3D from, Vector3 motion, Ref<PhysicsTestMotionResult3D> result);

  // When going downstairs
  void _snap_down_to_stairs_check();

  // When going upstairs
  bool _snap_up_stairs_check(double delta);

private:
  StepHandlerData m_StepHandlerData;
  MovementManager* m_MovementManager;

  const float MAX_STEP_HEIGHT { 0.25f };
  bool _snapped_to_stairs_last_frame { false };
};