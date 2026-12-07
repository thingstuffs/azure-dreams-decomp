#include "slus.h"
#include "common.h"
#include "dungeon/monster/saber.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/effect.h"
#include "dungeon/system.h"



   /* position in resolve_saber_hits_on_target_tile */





/* Process nodes at the target tile and height, triggering type-specific effects. */
void resolve_saber_hits_on_target_tile(ActorRecord *actor, s32 target_x, s32 target_y, s32 target_height)
{
    SaberTileOffsets offsets = saber_direction_tile_offsets;
    ActorRecord *head = actor;
    register ActorRecord *owner = head;
    s32 match_x = target_x;
    s32 match_y;
    register void *owner_data = NODE_HEADER(head)->sprite;
    ObjectNodeHeader *next_link = head->next_actor_header;
    ObjectPosition *position = NODE_HEADER(head)->position;
    u16 height_arg = target_height;
    s32 center_height;
    s32 low_height;

    actor = NODE_BODY(next_link);
    match_y = target_y;

    if (actor != head) {
        center_height = (s32)(height_arg << 16) >> 16;
        low_height = center_height - 0x40;
        do {
            SpriteFrameState *node_data = NODE_HEADER(actor)->sprite;
            ObjectPosition *node_position = NODE_HEADER(actor)->position;
            s32 height;

            if ((node_data->tile_x == (match_x & 0xFFFF)) &&
                (node_data->tile_y == (match_y & 0xFFFF))) {
                height = node_position->z.w.i;
                if (((center_height + 0x40) >= height) && (low_height < height)) {
                    ActorRecord *current = actor;
                    if ((u32)(current->species - 0x33) < 4U) {
                        u16 angle;
                        SaberTileOffset *offset;

                        current->hp = 0;
                        current->hp_delta = -1;
                        initialize_timed_motion_step(6, 0xC);
                        target_y = 0x601;
                        if (current->species == 0x34) {
                            target_y = 0x80B;
                        }
                        play_sound_if_enabled(target_y);

                        angle = owner->facing;
                        offset = (SaberTileOffset *)((u8 *)&offsets +
                            (((s16)angle >> 7) & 0x1C));
                        spawn_radial_particle_burst(
                            (s16)(position->x.w.i + (offset->x * 32)),
                            (s16)(position->y.w.i +
                                  ((s32)(offset->y << 16) >> 11)),
                            (s16)(position->z.w.i - 0x20),
                            (s16)owner->flags14,
                            (s32)(s16)angle);
                    } else {
                        resolve_attack_damage_and_effects(owner, (SpriteFrameState *)owner_data,
                            (s16)owner->facing, 1);
                    }
                }
            }
            actor = NODE_BODY(actor->next_actor_header);
        } while (actor != head);
    }

}
