#pragma once

#include <godot_cpp/classes/character_body3d.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>

#include "globals.h"
#include "components/character_component.h"

class HitBoxComponent;

using namespace godot;

class Player : public CharacterComponent {
  GDCLASS(Player, CharacterComponent);

protected:
  static void _bind_methods();

public:
  void _ready() override;
  void _unhandled_input(const Ref<InputEvent>& event) override;
  void _process(double delta) override;
  void _physics_process(double delta) override;


private:
  Vector2 m_InputDir {};
  InputCommandSystem* m_InputCmdSystem { nullptr };

  GD_DEFINE_PROPERTY(WeaponEffects*, weapon_effects_component, nullptr);
  GD_DEFINE_PROPERTY(Camera3D*, player_camera, nullptr);
  GD_DEFINE_PROPERTY(HitBoxComponent*, player_hitbox, nullptr);
  GD_DEFINE_PROPERTY(RayCast3D*, stairs_below_raycast, nullptr);
  GD_DEFINE_PROPERTY(RayCast3D*, stairs_ahead_raycast, nullptr);
};
