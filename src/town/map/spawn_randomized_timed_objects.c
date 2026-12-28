#include "script_symbols.h"
#include "engine/node/allocation.h"
#include "common.h"
#include "engine/node/registration.h"
#include "town/map/animation.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "engine/runtime.h"
#include "sdk/libc.h"
#include "town/map.h"
#include "script_symbols.h"




struct ObjectNodeHeader;

/* Spawn objects at randomized coordinates and mark completion when the countdown expires. */
void spawn_rain_streaks(TownMapSpawnState *spawner)
{
    s16 fixed_coord = 0;
    s32 coord_term;
    s32 random_value;
    s32 spawn_count;
    s32 count_bits;
    s32 random_coord;
    s32 base_coord;
    GameWork *town;
    void (*update)(TownMapFallingObject *);
    TownMapFallingObject *coords;
    ObjectNodeHeader *object;

    count_bits = spawner->rain_intensity;
    count_bits <<= 0x10;
    spawn_count = count_bits >> 0x11;
    town = &g_game_work;
    if (spawn_count >= 0) {
        update = update_falling_object;
        do {
            object = allocate_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                coords = NODE_BODY(object);
                object->update_callback = update;
                register_node(object, draw_depth_sorted_gradient_lines);
                random_value = rand();
                coord_term = town->view.camera_position.vx;
                random_coord = coord_term + random_value % 1024 - 512;
                coords->tail.vx = random_coord;
                coords->motion.fixed.x.w.i = random_coord;
                coord_term = rand()
                % spawner->span_y;
                base_coord = spawner->base_y;
                fixed_coord = -0x180;
                coords->tail.vz = fixed_coord;
                coords->motion.fixed.z.w.i = fixed_coord;
                count_bits = base_coord;
                count_bits += coord_term;
                coords->tail.vy = count_bits;
                coords->motion.fixed.y.w.i = count_bits;
            }
            spawn_count -= 1;
        } while (spawn_count >= 0);
    }
    switch (spawner->state) {
    case 0:
        if (test_resident_bit(F_tw_rain_del) == 0) {
            return;
        }
        spawner->state++;
        return;
    case 1:
        spawner->rain_intensity--;
        if ((s16)spawner->rain_intensity <= 0) {
            NODE_MARK_REMOVE(spawner);
        }

        return;
    default:
        return;
    }
}
