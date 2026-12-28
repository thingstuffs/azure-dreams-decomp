/* Updates effect state from shared view values and allocates objects with randomized state. */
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

    spawner->intensity_scale = (rcos(g_game_work.view.camera_rotation.parts.viewAngle) + 0x1000) / 2;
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
void *create_flickering_triangle(FlickeringTriangleSpawner *state_value)
{
    s32 offset_sample;
    s16 initial_count;
    FadingTriangleEffectBody *state;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object == 0) {
        return 0;
    }
    object->update_callback = draw_fading_flickering_triangle;
    state = NODE_BODY(object);
    initial_count = scale_random_by_limit(0xB4) + 0x3C;
    state->ticks_left = initial_count;
    state->fade_period = initial_count;
    state->triangle_length = (scale_random_by_limit(0x28) & 0xFFFF) + 0x80;
    state->parameters = state_value;
    offset_sample = scale_random_by_limit(0x40);
    state->center_offset = offset_sample + scale_random_by_limit(0x40) - 0x40;
    state->phase_x_offset = scale_random_by_limit(0x40);
    state->phase_y_offset = scale_random_by_limit(0x40);
    return object;
}
