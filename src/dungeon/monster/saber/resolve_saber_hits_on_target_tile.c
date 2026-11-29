#include "slus.h"
#include "common.h"
#include "dungeon/monster/saber.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/effect.h"
#include "dungeon/system.h"

typedef struct S_801745BC_0_pre {
    void * unk_00;
    void * unk_04;
    u8 pad_08[0x10];
} S_801745BC_0_pre;   /* the 0x18 bytes before head in resolve_saber_hits_on_target_tile, addressed as head[-1] */

typedef struct S_801745BC_0 {
    u8 pad_00[0x5C];
    void * unk_5C;
} S_801745BC_0;   /* head in resolve_saber_hits_on_target_tile */

typedef struct S_801745BC_1_pre {
    void * unk_00;
    void * unk_04;
    u8 pad_08[0x10];
} S_801745BC_1_pre;   /* the 0x18 bytes before node in resolve_saber_hits_on_target_tile, addressed as node[-1] */

typedef struct S_801745BC_1 {
    u8 pad_00[0x13];
    u8 unk_13;
    u8 pad_14[0x14];
    s8 unk_28;
    u8 pad_29[0x33];
    void * unk_5C;
    u8 pad_60[0x4];
    s16 unk_64;
} S_801745BC_1;   /* node in resolve_saber_hits_on_target_tile */



typedef struct S_801745BC_4 {
    u8 pad_00[0x14];
    s16 unk_14;
    u8 pad_16[0x14];
    u16 unk_2A;
} S_801745BC_4;   /* owner in resolve_saber_hits_on_target_tile */

   /* position in resolve_saber_hits_on_target_tile */





/* Process nodes at the target tile and height, triggering type-specific effects. */
void resolve_saber_hits_on_target_tile(void *node, s32 target_x, s32 target_y, s32 target_height)
{
    SaberTileOffsets offsets = saber_direction_tile_offsets;
    void *head = node;
    register S_801745BC_4 *owner = head;
    s32 match_x = target_x;
    s32 match_y;
    register void *owner_data = ((S_801745BC_0_pre *)head)[-1].unk_04;
    void *next_link = ((S_801745BC_0 *)head)->unk_5C;
    ObjectPosition *position = ((S_801745BC_0_pre *)head)[-1].unk_00;
    u16 height_arg = target_height;
    s32 center_height;
    s32 low_height;

    node = (u8 *)next_link + 0x20;
    match_y = target_y;

    if (node != head) {
        center_height = (s32)(height_arg << 16) >> 16;
        low_height = center_height - 0x40;
        do {
            SpriteFrameState *node_data = ((S_801745BC_1_pre *)node)[-1].unk_04;
            ObjectPosition *node_position = ((S_801745BC_1_pre *)node)[-1].unk_00;
            s32 height;

            if ((node_data->tile_x == (match_x & 0xFFFF)) &&
                (node_data->tile_y == (match_y & 0xFFFF))) {
                height = node_position->z.w.i;
                if (((center_height + 0x40) >= height) && (low_height < height)) {
                    S_801745BC_1 *current = node;
                    if ((u32)(current->unk_13 - 0x33) < 4U) {
                        u16 angle;
                        SaberTileOffset *offset;

                        current->unk_28 = 0;
                        current->unk_64 = -1;
                        initialize_timed_motion_step(6, 0xC);
                        target_y = 0x601;
                        if (current->unk_13 == 0x34) {
                            target_y = 0x80B;
                        }
                        play_sound_if_enabled(target_y);

                        angle = owner->unk_2A;
                        offset = (SaberTileOffset *)((u8 *)&offsets +
                            (((s16)angle >> 7) & 0x1C));
                        spawn_radial_particle_burst(
                            (s16)(position->x.w.i + (offset->x * 32)),
                            (s16)(position->y.w.i +
                                  ((s32)(offset->y.u << 16) >> 11)),
                            (s16)(position->z.w.i - 0x20),
                            owner->unk_14,
                            (s32)(s16)angle);
                    } else {
                        resolve_attack_damage_and_effects(owner, owner_data,
                            (s16)owner->unk_2A, 1);
                    }
                }
            }
            node = (u8 *)((S_801745BC_1 *)node)->unk_5C + 0x20;
        } while (node != head);
    }

}
