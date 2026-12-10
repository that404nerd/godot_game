#include "weapon_states.h"

#include "../resources/weapon.h"
#include "../managers/weapon_manager.h"
#include "../systems/input_command_system.h"
#include "../components/ammo_component.h"

BaseWeaponState::BaseWeaponState(WeaponStates weaponState, const WeaponStateData& weaponStateData)
  : State(static_cast<int>(weaponState)), m_WeaponManager(weaponStateData.weaponManager), m_WeaponStateMachine(weaponStateData.weaponStateMachine),
    m_InputCmdSystem(m_WeaponManager->get_input_command_system()), m_WeaponStateContext(weaponStateData.weaponManager->get_weapon_state_ctx()), 
    m_WeaponCmd(m_InputCmdSystem->get_weapon_command()), m_ShootCmd(m_InputCmdSystem->get_shoot_command())
{
  if(!m_WeaponManager || !m_WeaponStateMachine)
  {
    print_error("[Weapon State]: Weapon Manager or Weapon State Machine is null");
    return;
  }

  if(!m_InputCmdSystem)
  {
    print_error("[Weapon State]: Input Command System is null");
    return;
  }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////// Weapon Idle State ///////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
WeaponIdleState::WeaponIdleState(const WeaponStateData& weaponStateData)
  : BaseWeaponState(WeaponStates::IDLE, weaponStateData)
{
}

void WeaponIdleState::_handle_input(const Ref<InputEvent>& event)
{
  
}

void WeaponIdleState::_enter()
{
}

void WeaponIdleState::_update(double delta)
{
  ShootCommand& shoot_cmd = m_InputCmdSystem->get_shoot_command();

  if(m_ShootCmd.WantsToPressTrigger)
    shoot_cmd.WantsToPressTrigger = true;
  else if(m_ShootCmd.WantsToHoldTrigger)
    shoot_cmd.WantsToHoldTrigger = true;

  if(m_ShootCmd.WantsToHoldTrigger || m_ShootCmd.WantsToPressTrigger)
  {
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::SHOOT));
  }
  
  if(m_WeaponCmd.WantsToReloadWeapon ||
    ((m_ShootCmd.WantsToPressTrigger && m_WeaponManager->current_weapon_has_auto_reload()) && 
    (m_WeaponManager->get_current_weapon_ammo() == 0 && m_WeaponManager->get_current_reserve_ammo() > 0)))
  {
    print_line(m_WeaponManager->get_owner()->get_name(), ": From Idle to Reload!");
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::RELOAD));
  }
}

void WeaponIdleState::_exit()
{
}

///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////// Weapon Equip State ///////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
WeaponEquipState::WeaponEquipState(const WeaponStateData& weaponStateData)
  : BaseWeaponState(WeaponStates::EQUIP, weaponStateData)
{
}


void WeaponEquipState::_enter()
{
  m_WeaponManager->_equip_weapon();
}

void WeaponEquipState::_update(double delta)
{
  if(m_WeaponStateContext.IsEquipOver)
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::IDLE));
}


void WeaponEquipState::_exit()
{
}

///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////// Weapon Shoot State ///////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
WeaponShootState::WeaponShootState(const WeaponStateData& weaponStateData)
  : BaseWeaponState(WeaponStates::SHOOT, weaponStateData)
{
}

void WeaponShootState::_enter()
{
  m_WeaponManager->_shoot_weapon_start();
}

void WeaponShootState::_handle_input(const Ref<InputEvent>& event)
{
  if(m_WeaponCmd.WantsToReloadWeapon)
  {
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::RELOAD));
  }
}

void WeaponShootState::_update(double delta)
{
  m_WeaponManager->_shoot_weapon(delta);

  if((m_ShootCmd.WantsToPressTrigger) &&
     (m_WeaponManager->get_current_weapon_ammo() == 0 && m_WeaponManager->current_weapon_has_auto_reload()))
  {
    print_line(m_WeaponManager->get_owner()->get_name(), ": From Shoot to Reload!");
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::RELOAD));
  }
  
  // Waits some time before it goes to idle
  if(m_WeaponStateContext.ShootTimeBeforeIdle <= 0.0f)
  {
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::IDLE));
  }
}

void WeaponShootState::_exit()
{
  m_WeaponManager->_shoot_weapon_over();
}

///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////// Weapon Reload State ///////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
WeaponReloadState::WeaponReloadState(const WeaponStateData& weaponStateData)
  : BaseWeaponState(WeaponStates::RELOAD, weaponStateData)
{
}

void WeaponReloadState::_enter()
{
  
}

void WeaponReloadState::_update(double delta)
{
  m_WeaponManager->_reload_weapon();

  // if(m_WeaponCmd.WantsToPressTrigger)
  // {
  //   m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::SHOOT));
  // }

  if(!m_WeaponStateContext.IsReloading)
  {
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::IDLE));
  }
}

void WeaponReloadState::_exit()
{

}

///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////// Weapon Unequip State ///////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
WeaponUnequipState::WeaponUnequipState(const WeaponStateData& weaponStateData)
  : BaseWeaponState(WeaponStates::UNEQUIP, weaponStateData)
{
}

void WeaponUnequipState::_enter()
{

  
}

void WeaponUnequipState::_update(double delta)
{
  // Don't bother switching to the next state if we the same weapon is equipped 
  if(!m_WeaponStateContext.CanUnequip)
  {
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::IDLE));
  }

  // Calls the unequip weapon function here.
  m_WeaponManager->_unequip_weapon();
}

void WeaponUnequipState::_exit()
{

}

///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////// Weapon Switch State ///////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
WeaponSwitchState::WeaponSwitchState(const WeaponStateData& weaponStateData)
  : BaseWeaponState(WeaponStates::WEAPON_SWITCH, weaponStateData)
{
}

void WeaponSwitchState::_enter()
{
  // After the current weapon is unequipped, we switch to the next weapon we want.
  m_WeaponManager->_weapon_switch();
}

void WeaponSwitchState::_update(double delta)
{
  if(m_WeaponStateContext.IsWeaponSwitched)
    m_WeaponStateMachine->_change_state(static_cast<int>(WeaponStates::EQUIP));
}

void WeaponSwitchState::_exit()
{

}