#include "common.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgte.h"
#include "dungeon/effect/motion.h"
#include "slus.h"

struct Dst;
struct Elem;

#include "dungeon/effect/sprite/high_particle_entries.h"


/* Turn the orbit angle each call; when the sprite's animation is done, restart it at the new point of the circle. */
void advance_orbit_and_position(IndexedColorSpriteBody *orbit, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 angle;
    s32 next_angle;
    s32 wrap_angle;

    angle = orbit->orbit_angle;
    next_angle = angle + 0x40;
    wrap_angle = next_angle;
    if (next_angle < 0) {
        wrap_angle = angle + 0x103F;
    }
    orbit->orbit_angle = next_angle - ((wrap_angle >> 0xC) << 0xC);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, &high_particle_sprite_entries, 0);
        position->x.w.i = orbit->center_x + (((rsin(orbit->orbit_angle) >> 4) * 0x1C) >> 8);
        position->y.w.i = orbit->center_y + (((rcos(orbit->orbit_angle) >> 4) * 0x1C) >> 8);
    }
}
