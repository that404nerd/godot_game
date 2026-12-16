#pragma once

#include <godot_cpp/classes/animation_player.hpp>

#include "../globals.h"
#include "play_anim_component.h"

using namespace godot;

/*
  "For TypedArrays I had to specify the type when I binded the property in C++, maybe it's the same thing for TypedDictionaries"

  TypedArray<FixedCollider> colliders;

  ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "colliders", PROPERTY_HINT_ARRAY_TYPE, "FixedCollider"), "set_colliders", "get_colliders");
*/
typedef TypedDictionary<StringName, StringName> AnimList;

class PlayAnimFromPlayer : public PlayAnimComponent {
  GDCLASS(PlayAnimFromPlayer, PlayAnimComponent);

public:
  void _ready() override;
  void execute_anim(AnimTypes anim_type, bool playImmediately=false) override;

  void _on_anim_started(StringName animName) override;
  void _on_anim_finished(StringName animName) override;
  StringName get_anim_name(AnimTypes animType) override;

  bool has_valid_anim(AnimTypes animType) override { return true; }

protected:
  static void _bind_methods();

private:
  GD_DEFINE_PROPERTY(AnimationPlayer*, anim_player, nullptr);
  GD_DEFINE_PROPERTY(AnimList, anim_list, AnimList());
  GD_DEFINE_PROPERTY(bool, is_init, false);
};
