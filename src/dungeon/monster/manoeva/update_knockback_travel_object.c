#include "dungeon/actor/actor_page.h"
#include "dungeon/monster/manoeva/direction_frames.h"
#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/item.h"
#include "engine/scene.h"
#include "dungeon/monster/manoeva/knockback_travel_g00260.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/monster/manoeva.h"
#include "engine/entity.h"
#include "sdk/libgte.h"


/* Advances the motion arc and creates a linked object when the arrival effect completes. */
void update_knockback_travel_object(KnockbackTravelObjectBody *motion, ObjectPosition *position, SpriteFrameState *record)
{
    s32 state;
    s32 height_offset;
    ActorRecord *created;
    ActorRecord *source;
    SpriteFrameState *owner;
    ObjectNodeHeader *parent;
    register ActorRecord *linked_object;
    s32 spawn_kind;
    u16 *node_flags;
    s32 target_coord;
    s32 target_coord_x;
    s32 current_coord_x;
    s32 delta_x;
    s32 target_coord_y;
    s32 current_coord_y;
    s32 delta_y;
    s32 source_value_28;
    u32 created_flags_14;
    u32 created_flags_1c;
    u32 motion_flags;
    DungeonObjectFlagPage *used_page;
    u8 *state_page = 0;
    u16 flags;
    u16 removal_flags;
    u16 timer;

    state = motion->phase;
    switch (state) {
    case 0:
        target_coord_x = motion->target_tile_x << 6;
        current_coord_x = position->x.w.i - 0x20;
        delta_x = target_coord_x - current_coord_x;
        position->x.v +=
            (delta_x << 16) / motion->ticks_left;

        target_coord_y = motion->target_tile_y << 6;
        current_coord_y = position->y.w.i - 0x20;
        delta_y = target_coord_y - current_coord_y;
        position->y.v +=
            (delta_y << 16) / motion->ticks_left;

        height_offset = rsin(motion->ticks_left << 6) >> 4;
        position->z.v +=
            (((motion->target_height - height_offset) -
              position->z.w.i) << 16) /
            motion->ticks_left;

        if (motion->ticks_left == 6) {
            select_sprite_entry(record, 0x42, 0);
        }

        timer = motion->ticks_left - 1;
        motion->ticks_left = timer;
        if ((s16)timer > 0) {
            break;
        }

        target_coord = motion->target_tile_x;
        target_coord = (target_coord << 6) + 0x20;
        position->x.w.i = target_coord;
        target_coord = motion->target_tile_y;
        target_coord = (target_coord << 6) + 0x20;
        position->y.w.i = target_coord;
        position->z.w.i = motion->target_height;
        select_sprite_entry(record, 0x43, 0);
        motion->phase++;
        break;

    case 1:
        if ((record->flags & 0xE000) != 0) {
            if (find_or_retain_sprite_resource_slot(0x1E, 1) == 0) {
                if (find_or_retain_sprite_resource_slot(0x1E, 3) == 0) {
                    return;
                }
            }
            if (has_enough_available_nodes(3) == 0) {
                return;
            }

            spawn_kind = 4;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            used_page = (DungeonObjectFlagPage *)0x80080000;
            /* Removal mark through a flags pointer: as a member store, the variant code store moves above it. */
            node_flags = &NODE_HEADER(motion)->flags;
            removal_flags = *node_flags;
            flags = motion->inherited_flags;
            removal_flags |= 0x8000;
            *node_flags = removal_flags;
            state_page = &entity_spawn_variant_code;
            *state_page = state;
            used_page->objects.flags |= OBJECT_REMOVE_PENDING;
            if (flags & 0x2000) {
                spawn_kind = 7;
            }

            created = spawn_manoeva(spawn_kind,
                motion->target_tile_x,
                motion->target_tile_y,
                motion->target_height);
            if (created != 0) {
                func_80042640(created, 0x1E);
                created->flags14 &= ~7;
                created_flags_14 = created->flags14;
                motion_flags = motion->inherited_flags;
                created->flags1C &= ~7;
                created_flags_1c = created->flags1C;
                created_flags_14 |= motion_flags;
                created->flags14 = created_flags_14;
                created_flags_1c |= motion->inherited_flags;
                created->flags1C = created_flags_1c;

                created->level_max_hp =
                    ((motion->parent_actor)->level_max_hp + 1) >> 1;
                created->max_hp =
                    ((motion->parent_actor)->max_hp + 1) >> 1;
                source_value_28 = (motion->parent_actor)->hp;
                created->town_monster_slot = 0xFD;
                created->hp = (source_value_28 + 1) >> 1;

                source = motion->parent_actor;
                linked_object = created;
                if (source->flags14 & 0x4000) {
                    created->unk_A4.address = motion->parent_node;
                } else {
                    if (source->unk_A4.address != 0) {
                        created->unk_A4.address = source->unk_A4.address;
                    }
                }

                parent = linked_object->unk_A4.address;
                if (parent != 0) {
                    ((ActorRecord *)NODE_BODY(parent))->unk_AA++;
                }

                owner = NODE_HEADER(created)->sprite;
                owner->frameTable = manoeva_frame_set_2;
                owner->flags |= 0x4000;
                owner->clut = motion->source_clut;
                {
                    u8 *facing_frames = owner->frameTable;
                    select_sprite_entry(owner,
                        facing_frames
                            [((g_game_work.view.camera_rotation.parts.viewAngle + created->facing + 0x100) >> 9) & 7],
                        0);
                }
                retain_spawn_resource(0x1E, 1);
            }
        }
        break;
    }
    advance_sprite_animation_and_textures(record);
    return;
}
