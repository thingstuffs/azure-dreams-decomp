#ifndef TOWN_MENU_EFFECT_H
#define TOWN_MENU_EFFECT_H
#include "common.h"
#include "sdk/libgpu_types.h"

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct TownObjectRecord;
void unregister_sprite_when_timer_expires(struct TownObjectRecord *object, s32 value);

extern RECT sprite_quad_overlay_texture_window;

#endif
