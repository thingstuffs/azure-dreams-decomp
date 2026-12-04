#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"
/* Advances Death's action state and directional animation while processing status flags. */
#include "dungeon/monster/death/actor_status_flags_g00165.h"
#include "dungeon/monster/death.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"

/* Advance the actor action state, handle status flags, and update directional animation. */
void wait_death_status_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 state;

    DungeonGlobalStatus *world_state;
    u16 counter_value;

    state = body->action_phase;
    switch (state) {
    case 0:
    {
        DungeonGlobalStatus *world_counters;
        u8 *direction_anims;
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        direction_anims = death_frame_set_2;
        (sprite->frameTable) = direction_anims;
        select_sprite_entry(sprite,
            direction_anims[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        world_counters = &g_dungeon_status;
        (*(u16 *)&world_counters->activity_counts.parts.pending_action_count)--;
    }
        body->action_phase++;
        return;
    case 1:
    {
        u32 world_page;
        u32 actor_flags;

        if ((get_entity_effect_value(actor, STATUS_SLEEP) << 16) != 0) {
            world_page = 0x80080000;
            world_state = (u8 *)(&g_dungeon_status.turn_scale);
            if (world_state->flags & 0x1000) {
                return;
            }

            if (actor->hp_delta != 0) {
                if (begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
                    return;
                }
            }

            if (actor->mp == 0) {
                if (world_state->flags & 0x2008) {
                    return;
                }
                advance_actor_pending_action(body, position, sprite, actor);
                return;
            }

            if ((has_pending_actor_or_turn_action(actor) << 16) != 0) {
                return;
            }

            actor_flags = actor->flags1C;
            if (actor_flags & 0x100) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (actor_flags & 0x80000) {
                u16 current_amount;
                u16 pending_amount;
                u32 packed_adjustment;

                begin_actor_move_to_target_facing(body, position, sprite, actor);
                current_amount = body->height_offset.parts.high;
                pending_amount = body->unk_A4.halves.high.u;
                packed_adjustment = body->unk_A4.value;
                body->unk_A4.halves.high.u = 0;
                /* BYTES: this action handler clears or keeps its +0xB8 action scratch as one halfword (sh/lhu) over the two bytes ActorRecord declares there (kewne uses them as two bytes) */
                *(u16 *)&body->unk_B8 = 0;
                body->unk_AC.value = 0;
                body->unk_B0.value = 0;
                body->height_offset.parts.high = current_amount - pending_amount;
                /* BYTES: this action handler saves the +0xA4 scratch word in the +0xA8..+0xAB action scratch as one word (sw) over the halfword ActorRecord declares there */
                *(u32 *)&body->unk_A8 = packed_adjustment;
                func_801743F0(body, position, sprite, actor);
                return;
            }

            if (actor->pending_turn_updates == 0) {
                return;
            }
            if ((has_pending_actor_or_turn_action(actor) << 16) != 0) {
                {
                    ObjectNodeHeader *previous_node;
                    void *previous_body;
                    ActorRecord *previous_actor;

                    previous_node = primary_actor_record->previous_actor_header;
                    previous_body = NODE_BODY(previous_node);
                    previous_actor = previous_body;
                    if ((check_entity_relation(actor,
                            previous_actor) << 16) != 0) {
                        return;
                    }
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if ((get_entity_effect_value(actor, STATUS_SLEEP) << 16) != 0) {
                TileObject *reference_pos;
                s8 room_id;

                reference_pos = &reference_tile_object;
                room_id = ((sprite->room_index));
                if ((((room_id == reference_pos->room_index) &&
                      (room_id >= 0)) ||
                     (get_tile_chebyshev_distance(reference_pos, sprite) < 2)) &&
                    !(generate_random_value() & 7)) {
                    clear_slots_of_type(actor, STATUS_SLEEP);
                }
            }

            if ((get_entity_effect_value(actor, STATUS_SLEEP) << 16) != 0) {
                return;
            }
            {
                u8 *direction_anims;

                direction_anims = death_frame_set_3;
                (sprite->frameTable) = direction_anims;
                select_sprite_entry(sprite,
                    direction_anims[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                    0);
                actor->flags1C |= 0x40000;
                if (sprite->flags & 0x8000) {
                    body->unk_8C.address = &death_action_resume_address;
                    return;
                }

                {
                    counter_value = g_dungeon_status.activity_counts.parts.pending_action_count;
                    counter_value++;
                    g_dungeon_status.activity_counts.parts.pending_action_count = counter_value;
                }
            }
            body->action_phase++;
            return;
        } else {
            {
                u8 *direction_anims;

                direction_anims = death_frame_set_3;
                (sprite ->frameTable) = direction_anims;
                select_sprite_entry(sprite,
                    direction_anims[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                    0);
                actor->flags1C |= 0x40000;
                if (sprite->flags & 0x8000) {
                    body->unk_8C.address = &death_action_resume_address;
                    return;
                }

                {
                    counter_value = g_dungeon_status.activity_counts.parts.pending_action_count;
                    counter_value++;
                    g_dungeon_status.activity_counts.parts.pending_action_count = counter_value;
                }
            }
            body->action_phase++;
            return;
        }
    }
    case 2:
        if (sprite->flags & 0xE000) {
            counter_value = g_dungeon_status.activity_counts.parts.pending_action_count;
            counter_value--;
            g_dungeon_status.activity_counts.parts.pending_action_count = counter_value;
        } else {
            return;
        }
        body->unk_8C.address = &death_action_resume_address;
        return;
    }
}

/* Advance actor states and directional animations while handling entity flags. */
void wait_death_mp_and_animate(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *animation, ActorRecord *entity) {
    s32 state;

    state = actor->action_phase;
    switch (state) {
    case 0:
    {
        s32 *dungeon_state;
        u8 *direction_frames;

        if (!(animation->flags & 0xE000)) {
            return;
        }

        dungeon_state = &g_dungeon_status.turn_scale;
        ((DungeonGlobalStatus *)dungeon_state)->activity_counts.parts.pending_action_count--;
        direction_frames = death_frame_set_2;
        (animation->frameTable) = direction_frames;
        select_sprite_entry(animation,
            direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
            0);
        actor->action_phase++;
        return;
    }
    case 1:
    {
        DungeonGlobalStatus *dungeon_state;
        u32 entity_flags;

        if (entity->mp != 0) {
            s32 *status_page;

            (animation->frameTable) = death_frame_set_3;
            select_sprite_entry(animation,
                death_frame_set_3[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                0);
            entity->flags1C |= 0x40000;
            status_page = &g_dungeon_status.turn_scale;
            ((DungeonGlobalStatus *)status_page)->activity_counts.parts.pending_action_count++;
            actor->action_phase++;
            return;
        }

        dungeon_state = (DungeonGlobalStatus *)&g_dungeon_status.turn_scale;
        if (dungeon_state->flags & 0x1000) {
            return;
        }

        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, context, animation, 0) != 0) {
                return;
            }
        }

        if ((has_pending_actor_or_turn_action(entity) << 16) != 0) {
            return;
        }

        entity_flags = (entity->flags1C);
        if (entity_flags & 0x100) {
            begin_pushed_actor_move(actor, context, animation, entity);
            return;
        }

        if (entity_flags & 0x80000) {
            u16 actor_value;
            u16 value_delta;
            u32 packed_delta;

            begin_actor_move_to_target_facing(actor, context, animation, entity);
            actor_value = actor->height_offset.parts.high;
            value_delta = actor->unk_A4.halves.high.u;
            packed_delta = actor->unk_A4.value;
            actor->unk_A4.halves.high.u = 0;
            /* BYTES: this action handler clears or keeps its +0xB8 action scratch as one halfword (sh/lhu) over the two bytes ActorRecord declares there (kewne uses them as two bytes) */
            *(u16 *)&actor->unk_B8 = 0;
            actor->unk_AC.value = 0;
            actor->unk_B0.value = 0;
            actor->height_offset.parts.high = actor_value - value_delta;
            /* BYTES: this action handler saves the +0xA4 scratch word in the +0xA8..+0xAB action scratch as one word (sw) over the halfword ActorRecord declares there */
            *(u32 *)&actor->unk_A8 = packed_delta;
            func_801743F0(actor, context, animation, entity);
            return;
        }

        if (entity->pending_turn_updates == 0) {
            return;
        }
        if ((has_pending_actor_or_turn_action(entity) << 16) != 0) {
            {
                ObjectNodeHeader *previous_node;
                void *previous_body;
                ActorRecord *previous_actor;

                previous_node = primary_actor_record->previous_actor_header;
                previous_body = NODE_BODY(previous_node);
                previous_actor = previous_body;
                if ((check_entity_relation(entity,
                        previous_actor) << 16) != 0) {
                    return;
                }
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->mp == 0) {
            return;
        }

        (animation->frameTable) = death_frame_set_3;
        select_sprite_entry(animation,
            death_frame_set_3[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
            0);
        entity->flags1C = ((entity->flags1C) | (0x40000));
        dungeon_state->activity_counts.parts.pending_action_count++;
    }
        actor->action_phase++;
        return;
    case 2:
        if (animation->flags & 0xE000) {
            s32 *dungeon_state;

            dungeon_state = &g_dungeon_status.turn_scale;
            ((DungeonGlobalStatus *)dungeon_state)->activity_counts.parts.pending_action_count--;
            actor->unk_8C.address = &death_action_resume_address;
        }

        return;
    default:
        return;
    }
}
