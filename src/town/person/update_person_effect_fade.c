#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/person/offset_effect_body.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "slus.h"
#include "town/person.h"


/* Update effect motion, fade its brightness, and mark it expired when its timer ends. */
void update_person_effect_fade(PersonOffsetEffectBody *body, ObjectPosition *motion, SpriteFrameState *sprite) {
    u16 ticks_left;
    u8 brightness;

    motion->velocity_z.v = (motion->velocity_z.v + (body->vertical_acceleration << 0xB));
    body->vertical_acceleration++;
    motion->x.v = (s32) (motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    advance_sprite_animation_and_textures(sprite);
    brightness = sprite->color.c.r;
    if (brightness != 0) {
        brightness -= 0x10;
        sprite->color.c.r = brightness;
        sprite->color.c.b = brightness;
        sprite->color.c.g = brightness;
    }
    body->ticks_left--;
    if ((s16)body->ticks_left <= 0) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
