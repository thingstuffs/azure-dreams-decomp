#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/u_boat.h"
#include "shared/object_node.h"

/* Updates effect rotation and fading, then copies three source words to the output. */
void update_u_boat_aura_effect(UBoatAuraEffectBody *effect, void *output, void *render_arg)
{
    SpriteFrameState *render_data = render_arg;
    ActorRecord *owner_data;
    ObjectPosition *source_position;
    ObjectPosition *position = output;
    u16 header_value;
    u16 angle;
    u16 next_phase;
    u16 reset_ticks;
    s32 phase_index;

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
    {
        u16 ticks = effect->ticks;
        s16 duration = effect->duration;
        s32 intensity;

        ticks++;
        intensity = ((ticks << 16) >> 9) / duration;
        effect->ticks = ticks;
        render_data->color.c.r = intensity;
        render_data->color.c.g = intensity;
        render_data->color.c.b = intensity;
    }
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
        if (owner_data->unk_B0.parts.phase != 3) {
            break;
        }
        if (owner_data->unk_B0.parts.step != 2) {
            break;
        }
        effect->phase = 4;
        effect->duration = 20;
        effect->ticks = 20;
        break;

    case 2:
    {
        u16 ticks = effect->ticks;
        s16 duration = effect->duration;
        s32 intensity;

        ticks++;
        intensity = ((ticks << 16) >> 9) / duration;
        effect->ticks = ticks;
        render_data->color.c.r = intensity;
        render_data->color.c.g = intensity;
        render_data->color.c.b = intensity;
    }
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
    {
        u16 ticks = effect->ticks;
        s16 duration = effect->duration;
        s32 intensity;

        ticks--;
        intensity = ((ticks << 16) >> 9) / duration;
        effect->ticks = ticks;
        render_data->color.c.r = intensity;
        render_data->color.c.g = intensity;
        render_data->color.c.b = intensity;
    }
        if (effect->ticks > 0) {
            break;
        }
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;

    case 4:
    {
        u16 ticks = effect->ticks;
        s16 duration = effect->duration;
        s32 intensity;

        ticks--;
        intensity = ((ticks << 16) >> 9) / duration;
        effect->ticks = ticks;
        render_data->color.c.r = intensity;
        render_data->color.c.g = intensity;
        render_data->color.c.b = intensity;
    }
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
    {
        u16 ticks = effect->ticks;

        effect->ticks = ticks - 1;
        if ((ticks << 16) > 0) {
            break;
        }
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
