#pragma once

#include <godot_cpp/godot.hpp>

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/audio_stream_player3d.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>

#include "../globals.h"

class MovementManager;
class Weapon;

using namespace godot;

class AudioManager : public Node
{
  GDCLASS(AudioManager, Node);
public:
  void _ready() override;

  void _process(double delta) override;

  void _on_weapon_reload_start(Ref<Weapon> currentWeapon, Skeleton3D* skeleton, Node* owner);
  void _on_weapon_fired(Ref<Weapon> currentWeapon, Node* owner);
  void _play_footsteps_sound(double delta);
protected:
  static void _bind_methods();
private:
  GD_DEFINE_PROPERTY(AudioStreamPlayer3D*, footsteps_player, nullptr);
  GD_DEFINE_PROPERTY(AudioStreamPlayer3D*, pistol_shoot_player, nullptr);
  GD_DEFINE_PROPERTY(AudioStreamPlayer3D*, pistol_reload_player, nullptr);
  GD_DEFINE_PROPERTY(MovementManager*, movement_manager, nullptr);

  float m_LastBobPosX { 0.0f };
  int m_LastBobDirection { 0 };
};
