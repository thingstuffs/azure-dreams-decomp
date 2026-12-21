#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/u_boat.h"
#include "shared/object_node.h"

/* Updates effect rotation and fading, then copies three source words to the output. */
void update_u_boat_aura_effect(UBoatAuraEffectBody *effect, ObjectPosition *position, SpriteFrameState *render_data)
{
    ActorRecord *owner_data;
    ObjectPosition *source_position;
    u16 header_value;
    u16 angle;
    u16 next_phase;
    u16 reset_ticks;
    s32 phase_index;
    u16 ticks_6;
    s16 duration_5;
    s32 intensity;
    u16 ticks_5;
    s16 duration_4;
    s32 intensity_4;
    u16 ticks_4;
    s16 duration_3;
    s32 intensity_3;
    u16 ticks_3;
    s16 duration_2;
    s32 intensity_2;
    u16 ticks_2;

    owner_data = effect->owner;
    source_position = effect->source;
    header_value = NODE_HEADER(owner_data)->sprite->depth_bias;

    angle = render_data->angle_z + 400;
    render_data->angle_z = angle;
    render_data->depth_bias = header_value;
    if (angle >= 4097) {
        render_data->angle_z = angle - 4096;
    }

    phase_index = effect->phase;
    switch (phase_index) {

    case 0:
        ticks_6 = effect->ticks;
        duration_5 = effect->duration;

        ticks_6++;
        intensity = ((ticks_6 << 16) >> 9) / duration_5;
        effect->ticks = ticks_6;
        render_data->color.c.r = intensity;
        render_data->color.c.g = intensity;
        render_data->color.c.b = intensity;
        if (effect->ticks < 5) {
            break;
        }
        next_phase = effect->phase;
        next_phase++;
        effect->phase = next_phase;
        break;

    case 1:
        if (owner_data->action_phase >= 4) {
            effect->ticks = 0;
            effect->duration = 20;
            effect->phase++;
        }
        if (owner_data->tail.scratch.u_boat.phase != 3) {
            break;
        }
        if (owner_data->tail.scratch.u_boat.step != 2) {
            break;
        }
        effect->phase = 4;
        effect->duration = 20;
        effect->ticks = 20;
        break;

    case 2:
        ticks_5 = effect->ticks;
        duration_4 = effect->duration;

        ticks_5++;
        intensity_4 = ((ticks_5 << 16) >> 9) / duration_4;
        effect->ticks = ticks_5;
        render_data->color.c.r = intensity_4;
        render_data->color.c.g = intensity_4;
        render_data->color.c.b = intensity_4;
        if (effect->ticks < effect->duration) {
            break;
        }
        next_phase = effect->phase;
        reset_ticks = 20;
        effect->duration = reset_ticks;
        effect->ticks = reset_ticks;
        next_phase++;
        effect->phase = next_phase;
        break;

    case 3:
        ticks_4 = effect->ticks;
        duration_3 = effect->duration;

        ticks_4--;
        intensity_3 = ((ticks_4 << 16) >> 9) / duration_3;
        effect->ticks = ticks_4;
        render_data->color.c.r = intensity_3;
        render_data->color.c.g = intensity_3;
        render_data->color.c.b = intensity_3;
        if (effect->ticks > 0) {
            break;
        }
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;

    case 4:
        ticks_3 = effect->ticks;
        duration_2 = effect->duration;

        ticks_3--;
        intensity_2 = ((ticks_3 << 16) >> 9) / duration_2;
        effect->ticks = ticks_3;
        render_data->color.c.r = intensity_2;
        render_data->color.c.g = intensity_2;
        render_data->color.c.b = intensity_2;
        if (effect->ticks > 0) {
            break;
        }
        next_phase = effect->phase;
        reset_ticks = 20;

        effect->ticks = reset_ticks;
        next_phase++;
        effect->phase = next_phase;
        break;

    case 5:
        ticks_2 = effect->ticks;

        effect->ticks = ticks_2 - 1;
        if ((ticks_2 << 16) > 0) {
            break;
        }
        effect->phase = 2;
        effect->ticks = 0;
        effect->duration = 20;

    default:
        break;
    }
    position->x.v = source_position->x.v;
    position->y.v = source_position->y.v;
    position->z.v = source_position->z.v;
}
