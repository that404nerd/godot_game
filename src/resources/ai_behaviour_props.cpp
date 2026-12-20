#include "ai_behaviour_props.h"

void AIBehaviourProps::_bind_methods()
{
  GD_BIND_PROPERTY(AIBehaviourProps, enemyDesiredDistDuringChase, Variant::FLOAT);
  GD_BIND_PROPERTY(AIBehaviourProps, enemyDesiredDistDuringPatrol, Variant::FLOAT);
  GD_BIND_PROPERTY(AIBehaviourProps, enemyDistBetweenPlayer, Variant::FLOAT);
  GD_BIND_PROPERTY(AIBehaviourProps, distanceToTriggerCombatDuringIdle, Variant::FLOAT);
}