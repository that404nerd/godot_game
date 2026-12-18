#include "ai_behaviour_props.h"

void AIBehaviourProps::_bind_methods()
{
  GD_BIND_PROPERTY(AIBehaviourProps, enemyDistBetweenPlayerDuringChase, Variant::FLOAT);
  GD_BIND_PROPERTY(AIBehaviourProps, enemyDistBetweenPlayerDuringPatrol, Variant::FLOAT);
  GD_BIND_PROPERTY(AIBehaviourProps, distanceToTriggerCombatDuringIdle, Variant::FLOAT);
}