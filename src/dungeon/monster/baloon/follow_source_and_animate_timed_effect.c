#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"

/* Keeps a timed effect on its source's position, animates it and removes it when its time is up. */
void follow_source_and_animate_timed_effect(AnchoredDirectionalObjectBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    ObjectPosition *source;

    source = body->source_position;
    position->x.w.i = source->x.w.i;
    position->y.w.i = source->y.w.i;
    position->z.w.i = source->z.w.i;
    advance_sprite_animation_and_textures(sprite);
    body->remaining--;
    if (body->remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
