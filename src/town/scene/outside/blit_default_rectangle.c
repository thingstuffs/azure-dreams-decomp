#include "town/data.h"
#include "common.h"

#include "town/scene.h"
#include "town/scene/map_scene_data.h"

/* Copy the default tile rectangle into the current grid. */
void blit_default_rectangle(void)
{
    blit_nonzero_u16_rectangle(town_map_default_blit_cells, &town_map_default_blit_rect);
}
