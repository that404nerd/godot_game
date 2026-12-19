#pragma once

#include <godot_cpp/godot.hpp>
#include <godot_cpp/classes/physical_bone_simulator3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/gpu_particles3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>

#include "../globals.h"

using namespace godot;

class BloodSpawner : public Node {
  GDCLASS(BloodSpawner, Node);

public:
  void _ready() override;

  void _on_enemy_hit(float totalDamage, Node* hitSource, Node* hitTarget);

protected:
  static void _bind_methods();

private:
  GD_DEFINE_PROPERTY(PhysicalBoneSimulator3D*, ragdoll_simulator, nullptr);
  GD_DEFINE_PROPERTY(Ref<PackedScene>, blood_scene, nullptr);

  Node3D* m_HitTargetNode { nullptr };
};