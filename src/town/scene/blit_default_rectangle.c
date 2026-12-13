#include "common.h"

#include "town/scene.h"
#include "town/scene/map_scene_data.h"

/* Copy the default tile rectangle into the current grid. */
void blit_default_rectangle(void)
{
    blit_nonzero_u16_rectangle(D_8001F2DC, &D_8001F2F4);
}
