#include "weapon_wrapper.h"

#include "muzzle_flash_component.h"
#include "hitbox_component.h"
#include "play_anim_component.h"

void WeaponWrapper::_bind_methods()
{
    GD_BIND_PROPERTY(WeaponWrapper, mesh_instances, Variant::ARRAY);
    GD_BIND_PROPERTY(WeaponWrapper, anim_component_required, Variant::BOOL);

    ADD_GROUP("Nodes", "");
    GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, Node3D, armature_node, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
    GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, Marker3D, muzzle_point_marker, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
    GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, MuzzleFlashComponent, muzzle_flash_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
    GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, Skeleton3D, armature_skeleton, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
    GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, AnimationPlayer, weapon_anim_player, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
    GD_BIND_CUSTOM_PROPERTY(WeaponWrapper, PlayAnimComponent, play_anim_component, Variant::OBJECT, PROPERTY_HINT_NODE_TYPE);
}