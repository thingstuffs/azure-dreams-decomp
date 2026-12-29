#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/manoeva/action_sprite_effect.h"
#include "slus.h"
#include "dungeon/monster/manoeva.h"

/* Keep the effect sprite on the position it follows, animate it and mark it for removal when the animation ends. */
void update_manoeva_attack_effect(ActionSpriteEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.w.i = body->linked_position->x.w.i;
    position->y.w.i = body->linked_position->y.w.i;
    position->z.w.i = body->linked_position->z.w.i;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}
