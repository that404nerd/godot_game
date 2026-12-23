#include "weapon_component.h"

void WeaponComponent::_init()
{
  set_physics_process(false);
  set_process(false);
  print_line("Weapon Component Initialized");
}

void WeaponComponent::_bind_methods()
{
  GD_BIND_PROPERTY(WeaponComponent, weapon_resource_list, Variant::DICTIONARY); 

  ClassDB::bind_method(D_METHOD("get_current_weapon_res"), &WeaponComponent::get_current_weapon_res);
}

void WeaponComponent::set_current_weapon_res(Ref<Weapon> newWeapon) 
{ 
  m_CurrentWeapon = newWeapon; 
}

Ref<Weapon> WeaponComponent::get_current_weapon_res() 
{ 
  if(!m_CurrentWeapon.is_valid())
  {
    print_error("Get weapon: Current weapon is null!");
    return nullptr;
  }

  return m_CurrentWeapon;
}
