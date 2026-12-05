#include "audio_manager.h"

#include "movement_manager.h"
#include "weapon_manager.h"
#include "../singletons/event_bus.h"

void AudioManager::_ready()
{
  EventBus::get_singleton()->connect("weapon_fired", Callable(this, "_on_weapon_fired"));
  EventBus::get_singleton()->connect("weapon_reload_start", Callable(this, "_on_weapon_reload_start"));
}

void AudioManager::_bind_methods()
{
  GD_BIND_CUSTOM_PROPERTY(AudioManager, AudioStreamPlayer3D, footsteps_player, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AudioManager, AudioStreamPlayer3D, pistol_shoot_player, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AudioManager, AudioStreamPlayer3D, pistol_reload_player, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(AudioManager, MovementManager, movement_manager, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);

  ClassDB::bind_method(D_METHOD("_on_weapon_fired", "currentWeapon", "owner"), &AudioManager::_on_weapon_fired);
  ClassDB::bind_method(D_METHOD("_on_weapon_reload_start", "currentWeapon", "skeleton", "owner"), &AudioManager::_on_weapon_reload_start);
}

void AudioManager::_on_weapon_reload_start(Ref<Weapon> currentWeapon, Skeleton3D* skeleton, Node *owner)
{
  if(!pistol_reload_player)
  {
    print_error("Reload sound invalid!");
    return;
  }

  pistol_reload_player->set_stream(currentWeapon->get_reload_audio_stream());
  pistol_reload_player->play();
}

void AudioManager::_on_weapon_fired(Ref<Weapon> currentWeapon, Node* owner)
{
  if(!pistol_shoot_player)
  {
    print_error("Shoot sound invalid!");
    return;
  }

  pistol_shoot_player->set_stream(currentWeapon->get_shoot_audio_stream());
  pistol_shoot_player->play();
}

void AudioManager::_play_footsteps_sound(double delta)
{
  if(!footsteps_player)
  {
    print_error("Footsteps player is invalid!");
    return;
  }

  const MovementStateCtx& movementStateCtx = movement_manager->get_movement_state_ctx();
  Vector2 bobVector = movement_manager->get_bob_vector();

  if((movementStateCtx.IsSprinting || movementStateCtx.IsCrouching || movementStateCtx.IsWalking))
  {
    float bob_pos_x = bobVector.x;
    int bob_direction = Math::sign(bob_pos_x - m_LastBobPosX);

    if(bob_direction != 0 && bob_direction != m_LastBobDirection && m_LastBobDirection != 0)
    {
      footsteps_player->play();
    }

    m_LastBobDirection = bob_direction;
    m_LastBobPosX = bob_pos_x;
  } else {
    m_LastBobDirection = 0;
    m_LastBobPosX = bobVector.x;
  }
}

void AudioManager::_process(double delta)
{
  _play_footsteps_sound(delta);
}
