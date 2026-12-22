#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"







/* Copy stored values, run the update, and flag completion when the count reaches zero. */
void update_effect_countdown(AnchoredDirectionalObjectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 remaining;
    ObjectPosition *source;

    source = body->source_position;
    position->x.w.i = source->x.w.i;
    position->y.w.i = source->y.w.i;
    position->z.w.i = source->z.w.i;
    advance_sprite_animation_and_textures(sprite);
    body->remaining--;
    if ((s16)body->remaining <= 0) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
