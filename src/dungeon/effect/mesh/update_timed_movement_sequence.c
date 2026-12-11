#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"


extern void func_800257B8(void);

/* Advance the entity timers and dispatch its movement and state updates. */
void update_timed_movement_sequence(InterpolatedLineBody *entity)
{
    PlacedEffectSpellBody *spell;
    u16 timer;
    s32 state;

    spell = entity->spell;
    spell->line_activity++;
    timer = (u16)entity->elapsed_ticks;
    state = entity->phase;
    timer++;
    entity->elapsed_ticks = timer;
    switch (state) {
    case 0:
        func_800257B8();
        func_800257B8();
        primary_actor_record->facing = primary_actor_record->facing - 0x200;
        if ((s16)entity->elapsed_ticks < 8) {
            break;
        }
        {
            u16 next_state = entity->phase;
            entity->elapsed_ticks = 0;
            next_state++;
            entity->phase = next_state;
        }
        break;

    case 1:
        func_800257B8();
        func_800257B8();
        entity->origin.x.v += entity->step_x;
        entity->origin.y.v += entity->step_y;
        entity->origin.z.v += entity->step_z;
        if ((s16)entity->elapsed_ticks < 12) {
            break;
        }
        {
            u16 next_state = entity->phase;
            entity->elapsed_ticks = 0;
            next_state++;
            entity->phase = next_state;
        }
        break;

    case 2:
        func_800257B8();
        func_800257B8();
        if ((s16)entity->elapsed_ticks < 4) {
            break;
        }
        {
            u16 next_state = entity->phase;
            entity->elapsed_ticks = 0;
            next_state++;
            entity->phase = next_state;
        }
        break;

    case 3:
        if ((s16)entity->elapsed_ticks < 8) {
            break;
        }
            {
            u16 next_state = entity->phase;
            entity->elapsed_ticks = 0;
            next_state++;
            entity->phase = next_state;
        }
        break;

    case 4:
        NODE_HEADER(entity)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
}
