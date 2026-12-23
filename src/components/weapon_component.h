#pragma once

#include <godot_cpp/variant/typed_dictionary.hpp>

#include "../resources/weapon.h"

using namespace godot;

typedef TypedDictionary<Ref<Weapon>, Ref<PackedScene>> WeaponDict;

class WeaponComponent : public Node
{
  GDCLASS(WeaponComponent, Node);

public:

  void _init();

  void set_current_weapon_res(Ref<Weapon> newWeapon);

  Ref<Weapon> get_current_weapon_res();
  
  void set_next_weapon(Ref<Weapon> nextWeapon) { m_NextWeapon = nextWeapon; }
  Ref<Weapon> get_next_weapon() const { return m_NextWeapon; }

  void set_next_weapon_name(StringName nextWeaponName) { m_NextWeaponName = nextWeaponName; }
  StringName get_next_weapon_name() { return m_NextWeaponName; }

  Array get_weapon_res_list() { return weapon_resource_list.keys(); }
  Array get_weapon_scene_list() { return weapon_resource_list.values(); }

protected:
  static void _bind_methods();

private:
  GD_DEFINE_PROPERTY(WeaponDict, weapon_resource_list, WeaponDict());

  Array m_WeaponList { Array() };

  StringName m_NextWeaponName;
  Ref<Weapon> m_CurrentWeapon { nullptr };
  Ref<Weapon> m_NextWeapon { nullptr };
};
