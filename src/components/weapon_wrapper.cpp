#include "weapon_wrapper.h"

#include "muzzle_flash_component.h"
#include "hitbox_component.h"
#include "play_anim_component.h"

void WeaponWrapper::_ready()
{
  m_AudioMap[WeaponAudioKeys::EQUIP] = "equip_audio"; 
  m_AudioMap[WeaponAudioKeys::SHOOT] = "shoot_audio"; 
  m_AudioMap[WeaponAudioKeys::RELOAD] = "reload_audio"; 
  m_AudioMap[WeaponAudioKeys::UNEQUIP] = "unequip_audio"; 

  if(Engine::get_singleton()->is_editor_hint() && !is_init)
  {
    audio_players.set(m_AudioMap.at(WeaponAudioKeys::EQUIP).c_str(), NodePath());
    audio_players.set(m_AudioMap.at(WeaponAudioKeys::SHOOT).c_str(), NodePath());
    audio_players.set(m_AudioMap.at(WeaponAudioKeys::RELOAD).c_str(), NodePath());
    audio_players.set(m_AudioMap.at(WeaponAudioKeys::UNEQUIP).c_str(), NodePath());
  }
  is_init = true;
}

AudioStreamPlayer3D* WeaponWrapper::get_weapon_audio(WeaponAudioKeys weaponAudioKey)
{
  std::string audioKey = m_AudioMap.at(weaponAudioKey);

  if(audio_players.has(audioKey.c_str()))
  {
    return get_node<AudioStreamPlayer3D>(audio_players.get(audioKey.c_str(), nullptr)); 
  }

  print_error("Audio Player doesn't exist!");
  return nullptr;
}

void WeaponWrapper::_bind_methods()
{
  GD_BIND_PROPERTY(WeaponWrapper, mesh_instances, Variant::ARRAY);
  GD_BIND_PROPERTY(WeaponWrapper, audio_players, Variant::DICTIONARY);
  GD_BIND_PROPERTY(WeaponWrapper, anim_component_required, Variant::BOOL);
  GD_BIND_PROPERTY(WeaponWrapper, is_init, Variant::BOOL);

  ADD_GROUP("Nodes", "");
  GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, Node3D, armature_node, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, Marker3D, muzzle_point_marker, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, MuzzleFlashComponent, muzzle_flash_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, Skeleton3D, armature_skeleton, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, AnimationPlayer, weapon_anim_player, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, PlayAnimComponent, play_anim_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
}