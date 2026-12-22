#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "engine/menu.h"
#include "slus/data.h"
#include "slus/display_commands.h"


/* Initializes a subrecord pair with shared data and the default color entry. */
void init_packet_pair_and_gradient(OutlinedGradientCommands *commands, const RECT *rect)
{
    init_paired_packet_records(commands->outline, rect);
    build_tinted_gradient_rect(&commands->fill.top.command, rect, &shared_primitive_color);
}
