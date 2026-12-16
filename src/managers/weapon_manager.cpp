#include "weapon_manager.h"

#include "../player.h"
#include "../systems/input_command_system.h"
#include "../state_machines/weapon_state_machine.h"
#include "../components/ammo_component.h"
#include "../components/weapon_component.h"
#include "../components/hitbox_component.h"
#include "../components/play_anim_component.h"
#include "../components/physical_bone_hitbox.h"
#include "../components/health_component.h"
#include "../components/character_component.h"
#include "../components/muzzle_flash_component.h"
#include "../components/weapon_wrapper.h"
#include "../singletons/event_bus.h"

void WeaponManager::_init()
{
  set_physics_process(false);
  set_process(false);

  m_PlayerInst = Object::cast_to<Player>(get_tree()->get_first_node_in_group("player"));
  
  ERR_FAIL_COND_MSG(!input_command_system, "[Weapon Manager]: Input Command System is null");
  ERR_FAIL_COND_MSG(!weapon_state_machine, "[Weapon Manager]: Weapon State Machine is null");
  ERR_FAIL_COND_MSG(!weapon_component, "[Weapon Manager]: Weapon Component is null");

  Viewport* viewport = get_viewport();
  viewport->connect("size_changed", Callable(this, "_on_viewport_size_changed"));

  m_WindowRect = get_viewport()->get_visible_rect();
  m_ScreenCenter = m_WindowRect.get_size() / 2.0f;
  
  _init_weapons();
  _init_weapon_anim_connections();

  // Init the weapon wrapper instance nodes
  _init_weapon_manager_data();

  m_WeaponEventData = memnew(WeaponEventData);
  m_AmmoComp = memnew(AmmoComponent);
  add_child(m_AmmoComp);
  m_WeaponSpreadRNG.instantiate();

  m_AmmoComp->_init_data(weapon_component->get_weapon_res_list());

  print_line("Weapon Manager Initialized");
}

void WeaponManager::_on_viewport_size_changed()
{
  m_WindowRect = get_viewport()->get_visible_rect();
  m_ScreenCenter = m_WindowRect.get_size() / 2.0f;
}

Node3D* WeaponManager::get_weapon_armature_node() { return m_WeaponWrapperInst->get_armature_node(); }
int WeaponManager::get_current_weapon_ammo() { return m_AmmoComp->get_current_weapon_ammo(m_CurrentWeapon); }
int WeaponManager::get_current_reserve_ammo() { return m_AmmoComp->get_current_weapon_reserve_ammo(m_CurrentWeapon); }
StringName WeaponManager::get_current_weapon_name() { return m_CurrentWeapon->get_weaponName(); }

bool WeaponManager::current_weapon_has_auto_reload() {
  Ref<Weapon> currentWeapon = get_current_weapon();
  return currentWeapon->get_auto_reload();
}


void WeaponManager::_init_weapons()
{
  Node3D* weaponNode = nullptr;
  Array weaponResList = weapon_component->get_weapon_res_list();
  Array weaponSceneList = weapon_component->get_weapon_scene_list();

  ERR_FAIL_COND_MSG(weaponResList.size() == 0, "No weapons in the weapon component");

  if(weapons_init_required)
  {
    for(int i = 0; i < weaponResList.size(); i++)
    {
      weapon_component->set_current_weapon_res(weaponResList[i]);
      m_CurrentWeapon = weapon_component->get_current_weapon_res();
      
      Ref<PackedScene> packedScene = weaponSceneList[i];
      weaponNode = Object::cast_to<Node3D>(packedScene->instantiate());

      // Hide all the weapons since the first weapon's equip anim will set the visible to true anyways.
      weaponNode->set_visible(false);

      m_WeaponNodes.push_back(weaponNode);
      hold_point_node->add_child(weaponNode);
    }

  } else {
    Array weapons = hold_point_node->get_children();
    for(int i = 0; i < weapons.size(); i++)
    {
      m_WeaponNodes.push_back(Object::cast_to<Node3D>(weapons[i]));
    }
  }

}

void WeaponManager::_init_weapon_anim_connections()
{
  if(animations_from_weapon)
  {
    for(int i = 0; i < m_WeaponNodes.size(); i++)
    {
      m_WeaponWrapperInst = m_WeaponNodes[i]->get_node<WeaponWrapper>(NodePath("WeaponWrapper"));
      
      PlayAnimComponent* playAnimComp = m_WeaponWrapperInst->get_play_anim_component();

      playAnimComp->connect("anim_started", Callable(this, "_on_weapon_anim_started"));
      playAnimComp->connect("anim_finished", Callable(weapon_state_machine, "_on_animation_finished"));
      playAnimComp->connect("anim_finished", Callable(this, "_on_weapon_anim_finished"));
    }
  } else {
    play_anim_component->connect("anim_started", Callable(this, "_on_weapon_anim_started"));
    play_anim_component->connect("anim_finished", Callable(weapon_state_machine, "_on_animation_finished"));
    play_anim_component->connect("anim_finished", Callable(this, "_on_weapon_anim_finished"));
  }
}

void WeaponManager::_init_weapon_manager_data()
{
  m_WeaponWrapperInst = m_WeaponNodes[m_WeaponIndex]->get_node<WeaponWrapper>(NodePath("WeaponWrapper"));
  
  ERR_FAIL_COND_MSG(!m_WeaponWrapperInst, "[Weapon Manager]: Weapon Wrapper is null!");

  m_MuzzleComp = m_WeaponWrapperInst->get_muzzle_flash_component();
  m_WeaponMuzzleMarker = m_WeaponWrapperInst->get_muzzle_point_marker();
  m_Skeleton3D = m_WeaponWrapperInst->get_armature_skeleton();

  if(animations_from_weapon)
    play_anim_component = m_WeaponWrapperInst->get_play_anim_component();

  // Make sure to change the fov before performing the rest of the initializations only if required
  if(weapon_fov_override_required)
    _change_fov();

  weapon_component->set_current_weapon_res(weapon_component->get_weapon_res_list()[m_WeaponIndex]);

  // Set the current weapon first
  m_CurrentWeapon = weapon_component->get_current_weapon_res();

  m_DecalScene = m_CurrentWeapon->get_weaponDecalResource();
  m_DamageCurve = m_CurrentWeapon->get_damage_curve();
}

// Runs when you switch a weapon (Only once)
void WeaponManager::_update_weapon_data(Ref<Weapon> nextWeapon)
{
  m_WeaponWrapperInst = m_WeaponNodes[m_WeaponIndex]->get_node<WeaponWrapper>(NodePath("WeaponWrapper"));

  ERR_FAIL_COND_MSG(!m_WeaponWrapperInst, "[Weapon Manager]: Weapon Wrapper is null!");

  m_MuzzleComp = m_WeaponWrapperInst->get_muzzle_flash_component();
  m_WeaponMuzzleMarker = m_WeaponWrapperInst->get_muzzle_point_marker();

  m_Skeleton3D = m_WeaponWrapperInst->get_armature_skeleton();

  if(animations_from_weapon)
    play_anim_component = m_WeaponWrapperInst->get_play_anim_component();

  m_DecalScene = nextWeapon->get_weaponDecalResource();
  m_DamageCurve = nextWeapon->get_damage_curve();
}

void WeaponManager::_change_fov()
{
  Node3D* weapon_node = nullptr;
  WeaponWrapper* weapon_wrapper = nullptr;

  for(int weaponCount = 0; weaponCount < m_WeaponNodes.size(); weaponCount++)
  { 
    weapon_node = Object::cast_to<Node3D>(m_WeaponNodes[weaponCount]);
    weapon_wrapper = weapon_node->get_node<WeaponWrapper>(NodePath("WeaponWrapper"));

    weapon_component->set_current_weapon_res(weapon_component->get_weapon_res_list()[weaponCount]);
    m_CurrentWeapon = weapon_component->get_current_weapon_res();

    
    for(int meshes = 0; meshes < weapon_wrapper->get_mesh_instances().size(); meshes++)
    {
      NodePath meshNodePath = weapon_wrapper->get_mesh_instances()[meshes];
      MeshInstance3D* mesh = weapon_wrapper->get_node<MeshInstance3D>(meshNodePath);

      /*
        NOTE: This is for future me, just in case. 

        Godot basically has two ways of setting materials. Surface overrides materials and just material overrides. 
        By default every mesh has 1 empty surface override materials, this is for setting materials for 
        individual meshes and it depends on how the model is created.
        Then there's the Material Overrides, which is a single material that is applied to the entire mesh instead of individual parts/meshes.

      */
      if(mesh->get_surface_override_material_count() > 0)
      {
        /*
          If the mesh has surface override materials then loop through all the available ones.
        */
        for(int surfaceMatCount = 0; surfaceMatCount < mesh->get_surface_override_material_count(); surfaceMatCount++)
        {
          Ref<Material> material = mesh->get_active_material(surfaceMatCount);
         
          /*
            First we set the existing material to the mesh before we hold another reference to material (References basically).

            Also, just in case. If a material is shared between two meshes then setting the override will affect the material
            of the other mesh since both hold a reference to the same object.

            I have unique meshes so i didn't duplicate it before setting the m_StdMaterial 
            to the duplicated material and then setting the fov_override. 
          */
          mesh->set_surface_override_material(surfaceMatCount, material);
          m_StdMaterial = material;

          if(m_StdMaterial.is_valid()) {
            m_StdMaterial->set_flag(BaseMaterial3D::FLAG_DONT_RECEIVE_SHADOWS, true);
            m_StdMaterial->set_flag(BaseMaterial3D::FLAG_USE_Z_CLIP_SCALE, true);
            m_StdMaterial->set_z_clip_scale(m_CurrentWeapon->get_weaponZClipScale());
            m_StdMaterial->set_flag(BaseMaterial3D::FLAG_USE_FOV_OVERRIDE, true);
            m_StdMaterial->set_fov_override(m_CurrentWeapon->get_weaponFOV());
          }
        }
      }
      else {
        // Here, just get the one material override (p_surface is 0 for these types of meshes).
        Ref<Material> material = mesh->get_material_override();
        mesh->set_surface_override_material(0, material);
        
        m_StdMaterial = material;
        if(m_StdMaterial.is_valid())
        {
          m_StdMaterial->set_flag(BaseMaterial3D::FLAG_DONT_RECEIVE_SHADOWS, true);
          m_StdMaterial->set_flag(BaseMaterial3D::FLAG_USE_Z_CLIP_SCALE, true);
          m_StdMaterial->set_z_clip_scale(m_CurrentWeapon->get_weaponZClipScale());
          m_StdMaterial->set_flag(BaseMaterial3D::FLAG_USE_FOV_OVERRIDE, true);
          m_StdMaterial->set_fov_override(m_CurrentWeapon->get_weaponFOV());
        }
      }
    }
  }
}

void WeaponManager::_bind_methods()
{
  ClassDB::bind_method(D_METHOD("_on_weapon_anim_started", "anim_name"), &WeaponManager::_on_weapon_anim_started);
  ClassDB::bind_method(D_METHOD("_on_weapon_anim_finished", "anim_name"), &WeaponManager::_on_weapon_anim_finished);
  ClassDB::bind_method(D_METHOD("_on_viewport_size_changed"), &WeaponManager::_on_viewport_size_changed);
 
  GD_BIND_PROPERTY(WeaponManager, weapons_init_required, Variant::BOOL);
  GD_BIND_PROPERTY(WeaponManager, weapon_fov_override_required, Variant::BOOL);
  GD_BIND_PROPERTY(WeaponManager, animations_from_weapon, Variant::BOOL);
  GD_BIND_PROPERTY(WeaponManager, show_bullet_path, Variant::BOOL);
  GD_BIND_PROPERTY(WeaponManager, infinite_ammo, Variant::BOOL);

  ADD_GROUP("Manager Nodes", "");
  GD_BIND_CUSTOM_PROPERTY(WeaponManager, InputCommandSystem, input_command_system, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponManager, WeaponStateMachine, weapon_state_machine, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponManager, WeaponComponent, weapon_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponManager, CharacterComponent, character_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponManager, PlayAnimComponent, play_anim_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponManager, HealthComponent, health_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponManager, Node3D, hold_point_node, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);

  ClassDB::bind_method(D_METHOD("get_current_weapon_ammo"), &WeaponManager::get_current_weapon_ammo);
  ClassDB::bind_method(D_METHOD("get_current_reserve_ammo"), &WeaponManager::get_current_reserve_ammo);
  ClassDB::bind_method(D_METHOD("get_current_weapon_name"), &WeaponManager::get_current_weapon_name);
}

void WeaponManager::_update(double delta)
{
  input_command_system->build_shoot_command(delta);

  if(m_TimeBetweenShots >= 0.0f)
    m_TimeBetweenShots -= delta;

  _manage_muzzle_timers(delta); 

  m_CurrentWeapon = weapon_component->get_current_weapon_res();
  m_WeaponStateCtx.CurrentWeaponType = m_CurrentWeapon->get_weapon_type();

  m_MuzzleComp->set_global_transform(m_WeaponMuzzleMarker->get_global_transform());

  m_HoldMaxTime = m_CurrentWeapon->get_hold_max_time();
  input_command_system->set_max_hold_time(m_HoldMaxTime);

  input_command_system->_clear_commands();
}

void WeaponManager::_manage_muzzle_timers(double delta)
{
  if(m_MuzzleLightTimeout >= 0.0f)
    m_MuzzleLightTimeout -= delta;
 
  if(m_MuzzleLightTimeout <= 0.0f)
    m_MuzzleComp->_enable_light_status(false);
}

void WeaponManager::_physics_update(double delta)
{
  // Get space state in _process or some other function could cause errors because
  // for some reason it's not accessible unless it's in the _physics_update
  m_SpaceState = character_component->get_world_3d()->get_direct_space_state();
}

void WeaponManager::_calculate_ray_intersection()
{
  if(!m_DamageCurve.is_valid())
  {
    print_error(get_owner()->get_name(), ": Damage curve for weapon: ", m_CurrentWeapon, " is not valid!");
    return;
  }

  float max_weapon_spread = m_CurrentWeapon->get_max_spread();
  float min_weapon_spread = m_CurrentWeapon->get_min_spread();

  Vector3 weapon_spread = Vector3(m_WeaponSpreadRNG->randf_range(min_weapon_spread, max_weapon_spread),
                                  m_WeaponSpreadRNG->randf_range(min_weapon_spread, max_weapon_spread),
                                  m_WeaponSpreadRNG->randf_range(min_weapon_spread, max_weapon_spread));

  Camera3D* ray_start_node = nullptr;

  // The rays must project from the camera for the player so that it matches the crosshair
  if(get_owner() == m_PlayerInst)
  {
    ray_start_node = Object::cast_to<Camera3D>(m_PlayerInst->get_player_camera());
    m_RayStart = ray_start_node->project_ray_origin(m_ScreenCenter);
    m_RayEnd = m_RayStart + weapon_spread + ray_start_node->project_ray_normal(m_ScreenCenter) * m_DamageCurve->get_max_domain();
  } else {
    m_RayStart = m_WeaponMuzzleMarker->get_global_position();
    m_ForwardVector = (m_WeaponMuzzleMarker->get_global_basis().get_column(2)).normalized();
    m_RayEnd = m_RayStart + weapon_spread + m_ForwardVector * m_DamageCurve->get_max_domain();
  }

  Ref<PhysicsRayQueryParameters3D> hitQuery = PhysicsRayQueryParameters3D::create(m_RayStart, m_RayEnd);

  if(show_bullet_path)
    DebugDraw3D::draw_line(m_RayStart, m_RayEnd, Color(1.0f, 0.0f, 0.0f), 5.0f);

  if(!hitQuery.is_valid())
  {
    print_error("Hit Query is not valid!");
    return;
  }

  hitQuery->set_collide_with_bodies(true);

  // Make sure that the bullet can collide with everything except the the enemy layer (which includes the default capsule collision shape)
  hitQuery->set_collision_mask((1 << 0 | 1 << 1 | 1 << 3)); 

  m_Result = m_SpaceState->intersect_ray(hitQuery);
}

void WeaponManager::_generate_decal()
{
  CollisionObject3D* colliderBody = nullptr;
  Node3D* hitBody = nullptr;

  for(int i = 1; i <= m_CurrentWeapon->get_noOfProjectilesAtSameTime(); i++)
  {
    _calculate_ray_intersection();
    if(!m_Result.is_empty())
    {
      m_BulletDecalInstNode = m_DecalScene->instantiate();
      m_BulletDecalNode = Object::cast_to<Decal>(m_BulletDecalInstNode);
      
      if(m_Result["collider"])
      {
        colliderBody = Object::cast_to<CollisionObject3D>(m_Result["collider"]);
        hitBody = Object::cast_to<Node3D>(m_Result["collider"]);

        Vector3 decalPos = m_Result["position"];
        colliderBody->add_child(m_BulletDecalNode);
      }  
    }


    m_HitPos = Vector3(m_Result["position"]);
    if(hitBody && !hitBody->get_owner()->is_in_group("enemies"))
    {
      m_BulletDecalNode->set_global_position(m_HitPos);
      m_BulletDecalNode->look_at(m_BulletDecalNode->get_global_transform().origin + m_Result["normal"], Vector3(0.0f, 1.0f, 0.0f));
      m_BulletDecalNode->rotate_object_local(Vector3(1.0f, 0.0f, 0.0f), 90.0f);
    }

    // TODO: Right now this only cares about the enemy or player which is fine but later on we might want other rigid bodies like barrels or explosives to take damage as well!
    // TODO2: Also this is a string comparison, need to change that
    if(hitBody->get_class() == PhysicalBoneHitbox::get_class_static() || hitBody->get_class() == Player::get_class_static())
    {
      m_HitBodies.append(hitBody);
    }
  }

  // FIXME: Clean this up soon
  if(hitBody->get_owner()->is_in_group("enemies"))
  {
    Ref<PackedScene> bloodScene = ResourceLoader::get_singleton()->load("res://scenes/asset_scenes/blood.tscn");
    GPUParticles3D* bloodNode = Object::cast_to<GPUParticles3D>(bloodScene->instantiate());
    
    if(m_Result["collider"])
      colliderBody->add_child(bloodNode);
  
    bloodNode->set_emitting(true);
    bloodNode->set_global_position(m_HitPos);
  }

  // The hitBodies array allows us to only apply damage to the collided PhysicalBoneHitboxes instead of trying to apply damage to all the bodies that aren't just hitboxes
  for(int i = 0; i < m_HitBodies.size(); i++)
  {
    // The hit position
    Vector3 hitDirection = (m_HitPos - m_WeaponMuzzleMarker->get_global_position()).normalized();
    
    // DebugDraw3D::draw_sphere(hit_position, 0.05f);
    
    _apply_damage(Object::cast_to<Node3D>(m_HitBodies[i])); 
  }

  m_HitBodies.clear();
}

void WeaponManager::_apply_damage(Node3D* hitEntity)
{
  /*
    For the damage curve:

    Min domain - the origin's starting value on x-axis
    Max domain - the max value on the x-axis (Gun range)
    Min value - the origin's starting value on y-axis
    Max value - the max value on the y-axis (Actual damage applied by the gun)
  */

  HitBoxComponent* hitBoxComp = nullptr;
  float total_damage = 0.0f;

  // print_line("Applying damage: ", hitEntity->get_name());

  // This is the most cursed code I've written in this whole project. This needs a big change if I need environmental weapons (like say explosive tanks) but for now its fine
  // this checks if the hitEntity is a player since the player has a single collision capsule unlike the enemy which has one for each limb
  if(hitEntity == m_PlayerInst)
  {
    // print_line("Hit the player!");
    hitBoxComp = m_PlayerInst->get_player_hitbox();
    total_damage = m_DamageFromWeapon * hitBoxComp->get_damage_multiplier();

    m_RayEnd = hitEntity->get_global_position();

    m_DamageFromWeapon = m_DamageCurve->sample((m_RayEnd - m_WeaponMuzzleMarker->get_global_position()).length());
    // Send the hitEntity directly since it hits the player directly
    hitBoxComp->emit_signal("hitbox_collided", total_damage, get_owner(), hitEntity); 
  } else {
    // print_line("Hit entity class: ", hitEntity->get_class(), " ", PhysicalBoneHitbox::get_class_static());
    if(hitEntity->get_class() == PhysicalBoneHitbox::get_class_static())
    {
      // print_line("Hit the enemy bones!");
      PhysicalBoneHitbox* physicalHitbox = Object::cast_to<PhysicalBoneHitbox>(hitEntity);
      hitBoxComp = Object::cast_to<HitBoxComponent>(physicalHitbox->get_boneHitBox());

      m_RayEnd = hitEntity->get_global_position();
      m_DamageFromWeapon = m_DamageCurve->sample((m_RayEnd - m_WeaponMuzzleMarker->get_global_position()).length());

      // TODO: Instead of multiplying the damage from the weapon with a multiplier instead distribute the damage according to the hitbox info
      total_damage = m_DamageFromWeapon * hitBoxComp->get_damage_multiplier();

      // Send the owner since the hit entity is a bone and we need the owner i.e the enemy
      hitBoxComp->emit_signal("hitbox_collided", total_damage, get_owner(), hitEntity->get_owner()); 
    }
  }

}

void WeaponManager::_on_weapon_anim_started(const StringName& anim_name)
{

  if(anim_name == play_anim_component->get_anim_name(AnimTypes::WEAPON_SHOOT) && play_anim_component->has_valid_anim(AnimTypes::WEAPON_SHOOT))
  {
    m_MuzzleComp->_set_particles_status(true);
    m_MuzzleComp->_enable_light_status(true);
    m_MuzzleLightTimeout = m_MuzzleComp->get_particle_lifetime();

    if(!infinite_ammo)
      m_AmmoComp->consume_ammo(m_CurrentWeapon, 1);

    _generate_decal();

    m_WeaponEventData->currentWeapon = m_CurrentWeapon;
    m_WeaponEventData->weaponName = m_CurrentWeapon->get_weaponName();
    m_WeaponEventData->audioStreamNode = m_WeaponWrapperInst->get_weapon_audio(WeaponAudioKeys::SHOOT);
    m_WeaponEventData->owner = get_owner();

    EventBus::get_singleton()->emit_signal("weapon_fired", m_WeaponEventData);
  }

  if(anim_name == play_anim_component->get_anim_name(AnimTypes::WEAPON_EQUIP) && play_anim_component->has_valid_anim(AnimTypes::WEAPON_EQUIP))
  {
    m_WeaponStateCtx.IsEquipOver = false;

    m_WeaponEventData->currentWeapon = m_CurrentWeapon;
    m_WeaponEventData->weaponName = m_CurrentWeapon->get_weaponName();
    m_WeaponEventData->audioStreamNode = m_WeaponWrapperInst->get_weapon_audio(WeaponAudioKeys::EQUIP);
    m_WeaponEventData->owner = get_owner();

    // TODO: Make the equip anim also apply the shake to the camera
    EventBus::get_singleton()->emit_signal("weapon_equip", m_WeaponEventData);
  }

  if(anim_name == play_anim_component->get_anim_name(AnimTypes::WEAPON_RELOAD) && play_anim_component->has_valid_anim(AnimTypes::WEAPON_RELOAD))
  {
    m_WeaponEventData->currentWeapon = m_CurrentWeapon;
    m_WeaponEventData->weaponName = m_CurrentWeapon->get_weaponName();
    m_WeaponEventData->audioStreamNode = m_WeaponWrapperInst->get_weapon_audio(WeaponAudioKeys::RELOAD);
    m_WeaponEventData->owner = get_owner();

    EventBus::get_singleton()->emit_signal("weapon_reload_start", m_WeaponEventData, m_Skeleton3D);
  }
}

void WeaponManager::_on_weapon_anim_finished(const StringName& anim_name)
{
  // Make sure the reload state is over for any type of reload once the animation ends
  if(anim_name == play_anim_component->get_anim_name(AnimTypes::WEAPON_RELOAD) && play_anim_component->has_valid_anim(AnimTypes::WEAPON_RELOAD))
  {
    m_WeaponStateCtx.IsReloading = false;
  }

  if(anim_name == play_anim_component->get_anim_name(AnimTypes::WEAPON_EQUIP) && play_anim_component->has_valid_anim(AnimTypes::WEAPON_EQUIP))
  {
    m_WeaponStateCtx.IsEquipOver = true;
  }

  if(anim_name == play_anim_component->get_anim_name(AnimTypes::WEAPON_SHOOT) && play_anim_component->has_valid_anim(AnimTypes::WEAPON_SHOOT))
  {
    m_MuzzleComp->_set_particles_status(false);
  }

  ////////////////////////////////////////////////////////////////
  //////////////////// For incremental reloads ///////////////////
  ////////////////////////////////////////////////////////////////

  const int max_mag_capacity = m_CurrentWeapon->get_magAmmoCount(); // total capacity of the magazine (read only)

  int current_ammo = m_AmmoComp->get_current_weapon_ammo(m_CurrentWeapon); // ammo that's currently in the magazine
  int current_reserve_ammo = m_AmmoComp->get_current_weapon_reserve_ammo(m_CurrentWeapon); // reserve ammo
  int ammoNeeded = max_mag_capacity - current_ammo;
  int ammoToBeReloaded = Math::min(ammoNeeded, current_reserve_ammo);

  // make sure this only triggers for weapons with incremental reloads only!!!!!
  if(m_CurrentWeapon->get_is_incremental_reload())
  {
    if(anim_name == play_anim_component->get_anim_name(AnimTypes::WEAPON_RELOAD_START))
    {
      play_anim_component->execute_anim(AnimTypes::WEAPON_RELOAD);
    }

    if(anim_name == play_anim_component->get_anim_name(AnimTypes::WEAPON_RELOAD))
    {
      m_AmmoComp->set_current_weapon_ammo(m_CurrentWeapon, current_ammo + 1);
      m_AmmoComp->set_current_weapon_reserve_ammo(m_CurrentWeapon, current_reserve_ammo - 1);
      
      current_ammo = m_AmmoComp->get_current_weapon_ammo(m_CurrentWeapon); // ammo that's currently in the magazine
      current_reserve_ammo = m_AmmoComp->get_current_weapon_reserve_ammo(m_CurrentWeapon); // reserve ammo
      ammoNeeded = max_mag_capacity - current_ammo;
      ammoToBeReloaded = Math::min(ammoNeeded, current_reserve_ammo);


      if(ammoToBeReloaded == 0)
      {
        play_anim_component->execute_anim(AnimTypes::WEAPON_RELOAD_END);

        // Reset the time between shots to 0.0 to shoot again after a reload and then the shoot function handles the rest of the timer again
        m_TimeBetweenShots = 0.0f;

        m_WeaponStateCtx.IsReloading = false;
        m_WeaponStateCtx.IsReloadStarted = false;
      }
      
      if(ammoToBeReloaded > 0)
      {
        play_anim_component->execute_anim(AnimTypes::WEAPON_RELOAD);
      }
      
    }

  }
  

}

///////////////////////////////////////////////////////////////////////
/////////////////// Weapon State Implementation ///////////////////////
///////////////////////////////////////////////////////////////////////
void WeaponManager::_equip_weapon()
{
  play_anim_component->execute_anim(AnimTypes::WEAPON_EQUIP);
}

void WeaponManager::_unequip_weapon()
{
  // Make sure to set IsReloading to false so that if the player switches a weapon mid reload the transforms don't mess and make IsReloading to true indefinitely
  m_WeaponStateCtx.IsReloading = false;
  m_WeaponStateCtx.IsReloadStarted = false;

  // This function takes the weapon index from the input system and then inside assigns to the actual m_WeaponIdx used by the manager
  _switch_weapon_data(input_command_system->get_weapon_idx());

  if(weapon_component->get_next_weapon_name() != m_CurrentWeapon->get_weaponName())
  {
    // if(m_CurrentWeaponAnimPlayer->get_current_animation() != play_anim_component->get_anim_name(AnimTypes::WEAPON_UNEQUIP))
    {
      m_WeaponEventData->currentWeapon = m_CurrentWeapon;
      m_WeaponEventData->weaponName = m_CurrentWeapon->get_weaponName();
      m_WeaponEventData->audioStreamNode = m_WeaponWrapperInst->get_weapon_audio(WeaponAudioKeys::UNEQUIP);
      m_WeaponEventData->owner = get_owner();

      EventBus::get_singleton()->emit_signal("weapon_unequip", m_WeaponEventData);

      m_WeaponStateCtx.CanUnequip = true;

      // The unequip anim for the current weapon is played here.
      play_anim_component->execute_anim(AnimTypes::WEAPON_UNEQUIP);
    } 
  } else {
    m_WeaponStateCtx.CanUnequip = false;
  }
}

void WeaponManager::_shoot_weapon_start()
{
}

void WeaponManager::_shoot_weapon(double delta)
{
  // Don't even shoot, just switch to the idle state instead
  if(m_AmmoComp->is_ammo_empty(m_CurrentWeapon))
  {
    m_AmmoComp->emit_signal("ammo_finished", (m_AmmoComp->get_current_weapon_reserve_ammo(m_CurrentWeapon) == 0));
    m_WeaponStateCtx.ShootTimeBeforeIdle = 0.0f;
    return;
  }

  m_WeaponStateCtx.IsShooting = true;

  ShootCommand& shoot_cmd = input_command_system->get_shoot_command();

  // Start the timer (which gives a grace period before switching to idle state of the weapon) if it's less than or equal to 0.0f
  if(m_WeaponStateCtx.ShootTimeBeforeIdle >= 0.0f)
  {
    m_WeaponStateCtx.ShootTimeBeforeIdle -= delta;
  }

  /*
    Two states (for now), one for automatic handling (mouse hold) and the other for just manual handling (single click). 

    ShootTimeBeforeIdle should be self-explainatory and it resets every time you shoot the weapon to 1.0f.
    This function triggers if the weapon's time_between_shots (again should be self-explainatory) is 0.0f which is checked in weapon_states.

    The state goes to idle if ShootTimeBeforeIdle is 0.0f only. Checking for inputs could break semi-auto, full-auto weapons, so a timer is more solid.
    The Muzzle flash is handled by using a timeout variable which is set to every weapon's particle's lifetime. It's managed using a simple timer.
  */
  if(m_TimeBetweenShots <= 0.0f)
  {
    // Check whether the fire key is held or not (for automatic weapons)
    if(shoot_cmd.WantsToHoldTrigger &&
      (m_WeaponStateCtx.CurrentWeaponType == Weapon::WeaponType::AUTO || m_WeaponStateCtx.CurrentWeaponType == Weapon::WeaponType::BOTH))
    {
      m_TimeBetweenShots = m_CurrentWeapon->get_time_between_shots();
      play_anim_component->execute_anim(AnimTypes::WEAPON_SHOOT, true);
    }
      
    // Check whether we pressed the fire key (manual), we don't check for wants_to_shoot_weapon() because it's one frame-state and not a persistent state
    if(shoot_cmd.WantsToPressTrigger && 
      (m_WeaponStateCtx.CurrentWeaponType == Weapon::WeaponType::MANUAL || m_WeaponStateCtx.CurrentWeaponType == Weapon::WeaponType::BOTH))
    {
      m_TimeBetweenShots = m_CurrentWeapon->get_time_between_shots();
      play_anim_component->execute_anim(AnimTypes::WEAPON_SHOOT, true);
    }
      
    
    m_WeaponStateCtx.ShootTimeBeforeIdle = MAX_SHOOT_STATE_TIME;
  }
    

}

void WeaponManager::_shoot_weapon_over()
{
  m_WeaponStateCtx.IsShooting = false;
  m_HoldCounter = 0.0f;
  
  m_MuzzleComp->_enable_light_status(false);
}
  
void WeaponManager::_reload_weapon()
{
  int current_ammo = m_AmmoComp->get_current_weapon_ammo(m_CurrentWeapon); // ammo that's currently in the magazine
  int current_reserve_ammo = m_AmmoComp->get_current_weapon_reserve_ammo(m_CurrentWeapon); // reserve ammo
  int max_mag_capacity = m_CurrentWeapon->get_magAmmoCount(); // total capacity of the magazine (read only)
  
  const WeaponCommand& weapon_cmd = input_command_system->get_weapon_command();

  if(current_ammo >= max_mag_capacity || current_reserve_ammo == 0)
    return;

  int ammoNeeded = max_mag_capacity - current_ammo;
  int ammoToBeReloaded = Math::min(ammoNeeded, current_reserve_ammo);
  
  m_WeaponStateCtx.IsReloading = true;
  
  if(m_CurrentWeapon->get_is_incremental_reload())
  {
    // ADD: If we shoot mid-reload just cancel the entire reload
    if(!m_WeaponStateCtx.IsReloadStarted)
    {
      m_WeaponStateCtx.IsReloadStarted = true;
      play_anim_component->execute_anim(AnimTypes::WEAPON_RELOAD_START);
    }

  } else {
    play_anim_component->execute_anim(AnimTypes::WEAPON_RELOAD);

    // This will work for weapons that are not using incremental reloads
    // The ammo won't be set if you change the weapon before the mag is entered
    m_AmmoComp->set_current_weapon_ammo(m_CurrentWeapon, current_ammo + ammoToBeReloaded);
    m_AmmoComp->set_current_weapon_reserve_ammo(m_CurrentWeapon, current_reserve_ammo - ammoToBeReloaded);
  }
}

void WeaponManager::_weapon_unequip_over()
{
  weapon_component->set_current_weapon_res(weapon_component->get_next_weapon());

  Ref<Weapon> nextWeapon = weapon_component->get_current_weapon_res();

  EventBus::get_singleton()->emit_signal("weapon_switched", nextWeapon, nextWeapon->get_weaponName(), get_owner());
}


void WeaponManager::_weapon_switch()
{
  Array weapon_list = weapon_component->get_weapon_res_list();
  m_WeaponIndex = -1;
  for (int i = 0; i < weapon_list.size(); i++) {
    Ref<Weapon> weaponRes = weapon_list[i]; 

    if(!weaponRes.is_valid())
      continue;

    if (weaponRes->get_weaponName() == weapon_component->get_next_weapon_name()) {
      m_WeaponIndex = i;
      break;
    }
  }
  
  // If the weapon is valid
  if(m_WeaponIndex != -1)
  {
    Ref<Weapon> nextWeapon = weapon_list[m_WeaponIndex];
    weapon_component->set_current_weapon_res(nextWeapon);
    _update_weapon_data(nextWeapon);
    m_WeaponStateCtx.IsWeaponSwitched = true;
    m_TimeBetweenShots = 0.0f;
  } else {
    print_error("Can't switch weapon, weapon not found!");
  }
}


void WeaponManager::_switch_weapon_data(int weaponIndex)
{
  // We are still in the previous weapon and didn't switch to the next one yet
  Ref<Weapon> next_weapon = weapon_component->get_weapon_res_list()[weaponIndex];
  
  weapon_component->set_next_weapon(next_weapon);
  weapon_component->set_next_weapon_name(next_weapon->get_weaponName());
  m_WeaponIndex = weaponIndex;
}

WeaponManager::~WeaponManager()
{
  if(m_WeaponEventData)
  {
    memdelete(m_WeaponEventData);
    m_WeaponEventData = nullptr;
  }
}