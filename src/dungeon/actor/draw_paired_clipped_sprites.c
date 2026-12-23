#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"

/* Processes both objects at adjacent coordinates with node values temporarily set to 0x808080. */
void draw_paired_clipped_sprites(ActorRecord *left_actor, ActorRecord *right_actor) {
    u16 coords[6];
    s32 x_offset;
    SpriteFrameState *sprite;
    s32 saved_value;
    void *object;
    SpriteFrameState **node_slot;
    s16 x;

    coords[1] = 0x100;
    coords[2] = 0x40;
    coords[3] = 0x80;
    coords[5] = 0x13C;
    x_offset = coords[2];
    do {
        x = x_offset + 0x340;
        coords[0] = x;
        x += (s16)coords[2] / 2;
        coords[4] = x;
        if (x_offset == 0) {
            node_slot = &NODE_HEADER(left_actor)->sprite;
        } else {
            node_slot = &NODE_HEADER(right_actor)->sprite;
        }
        sprite = *node_slot;
        saved_value = sprite->color.word;
        sprite->color.word = COLOR_NEUTRAL;
        object = right_actor;
        if (x_offset == 0) {
            object = left_actor;
        }
        draw_transformed_sprite_with_clip_rect(object, &coords[0], &coords[4], 1, 2);
        x_offset -= 0x40;
        sprite->color.word = saved_value;
    } while (x_offset >= 0);
}
