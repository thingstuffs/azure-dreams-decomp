#include "common.h"
#include "dungeon/menu.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/dungeon_floor.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "dungeon/system.h"
#include "dungeon/level/floor_flags.h"

/* object_flag_block's first word, declared as a scalar: the struct member lets the stores change order. */

/* After a delay shows the map marker, blends it to its color and shrinks it away, then applies its floor flags and
 * removes it. */
void update_map_marker_reveal(MapMarkerRevealBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 target_counter;
    u16 *node_flags;
    s32 merged_flags;

    if (body->phase == 0) {
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            register_node(NODE_HEADER(body), draw_linked_sprites);
            body->ticks_left = 8;
            body->phase++;
            play_sound_if_enabled(0x80F);
        }
    } else if (body->phase == 1) {
        sprite->color.c.r += (body->color.c.r - sprite->color.c.r) / body->ticks_left;
        sprite->color.c.g += (body->color.c.g - sprite->color.c.g) / body->ticks_left;
        sprite->color.c.b += (body->color.c.b - sprite->color.c.b) / body->ticks_left;
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            sprite->color.word = body->color.word;
            body->ticks_left = 0x10;
            body->phase++;
            return;
        }
    } else {
        target_counter = sprite->scale_x;
        target_counter -= target_counter / body->ticks_left;
        sprite->scale_x = target_counter;
        sprite->scale_y = target_counter;
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            merged_flags = dungeon_floor_flags | body->floor_flags;
            dungeon_floor_flags = merged_flags;
            node_flags = &NODE_HEADER(body)->flags;
            *node_flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            if (body->marker_index == 0) {
                dungeon_floor_flags = merged_flags & ~FLOOR_CAMERA_LOCKED;
            }
        }
    }

}
