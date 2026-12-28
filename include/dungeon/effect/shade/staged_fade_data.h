#ifndef DUNGEON_EFFECT_SHADE_STAGED_FADE_DATA_H
#define DUNGEON_EFFECT_SHADE_STAGED_FADE_DATA_H

#include "common.h"

/* follow_brighten clears it with the counters below; no routine of these effects reads it. The rays of
 * create_radial_effect_from_source keep their first color at the same address of another module. */
extern u16 path_effect_active_count;

/* One two-byte counter: the shade producers increment it, the transition
 * consumer tests it for zero, clears it and advances it from a widened copy. */
extern s16 staged_fade_count;

/* Set to 1 by slot 0x6F: it releases the waiting path effects, which are removed after a short delay. */
extern s16 path_effect_release_flag;

#include "shared/sprite_part_command.h"
extern SpritePartCommand glow_texture_sprite_commands[];
#include "dungeon/effect/screen/menu.h"
extern DungeonParameters glow_texture_ellipse_parameters; /* the ellipse drawn into the glow texture */

#endif
