#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"

#include "dungeon/effect/sprite_effect_count_data.h"

/* Copies a linked object's coordinates and color, or removes the effect when the linked object is
   marked for deletion. */
void update_owner_positioned_sprite(OwnerPositionedSpriteBody *body, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    ObjectNodeHeader *owner;
    ObjectPosition *owner_position;
    s32 owner_removed;

    owner = body->owner;
    owner_removed = owner->flags & NODE_REMOVE;
    sprite_effect_update_count++;
    if (owner_removed != 0) {
        NODE_MARK_REMOVE(body);
        return;
    }
    sprite->color.word = owner->sprite->color.word;
    owner_position = body->owner->position;
    position->x.w.i = owner_position->x.w.i;
    position->y.w.i = owner_position->y.w.i;
    position->z.w.i = owner_position->z.w.i;
}
