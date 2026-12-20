#include "ai_manager.h"

#include "../player.h"
#include "../resources/ai_behaviour_props.h"
#include "../components/physical_bone_hitbox.h"
#include "../components/hitbox_component.h"
#include "../systems/input_command_system.h"
#include "../components/health_component.h"
#include "../components/ammo_component.h"
#include "../components/ai/ai_character_component.h"
#include "../components/ai/vision_component.h"
#include "godot_cpp/core/print_string.hpp"
#include "weapon_manager.h"

// BUG: When climbing stairs and if stopped just before climbing completely, the AI gets stuck

void AIManager::_init()
{
  m_LowerBodyStateMachine = Object::cast_to<AnimationNodeStateMachinePlayback>(anim_tree->get("parameters/LowerBodyStateMachine/playback"));
  m_UpperBodyStateMachine = Object::cast_to<AnimationNodeStateMachinePlayback>(anim_tree->get("parameters/UpperBodyStateMachine/playback"));

  m_IsAlive = true;

  m_AmmoComp = ai_character_component->get_weapon_manager()->get_ammo_component();

  m_AIBehaviourProps = ai_character_component->get_ai_behaviour_props();
  m_BlackboardInst = ai_character_component->get_bt_player_inst()->get_blackboard();

  m_Target = Object::cast_to<Player>(get_tree()->get_first_node_in_group("player"));
  env_query3d->connect("query_finished", Callable(this, "_on_query_finished"));

  for(int i = 0; i < ragdoll_simulator->get_child_count(); i++)
  {
    PhysicalBoneHitbox* boneHitbox = Object::cast_to<PhysicalBoneHitbox>(ragdoll_simulator->get_children()[i]);
    HitBoxComponent* hitboxInst = boneHitbox->get_boneHitBox();
    hitboxInst->connect("hitbox_collided", Callable(this, "_on_ai_hit"));
  }

  if(ai_vision_component)
    ai_vision_component->_init();

  m_AmmoComp->connect("ammo_finished", Callable(this, "_on_ammo_finished"));
  nav_agent_3d->connect("velocity_computed", Callable(this, "_on_velocity_computed"));
  health_component->connect("death", Callable(this, "_on_health_finished"));

  m_BlackboardInst->set_var("NeedsToReload", false);
}

void AIManager::_bind_methods()
{
  ClassDB::bind_method(D_METHOD("_on_query_finished", "queryResult"), &AIManager::_on_query_finished);
  ClassDB::bind_method(D_METHOD("_idle", "delta"), &AIManager::_idle);
  ClassDB::bind_method(D_METHOD("_chase", "delta", "shouldRotate", "toPlayer"), &AIManager::_chase);
  ClassDB::bind_method(D_METHOD("_patrol", "delta", "shouldRotate", "toPlayer"), &AIManager::_patrol);
  ClassDB::bind_method(D_METHOD("_shoot", "delta"), &AIManager::_shoot);
  ClassDB::bind_method(D_METHOD("_stop_shoot"), &AIManager::_stop_shoot);
  ClassDB::bind_method(D_METHOD("_on_health_finished"), &AIManager::_on_health_finished);
  ClassDB::bind_method(D_METHOD("_death"), &AIManager::_death);
  ClassDB::bind_method(D_METHOD("_request_env_query"), &AIManager::_request_env_query);

  ClassDB::bind_method(D_METHOD("_on_ammo_finished", "isMagEmpty"), &AIManager::_on_ammo_finished);
  ClassDB::bind_method(D_METHOD("_on_velocity_computed", "safe_velocity"), &AIManager::_on_velocity_computed);
  ClassDB::bind_method(D_METHOD("_reload"), &AIManager::_reload);
  ClassDB::bind_method(D_METHOD("_on_ai_hit"), &AIManager::_on_ai_hit);

  GD_BIND_CUSTOM_PROPERTY(AIManager, AICharacterComponent, ai_character_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, InputCommandSystem, input_cmd_system, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, NavigationAgent3D, nav_agent_3d, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, EnvironmentQuery3D, env_query3d, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, AnimationTree, anim_tree, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, VisionComponent, ai_vision_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, PhysicalBoneSimulator3D, ragdoll_simulator, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, HealthComponent, health_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);

  ADD_GROUP("IK Nodes", "");
  GD_BIND_CUSTOM_PROPERTY(AIManager, CopyTransformModifier3D, rArmCopyModifier, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, CopyTransformModifier3D, rHandCopyModifier, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, CopyTransformModifier3D, spineCopyModifer, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);

  GD_BIND_CUSTOM_PROPERTY(AIManager, BoneAttachment3D, rHand_BoneAttachment, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, TwoBoneIK3D, lHandIK, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, CopyTransformModifier3D, lHandCopyModifier, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AIManager, CopyTransformModifier3D, lHandThumbCopyModifier, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
}

void AIManager::_on_velocity_computed(Vector3 safe_velocity)
{
  MoveCommand& move_cmd = input_cmd_system->get_move_command();
  Vector3 vel = ai_character_component->get_velocity();

  vel.x = safe_velocity.x;
  vel.z = safe_velocity.z;

  move_cmd.CharacterVelocity = vel;
}

void AIManager::_on_query_finished(QueryResult3D* queryResult)
{
  Vector3 best_pos = queryResult->get_highest_score_position();
  
  if(nav_agent_3d->is_navigation_finished())
  {
    m_TargetPos = best_pos;
  }
}

void AIManager::_update(double delta)
{
  if(!m_IsAlive)
    return;

  if(ai_vision_component)
    ai_vision_component->_update(delta);

  input_cmd_system->_clear_commands();
}

void AIManager::_physics_update(double delta)
{
  if(!m_IsAlive)
    return;

  MoveCommand& move_cmd = input_cmd_system->get_move_command();

  Vector3 target_pos = m_Target->get_global_position();
  Vector3 ai_pos = ai_character_component->get_global_position();
  
  if(ai_vision_component)
  {
    ai_vision_component->_physics_update(delta);
    m_BlackboardInst->set_var("CanSeePlayer", ai_vision_component->can_see_player());
  }

  m_NextPathPos = nav_agent_3d->get_next_path_position();
  m_BlackboardInst->set_var("NextNavigationPoint", m_NextPathPos);
  
  move_cmd.CharacterWishDir = (m_NextPathPos - ai_character_component->get_global_position()).normalized(),
  m_BlackboardInst->set_var("AIDirection", move_cmd.CharacterWishDir);

  m_BlackboardInst->set_var("ToPlayerDirection", target_pos - ai_pos);
  m_BlackboardInst->set_var("ToPlayerDistance", (target_pos - ai_pos).length());
  
  ai_character_component->set_wish_dir(move_cmd.CharacterWishDir);
  m_BlackboardInst->set_var("AIVelocity", move_cmd.CharacterVelocity);
  nav_agent_3d->set_velocity(move_cmd.CharacterVelocity);
}

void AIManager::_rotate_character(double delta)
{
  Vector3 direction = m_BlackboardInst->get_var("ToPlayerDirection");
  if(direction.length() > 0.01f)
  {
    Vector3 enemyForward = (ai_character_component->get_basis().get_column(2)).normalized();
    Vector3 toTarget = (m_Target->get_global_position() - ai_character_component->get_global_position()).normalized();

    enemyForward.y = 0.0f;
    toTarget.y = 0.0f;

    float angle = enemyForward.angle_to(toTarget);
    Vector3 toFace = enemyForward.cross(toTarget);

    if(toFace.y < 0.0f)
      angle = -angle;

    ai_character_component->rotate(Vector3(0.0f, 1.0f, 0.0f), angle);
  }
}

void AIManager::_enable_shootIK(bool enable)
{
  if(enable)
  {
    rArmCopyModifier->set("settings/0/amount", 1.0f);
    rHandCopyModifier->set("settings/0/amount", 1.0f);
    spineCopyModifer->set("settings/0/amount", 1.0f);
  } else {
    rArmCopyModifier->set("settings/0/amount", 0.0f);
    rHandCopyModifier->set("settings/0/amount", 0.0f);
    spineCopyModifer->set("settings/0/amount", 0.0f);
  }
}

void AIManager::_on_ai_hit(float damageTaken, Node *hitSrc, Node *hitTarget)
{
  if(hitSrc == m_Target)
  {
    m_BlackboardInst->set_var("WasEnemyHit", true);
  }
}

void AIManager::_on_ammo_finished(bool isMagEmpty)
{
  m_BlackboardInst->set_var("NeedsToReload", true);

  // This doesn't check the current ammo since the signal is triggered when the current ammo is 0 and isMagEmpty is checked for true/false right here
  m_BlackboardInst->set_var("IsAmmoEmpty", isMagEmpty);

}

void AIManager::_blend_sprint_state(double delta)
{
  Vector3 aiDir = m_BlackboardInst->get_var("AIDirection", Vector3(0.0f, 0.0f, 0.0f));
  Vector2 dir = Vector2(aiDir.x, aiDir.z).normalized();
  anim_tree->set("parameters/LowerBodyStateMachine/Run/blend_position", dir);
}

void AIManager::_blend_walk_state(double delta)
{
  Vector3 aiDir = m_BlackboardInst->get_var("AIDirection", Vector3(0.0f, 0.0f, 0.0f));
  Vector2 dir = Vector2(aiDir.x, aiDir.z).normalized();
  anim_tree->set("parameters/Patrol/blend_position", dir);
}

void AIManager::_idle(double delta)
{
  MoveCommand& move_cmd = input_cmd_system->get_move_command();

  move_cmd = {
    .IsOnFloor = ai_character_component->is_on_floor(),
    .WantsToIdle = true,
  };

  _enable_shootIK(false);
  m_LowerBodyStateMachine->travel("Idle");
  anim_tree->set("parameters/UpperBodyBlend/blend_amount", 0.0f);
}

void AIManager::_move_to_point(double delta, Vector3 pos, AIMoveStates aiMoveState)
{
  if(!m_Target)
  {
    print_error("Player not found!");
    return;
  }

  MoveCommand& move_cmd = input_cmd_system->get_move_command();

  switch(aiMoveState) {
    case AIMoveStates::WALK:
      move_cmd = {
        .IsOnFloor = ai_character_component->is_on_floor(),
        .WantsToWalk = true
      };
      _blend_walk_state(delta);
      m_LowerBodyStateMachine->travel("Walk");
      break;
    case AIMoveStates::SPRINT:
      move_cmd = {
        .IsOnFloor = ai_character_component->is_on_floor(),
        .WantsToWalk = true
      };
      _blend_sprint_state(delta);
      m_LowerBodyStateMachine->travel("Run");
      break;
    case AIMoveStates::CROUCH:
      move_cmd = {
        .IsOnFloor = ai_character_component->is_on_floor(),
        .WantsToWalk = true
      };
      break;
    default:
      print_error("AI Move State doesn't exist!");
      break;
  }

  m_BlackboardInst->set_var("AIMovePosition", pos);

  if(pos.is_zero_approx()) return;

  nav_agent_3d->set_target_position(pos);
}


BT::Status AIManager::_chase(double delta, bool shouldRotate, bool toPlayer)
{
  if(toPlayer)
  {
    nav_agent_3d->set_target_desired_distance(m_AIBehaviourProps->get_enemyDistBetweenPlayer());
    m_TargetPos = m_Target->get_global_position();
    _move_to_point(delta, m_TargetPos, AIMoveStates::SPRINT);
  }

  nav_agent_3d->set_target_desired_distance(m_AIBehaviourProps->get_enemyDesiredDistDuringChase());
  _move_to_point(delta, m_TargetPos, AIMoveStates::SPRINT);

  if(shouldRotate)
    _rotate_character(delta);

  if(nav_agent_3d->is_navigation_finished())
  {
    return BT::SUCCESS;
  }

  return BT::RUNNING;
}


BT::Status AIManager::_patrol(double delta, bool shouldRotate, bool toPlayer)
{
  if(toPlayer)
  {
    nav_agent_3d->set_target_desired_distance(m_AIBehaviourProps->get_enemyDistBetweenPlayer());
    m_TargetPos = m_Target->get_global_position();
    _move_to_point(delta, m_TargetPos, AIMoveStates::WALK);
  }

  nav_agent_3d->set_target_desired_distance(m_AIBehaviourProps->get_enemyDesiredDistDuringPatrol());
  _move_to_point(delta, m_TargetPos, AIMoveStates::WALK);

  if(shouldRotate)
    _rotate_character(delta);

  if(nav_agent_3d->is_navigation_finished())
  {
    return BT::SUCCESS;
  }

  return BT::RUNNING;
}

void AIManager::_request_env_query()
{
  if(nav_agent_3d->is_navigation_finished())
  {
    env_query3d->request_query();
  }
}

BT::Status AIManager::_shoot(double delta)
{
  WeaponCommand& weapon_cmd = input_cmd_system->get_weapon_command();
  ShootCommand& shoot_cmd = input_cmd_system->get_shoot_command();

  weapon_cmd = {};

  if(ai_vision_component->can_see_player() && m_Target)
  {
    _rotate_character(delta);
    _enable_shootIK(true);
    
    anim_tree->set("parameters/UpperBodyBlend/blend_amount", 1.0f);

    // FIXME: Should be hold trigger but it works for now
    shoot_cmd = {
      .WantsToPressTrigger = true
    };

    return BT::SUCCESS;
  }

  shoot_cmd = {};

  return BT::FAILURE;
}

void AIManager::_stop_shoot()
{
  WeaponCommand& weapon_cmd = input_cmd_system->get_weapon_command();
  ShootCommand& shoot_cmd = input_cmd_system->get_shoot_command();

  _enable_shootIK(false);

  weapon_cmd = {};
  shoot_cmd = {};
}

void AIManager::_reload()
{
  WeaponCommand& weapon_cmd = input_cmd_system->get_weapon_command();
  ShootCommand& shoot_cmd = input_cmd_system->get_shoot_command();

  shoot_cmd = {};
  weapon_cmd = {
    .WantsToReloadWeapon = true
  };
}

void AIManager::_on_health_finished()
{
  m_BlackboardInst->set_var("IsHealthZero", true);
  m_IsAlive = false;
}

void AIManager::_death()
{
  MoveCommand& move_cmd = input_cmd_system->get_move_command();
  WeaponCommand& weapon_cmd = input_cmd_system->get_weapon_command();
  ShootCommand& shoot_cmd = input_cmd_system->get_shoot_command();

  move_cmd = {
    .IsOnFloor = true,
  };
  shoot_cmd = {};
  weapon_cmd = {
    .WantsToReleaseShoot = true
  };

  lHandIK->set_active(false);
  lHandCopyModifier->set_active(false);
  lHandThumbCopyModifier->set_active(false);

  ai_character_component->get_default_collision_shape()->set_disabled(true);

  ragdoll_simulator->physical_bones_start_simulation();
}