#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/actor/position.h"

extern void func_8004E994(); /* Unprototyped: shared empty hook receives varying ignored arguments. */

typedef struct S_800B0D34_4 {
    u8 pad_00[0x104];
    void * unk_104;
} S_800B0D34_4;   /* D_800E3D7C[0] in update_attached_effect_position */

/* Updates status colors and exit animation, releases finished objects, and copies their position. */
void update_attached_effect_position(ActorStatusPanel *object, ObjectPosition *position, SpriteFrameState *anim_state) {
    u16 frame_count;
    s32 base_phase;
    s16 phase;
    s32 reflected_phase;
    SpriteColor *color;
    ActorRecord *info;
    s32 mode;

    frame_count = object->frame_count;
    color = object->tint_list;
    info = object->actor;
    base_phase = frame_count & 0x1F;
    phase = base_phase;
    if (frame_count & 0x10) {
        reflected_phase = -base_phase & 0x1F;
        phase = reflected_phase;
        if (reflected_phase == 0) {
            phase = 0x10;
        }
    }

    color++;
    if ((s32)info->max_hp /
        (s32)((info->level >> 1) + 2) >=
        (s32)info->hp) {
        color->c.r = -0x80 - phase * 8;
        color->c.b = 0x10;
        color->c.g = 0x10;
    }

    color++;
    if (info->mp < 10) {
        color->c.r = -0x80 - phase * 8;
        color->c.b = 0x10;
        color->c.g = 0x10;
    }

    mode = object->mode;
    object->frame_count++;
    switch (mode) {
    case 0:
    {
        u16 anim_offset = anim_state->angle_y;
        if (anim_offset != 0) {
            anim_state->angle_y = anim_offset + 0x80;
        }
        if (((S_800B0D34_4 *)(((u8 *)dungeon_actor_ring_anchor)))->unk_104 !=
            object->actor) {
            object->mode++;
        }
        anim_state->frame_index = 0;
    }
        break;
    case 1:
    {
        s16 signed_offset = anim_state->angle_y;
        u16 anim_offset = anim_state->angle_y;
        if (signed_offset >= -0x3FF) {
            anim_state->angle_y = anim_offset - 0x100;
            anim_state->frame_index = 0;
        } else {
            func_8004E994(object->commands[3]);
            {
                s32 entry_index = 0;
                s32 *flags_base = (s32 *)0x80080000;
                do {
                    void *entry = object->text_buffers[entry_index];
                    if (entry != 0) {
                        NODE_HEADER(entry)->flags |= 0x8000;
                        flags_base[0x14A0 / 4] |= 0x8000;
                    }
                    entry_index++;
                } while (entry_index < 4);
            }
            NODE_HEADER(object)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
    }
        break;
    default:
        anim_state->frame_index = 0;
    }
    {
        ObjectPosition *source = NODE_HEADER(info)->position;
        s32 z_adjustment;
        u16 source_z;
        position->x.w.i = source->x.w.i;
        position->y.w.i = source->y.w.i;
        z_adjustment = entity_height_offsets[info->species] + 0x50;
        source_z = source->z.w.i;
        position->z.w.i = source_z - z_adjustment;
    }
}
