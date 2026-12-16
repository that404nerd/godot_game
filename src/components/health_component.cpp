#include "health_component.h"

void HealthComponent::_ready()
{
  m_CurrentHealth = max_health;
}

void HealthComponent::_take_damage(float damage, Node* hitBody)
{
  if(m_CurrentHealth <= 0.0f || infinite_health)
    return;
  
  float actual_damage = Math::max(0.0f, damage);
  m_CurrentHealth = Math::max(0.0f, m_CurrentHealth - actual_damage);

  // print_line(hitBody->get_name(), " current health is: ", m_CurrentHealth);

  if(m_CurrentHealth <= 0.0f)
  {
    emit_signal("death");
  } else {
    emit_signal("health_changed", m_CurrentHealth, max_health);
  }
}

void HealthComponent::_bind_methods()
{
  GD_BIND_PROPERTY(HealthComponent, max_health, Variant::FLOAT);
  GD_BIND_PROPERTY(HealthComponent, infinite_health, Variant::BOOL);

  ClassDB::bind_method(D_METHOD("get_current_health"), &HealthComponent::get_current_health);

  ADD_SIGNAL(MethodInfo("health_changed", PropertyInfo(Variant::FLOAT, "currentHealth"), PropertyInfo(Variant::FLOAT, "maxHealth")));
  ADD_SIGNAL(MethodInfo("death"));
}
