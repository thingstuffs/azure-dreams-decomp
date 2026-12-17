#ifndef TOWN_MENU_EFFECT_H
#define TOWN_MENU_EFFECT_H
#include "common.h"
#include "shared/sprite_source.h"
#include "sdk/libgpu_types.h"

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct TownObjectRecord;
void unregister_sprite_when_timer_expires(struct TownObjectRecord *object, s32 value);

extern RECT sprite_quad_overlay_texture_window;

extern SpriteSourceEntry checked_effect_object_sprite_sources[];

extern SpriteSourceEntry timed_scale_object_sprite_sources[];

extern SpriteSourceEntry town_resource_object_sprite_sources[];

extern void *fukidasi_sprite_sources[];
extern void (*fukidasi_callbacks[])(struct TownObjectRecord *);

#endif
