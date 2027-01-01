/* Use the camera heading to control flickering triangles and spawn one with random length, lifetime and offsets
 * every 15 ticks. */
#include "town/menu/view_effect_state_g00567.h"
#include "shared/object_node.h"
#include "engine/window.h"
#include "town/menu.h"
#include "town/menu_callbacks_api.h"
#include "town/menu/fading_triangle_effect.h"

/*
 * Derives effect angle and intensity from the camera heading, copies camera X/Y, and spawns a
 * randomized effect whenever the countdown is reset to 15.
 */
void spawn_flickering_triangles_from_view(FlickeringTriangleSpawner *spawner) {

    spawner->intensity_scale = (rcos(g_game_work.view.camera_rotation.parts.viewAngle) + ONE) / 2;
    spawner->base_x = -rcos(g_game_work.view.camera_rotation.parts.viewAngle) / 24;
    spawner->angle = ratan2(spawner->base_x, 160);
    spawner->camera_x = g_game_work.view.camera_position.vx;
    spawner->camera_y = g_game_work.view.camera_position.vy;

    if (--spawner->spawn_cooldown <= 0) {
        spawner->spawn_cooldown = 15;
        create_flickering_triangle(spawner);
    }
}

/* Creates a flickering triangle of random lifetime, width and offsets for the spawner; returns it, or 0. */
ObjectNodeHeader *create_flickering_triangle(FlickeringTriangleSpawner *spawner) {
    s32 offset_sample;
    s16 initial_count;
    FadingTriangleEffectBody *triangle;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object == NULL) {
        return NULL;
    }
    object->update_callback = draw_fading_flickering_triangle;
    triangle = NODE_BODY(object);
    initial_count = scale_random_by_limit(0xB4) + 0x3C;
    triangle->ticks_left = initial_count;
    triangle->fade_period = initial_count;
    triangle->triangle_length = (scale_random_by_limit(0x28) & 0xFFFF) + 0x80;
    triangle->spawner = spawner;
    offset_sample = scale_random_by_limit(0x40);
    triangle->center_offset = offset_sample + scale_random_by_limit(0x40) - 0x40;
    triangle->phase_x_offset = scale_random_by_limit(0x40);
    triangle->phase_y_offset = scale_random_by_limit(0x40);
    return object;
}
