#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"

#include "dungeon/effect/sprite_effect_count_data.h"

/* Copies a linked object's coordinates and color, or removes the effect when the linked object is
   marked for deletion. */
void update_owner_positioned_sprite(OwnerPositionedSpriteBody *body, ObjectPosition *fields_target, SpriteFrameState *field_c_target)
{
    ObjectNodeHeader *outer;
    ObjectPosition *inner;
    s32 flags1E;

    outer = body->owner;
    flags1E = outer->flags & NODE_REMOVE;
    sprite_effect_update_count++;
    if (flags1E != 0) {
        NODE_MARK_REMOVE(body);
        return;
    }
    field_c_target->color.word = outer->sprite->color.word;
    inner = body->owner->position;
    fields_target->x.w.i = inner->x.w.i;
    fields_target->y.w.i = inner->y.w.i;
    fields_target->z.w.i = inner->z.w.i;
}
