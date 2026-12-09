#pragma once

#include <godot_cpp/godot.hpp>

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/audio_stream_player3d.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>

#include "../globals.h"

struct WeaponEventData;
class MovementManager;
class Weapon;

using namespace godot;

class AudioManager : public Node
{
  GDCLASS(AudioManager, Node);
public:
  void _ready() override;

  void _process(double delta) override;

  void _on_weapon_equip(WeaponEventData* wepData);
  void _on_weapon_fired(WeaponEventData* wepData);
  void _on_weapon_reload_start(WeaponEventData* wepData, Skeleton3D* skeleton);
  void _on_weapon_unequip(WeaponEventData* wepData);

  void _play_footsteps_sound(double delta);

  void _exit_tree() override;
protected:
  static void _bind_methods();
private:
  GD_DEFINE_PROPERTY(AudioStreamPlayer3D*, footsteps_player, nullptr);
  GD_DEFINE_PROPERTY(MovementManager*, movement_manager, nullptr);

  AudioStreamPlayer3D* m_AudioStreamNode { nullptr };

  float m_LastBobPosX { 0.0f };
  int m_LastBobDirection { 0 };
};
