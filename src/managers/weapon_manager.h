#pragma once

#include <godot_cpp/godot.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>
#include <godot_cpp/classes/marker3d.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/curve.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters3d.hpp>
#include <godot_cpp/classes/random_number_generator.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/physics_direct_space_state3d.hpp>
#include <godot_cpp/classes/decal.hpp>
#include <godot_cpp/classes/area3d.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/classes/base_material3d.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/audio_stream_player3d.hpp>

#include "../dd3d_cpp_api.hpp"

#include "../globals.h"
#include "../states/weapon_states.h"
#include "../components/ammo_component.h"

class Player;
class Weapon;
class WeaponStateMachine;
class HitBoxComponent;
class PlayAnimComponent;
class HealthComponent;
class WeaponComponent;
class InputCommandSystem;
class CharacterComponent;
class MuzzleFlashComponent;
class WeaponWrapper;

using namespace godot;

struct WeaponEventData : public Object
{
  GDCLASS(WeaponEventData, Object);
protected:
  static void _bind_methods() {
    ClassDB::bind_method(D_METHOD("get_currentWeaponName"), &WeaponEventData::get_currentWeaponName);
  }

public:
  StringName get_currentWeaponName() { return weaponName; }

public:
  Ref<Weapon> currentWeapon;
  StringName weaponName;
  AudioStreamPlayer3D* audioStreamNode;
  Node* owner;
};

struct DamageData {
  float damageFromWeapon;
  HitBoxComponent* hitBoxComp;
};

class WeaponManager : public Node {

  GDCLASS(WeaponManager, Node);

public:
  void _init();
  void _update(double delta);
  void _physics_update(double delta);

  ~WeaponManager();

public:

  void _init_weapons();
  void _init_weapon_anim_connections();
  void _init_weapon_manager_data();
  void _change_fov();

  void _equip_weapon();
  void _unequip_weapon();
  
  void _manage_muzzle_timers(double delta);
  void _shoot_weapon_start();
  void _shoot_weapon(double delta);
  void _shoot_weapon_over();

  void _reload_weapon();
  void _weapon_switch();

  void _on_viewport_size_changed();
  void _on_weapon_anim_finished(const StringName& anim_name);
  void _on_weapon_anim_started(const StringName& anim_name);

  void _weapon_unequip_over();
  void _switch_weapon_data(int weaponIndex);
  void _update_weapon_data(Ref<Weapon> nextWeapon);
  
  void _calculate_ray_intersection();
  void _generate_decal();
  void _apply_damage();

public:

  bool IsShooting() { return m_WeaponStateCtx.IsShooting; }
  bool IsReloading() { return m_WeaponStateCtx.IsReloading; }

  bool current_weapon_has_auto_reload();

  WeaponStateContext& get_weapon_state_ctx() { return m_WeaponStateCtx; }
  float get_time_between_shots() { return m_TimeBetweenShots; }

  int get_current_weapon_ammo();
  int get_current_reserve_ammo();
  StringName get_current_weapon_name();

  Ref<Weapon> get_current_weapon() { return m_CurrentWeapon; }
  Ref<Curve> get_current_weapon_damage_curve() { return m_DamageCurve; };

  AmmoComponent* get_ammo_component() { return m_AmmoComp; };
  Node3D* get_weapon_armature_node();
  Skeleton3D* get_armature_skeleton() { return m_Skeleton3D; }

  WeaponWrapper* get_weapon_wrapper_inst() { return m_WeaponWrapperInst; }

  Vector<Node3D*> get_weapon_nodes() { return m_WeaponNodes; }

protected:
  static void _bind_methods();

private:
  Rect2 m_WindowRect {};
  WeaponStateContext m_WeaponStateCtx;
  Dictionary m_Result;

  LocalVector<DamageData> m_DamageList {};
  Array m_HitBodies {};
  
  Ref<StandardMaterial3D> m_StdMaterial { nullptr };
  Vector<Node3D*> m_WeaponNodes;
  
  Ref<Curve> m_DamageCurve { nullptr };
  Ref<Weapon> m_CurrentWeapon { nullptr };
  Ref<PackedScene> m_DecalScene { nullptr };
  Ref<RandomNumberGenerator> m_WeaponSpreadRNG { nullptr };
  Ref<PhysicsRayQueryParameters3D> m_Query { nullptr };
  
  PhysicsDirectSpaceState3D* m_SpaceState { nullptr };
  WeaponWrapper* m_WeaponWrapperInst { nullptr };
  
  Player* m_PlayerInst { nullptr };
  AmmoComponent* m_AmmoComp { nullptr };
  Marker3D* m_WeaponMuzzleMarker { nullptr };
  Node* m_BulletDecalInstNode { nullptr };
  Decal* m_BulletDecalNode { nullptr };
  MuzzleFlashComponent* m_MuzzleComp { nullptr };
  
  Skeleton3D* m_Skeleton3D { nullptr };

  WeaponEventData* m_WeaponEventData { nullptr };

private:
  float m_TimeBetweenShots { 0.0f };
  int m_WeaponIndex { 0 };

  float m_MuzzleLightTimeout { 0.0f };
  float m_HoldCounter { 0.0f }, m_HoldMaxTime { 0.0f };

  float m_DamageFromWeapon { 0.0f };

  Vector2i m_ScreenCenter {};
  Vector3 m_TargetRot {}, m_CurrentRot {};
  Vector3 m_RayStart {}, m_ForwardVector {}, m_RayEnd {};
  Vector3 m_HitPos {};

  const float MAX_SHOOT_STATE_TIME { 1.0f };

private:
  GD_DEFINE_PROPERTY(InputCommandSystem*, input_command_system, nullptr);
  GD_DEFINE_PROPERTY(WeaponStateMachine*, weapon_state_machine, nullptr);
  GD_DEFINE_PROPERTY(WeaponComponent*, weapon_component, nullptr);
  GD_DEFINE_PROPERTY(CharacterComponent*, character_component, nullptr);
  GD_DEFINE_PROPERTY(PlayAnimComponent*, play_anim_component, nullptr);
  GD_DEFINE_PROPERTY(HealthComponent*, health_component, nullptr);
  GD_DEFINE_PROPERTY(Node3D*, hold_point_node, nullptr);

  GD_DEFINE_PROPERTY(bool, weapons_init_required, false);
  GD_DEFINE_PROPERTY(bool, weapon_fov_override_required, false);
  GD_DEFINE_PROPERTY(bool, animations_from_weapon, false);
  GD_DEFINE_PROPERTY(bool, show_bullet_path, false);
  GD_DEFINE_PROPERTY(bool, infinite_ammo, false);
};