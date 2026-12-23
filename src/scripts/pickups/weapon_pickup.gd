class_name WeaponPickup extends BasePickup

@export_enum("Pistol", "Rifle", "Shotgun") var gun_name: String

var current_weapon: Weapon
var ammo_comp: AmmoComponent

func get_total_reserve() -> int:
	current_weapon = weapon_manager.get_current_weapon()
	var total_reserve_ammo = current_weapon.get_totalAmmoCount() - current_weapon.get_magAmmoCount()

	return total_reserve_ammo

func can_pickup() -> bool:
	ammo_comp = weapon_manager.get_ammo_component()
	var total_reserve_ammo = get_total_reserve()
	
	if (ammo_comp.get_current_reserve_ammo(current_weapon) < total_reserve_ammo) and (current_weapon.get_weaponName().to_lower() == gun_name.to_lower()):
		return true
		
	return false
	
func apply_pickup() -> void:
	var total_reserve_ammo = get_total_reserve()
	
	var reserve_ammo_to_add = (total_reserve_ammo - ammo_comp.get_current_reserve_ammo(current_weapon))
	ammo_comp.set_current_weapon_reserve_ammo(current_weapon, 
								ammo_comp.get_current_reserve_ammo(current_weapon) + reserve_ammo_to_add)
