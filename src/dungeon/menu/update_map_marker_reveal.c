#include "common.h"
#include "dungeon/menu.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/dungeon_floor.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "dungeon/system.h"

/* Interpolate target values after a delay, then reduce its counter to zero and update flags. */
void update_map_marker_reveal(MapMarkerRevealBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 ticks_left;
    u16 target_counter;
    s32 *global_state;
    s32 *status_flags;
    s32 prior_flags;
    s32 merged_flags;
    s32 cleared_flags;

    if (body->phase == 0) {
        body->ticks_left--;
        if ((s16)body->ticks_left <= 0) {
            register_node(NODE_HEADER(body), draw_linked_sprites);
            body->ticks_left = 8;
            body->phase++;
            play_sound_if_enabled(0x80F);
        }
    } else if (body->phase == 1) {
        sprite->color.c.r += (body->color.c.r - sprite->color.c.r) / (s16)body->ticks_left;
        sprite->color.c.g += (body->color.c.g - sprite->color.c.g) / (s16)body->ticks_left;
        sprite->color.c.b += (body->color.c.b - sprite->color.c.b) / (s16)body->ticks_left;
        body->ticks_left--;
        if ((s16)body->ticks_left <= 0) {
            sprite->color.word = body->color.word;
            body->ticks_left = 0x10;
            body->phase++;
            return;
        }
    } else {
        target_counter = sprite->scale_x;
        target_counter -= target_counter / (s16)body->ticks_left;
        sprite->scale_x = target_counter;
        sprite->scale_y = target_counter;
        body->ticks_left--;
        if ((s16)body->ticks_left <= 0) {
            global_state = &dungeon_floor_flags;
            prior_flags = *global_state;
            merged_flags = prior_flags | body->floor_flags;
            *global_state = merged_flags;
            *(u16 *)((u8 *)body - 2) |= 0x8000;
            status_flags = ((s32 *)(&object_flag_block));
            status_flags[0] |= 0x8000;
            if (body->mode == 0) {
                cleared_flags = merged_flags & 0xFFFBFFFF;
                *global_state = cleared_flags;
            }
        }
    }

}
