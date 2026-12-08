#pragma once

#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/typed_dictionary.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/marker3d.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>
#include <godot_cpp/classes/animation_player.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/audio_stream_player3d.hpp>

#include "../globals.h"

class MuzzleFlashComponent;
class HitBoxComponent;
class PlayAnimComponent;

using namespace godot;

enum class WeaponAudioKeys {
  NONE = -1, EQUIP, SHOOT, RELOAD, UNEQUIP
};

typedef TypedDictionary<StringName, NodePath> WeaponAudioList;

class WeaponWrapper : public Node3D {
  GDCLASS(WeaponWrapper, Node3D);

public:
  void _ready() override;
  AudioStreamPlayer3D* get_weapon_audio(WeaponAudioKeys weaponAudioKey);

protected:
  static void _bind_methods();

private:
  GD_DEFINE_PROPERTY(Array, mesh_instances, Array());
  GD_DEFINE_PROPERTY(WeaponAudioList, audio_players, WeaponAudioList());

  GD_DEFINE_PROPERTY(Node3D*, armature_node, nullptr);
  GD_DEFINE_PROPERTY(Marker3D*, muzzle_point_marker, nullptr);
  GD_DEFINE_PROPERTY(MuzzleFlashComponent*, muzzle_flash_component, nullptr);
  GD_DEFINE_PROPERTY(Skeleton3D*, armature_skeleton, nullptr);
  GD_DEFINE_PROPERTY(AnimationPlayer*, weapon_anim_player, nullptr);
  GD_DEFINE_PROPERTY(PlayAnimComponent*, play_anim_component, nullptr);

  // TODO: Use this to either show or hide the play_anim_component option
  GD_DEFINE_PROPERTY(bool, anim_component_required, true);
  GD_DEFINE_PROPERTY(bool, is_init, false);

private:
  std::unordered_map<WeaponAudioKeys, std::string> m_AudioMap;
};
