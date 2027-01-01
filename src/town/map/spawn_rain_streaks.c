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

/* Spawns rain each update; once F_tw_rain_del is set, it spawns less and less and then marks itself for removal. */
void spawn_rain_streaks(TownMapSpawnState *spawner) {
    s16 fixed_coord = 0;
    s32 camera_x_or_y_offset;
    s32 random_value;
    s32 spawn_index;
    s32 rain_or_streak_y;
    s32 random_coord;
    s32 base_coord;
    GameWork *town;
    void (*update)(TownMapFallingObject *);
    TownMapFallingObject *falling_object;
    ObjectNodeHeader *object;

    rain_or_streak_y = spawner->rain_intensity;
    rain_or_streak_y <<= 16;
    spawn_index = rain_or_streak_y >> 17;
    town = &g_game_work;
    if (spawn_index >= 0) {
        update = update_falling_object;
        do {
            object = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                falling_object = NODE_BODY(object);
                object->update_callback = update;
                register_node(object, draw_depth_sorted_gradient_lines);
                random_value = rand();
                camera_x_or_y_offset = town->view.camera_position.vx;
                random_coord = camera_x_or_y_offset + random_value % 1024 - 512;
                falling_object->tail.vx = random_coord;
                falling_object->motion.x.w.i = random_coord;
                camera_x_or_y_offset = rand() %
                                       spawner->span_y;
                base_coord = spawner->base_y;
                fixed_coord = -0x180;
                falling_object->tail.vz = fixed_coord;
                falling_object->motion.z.w.i = fixed_coord;
                rain_or_streak_y = base_coord;
                rain_or_streak_y += camera_x_or_y_offset;
                falling_object->tail.vy = rain_or_streak_y;
                falling_object->motion.y.w.i = rain_or_streak_y;
            }
            spawn_index -= 1;
        } while (spawn_index >= 0);
    }
    switch (spawner->state) {
    case TOWN_RAIN_STEADY:
        if (test_resident_bit(F_tw_rain_del) == 0) {
            return;
        }
        spawner->state++;
        return;
    case TOWN_RAIN_TAPER:
        spawner->rain_intensity--;
        if ((s16)spawner->rain_intensity <= 0) {
            NODE_MARK_REMOVE(spawner);
        }

        return;
    default:
        return;
    }
}
