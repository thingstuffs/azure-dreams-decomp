#include "common.h"
#include "town/scene.h"
#include "town/scene/map_scene_data.h"

extern s32 blit_nonzero_u16_rectangle(void *, void *);
/* Calls blit_nonzero_u16_rectangle with D_8001F2DC, D_8001F2F4 and returns its result. */
s32 blit_default_rectangle(void) { return blit_nonzero_u16_rectangle(D_8001F2DC, D_8001F2F4); }
