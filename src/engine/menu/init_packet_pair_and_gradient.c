#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "engine/menu.h"
#include "slus/data.h"
#include "slus/display_commands.h"


/* Outline the rectangle with two lines and fill it with a gradient tinted by the shared color. */
void init_packet_pair_and_gradient(OutlinedGradientCommands *commands, const RECT *rect)
{
    init_paired_packet_records(commands->outline, rect);
    build_tinted_gradient_rect(commands->fill.slots, rect, &shared_primitive_color);
}
