#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/object_node.h"
#include "town/person/position.h"
#include "shared/sprite_part_command.h"
#include "town/person/position_callbacks_api.h"

/* Computes an offset position and subtracts 0x20 from the output state. */
void place_at_owner_sprite_offset(GraySpriteUserBody *sprite_user, ObjectPosition *position, SpriteFrameState *sprite) {
    SpritePartCommand *source_part;
    s32 z_product;
    SpriteFrameState *owner_sprite;
    ObjectPosition *base_pos;
    ObjectNodeHeader *owner;

    owner = sprite_user->owner;
    base_pos = owner->position;
    owner_sprite = owner->sprite;
    position->y.v = base_pos->y.v;
    position->x.v = base_pos->x.v + (owner_sprite->scale_x * owner_sprite_offset_x_scale);
    /* BUG: when the owner sprite's source is null, retail reads offset_y (the
     * byte at +3 of SpritePartCommand) from address 3. Harmless on the console: the low 64 KB is mapped kernel
     * RAM, so the load does not fault. */
    source_part = owner_sprite->source;
    z_product = source_part->offset_y * owner_sprite->scale_y;
    position->z.v = base_pos->z.v + ((z_product / 4096) * owner_sprite_offset_z_scale);
    sprite->angle_z -= 0x20;
}
