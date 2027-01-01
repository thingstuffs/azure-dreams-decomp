#include "common.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgte.h"
#include "dungeon/effect/motion.h"
#include "slus.h"

#include "dungeon/effect/sprite/high_particle_entries.h"

/* Turn the orbit angle each call; when the sprite's animation is done, restart it at the new point of the circle. */
void update_orbit_and_position(IndexedColorSpriteBody *orbit, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 angle;
    s32 next_angle;

    angle = orbit->orbit_angle;
    next_angle = angle + 0x40;
    orbit->orbit_angle = next_angle % ANGLE_FULL_TURN;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, &high_particle_sprite_entries, 0);
        position->x.w.i = orbit->center_x + (((rsin(orbit->orbit_angle) >> 4) * 0x1C) >> 8);
        position->y.w.i = orbit->center_y + (((rcos(orbit->orbit_angle) >> 4) * 0x1C) >> 8);
    }
}
