#include "blood_spawner.h"
#include "physical_bone_hitbox.h"
#include "hitbox_component.h"

void BloodSpawner::_ready()
{
  for(int i = 0; i < ragdoll_simulator->get_child_count(); i++)
  {
    PhysicalBoneHitbox* boneHitbox = Object::cast_to<PhysicalBoneHitbox>(ragdoll_simulator->get_children()[i]);
    HitBoxComponent* hitboxInst = boneHitbox->get_boneHitBox();
    hitboxInst->connect("hitbox_collided", Callable(this, "_on_enemy_hit"));
  }
}

void BloodSpawner::_on_enemy_hit(float totalDamage, Node* hitSource, Node* hitTarget)
{
  GPUParticles3D* blood = Object::cast_to<GPUParticles3D>(blood_scene->instantiate());

  m_HitTargetNode = Object::cast_to<Node3D>(hitTarget);
  
  m_HitTargetNode->add_child(blood);

  blood->set_emitting(true);
  blood->set_global_position(m_HitTargetNode->get_global_position());
  blood->connect("finished", Callable(blood, "queue_free"));
}

void BloodSpawner::_bind_methods()
{
  ClassDB::bind_method(D_METHOD("_on_enemy_hit", "totalDamage", "hitSource", "hitTarget"), &BloodSpawner::_on_enemy_hit);

  GD_BIND_CUSTOM_PROPERTY(BloodSpawner, PhysicalBoneSimulator3D, ragdoll_simulator, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
  GD_BIND_CUSTOM_PROPERTY(BloodSpawner, PackedScene, blood_scene, Variant::OBJECT, PROPERTY_HINT_RESOURCE_TYPE);
}