#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/nyuel.h"


extern s32 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/nyuel_frames.h"

#include "dungeon/actor/state.h"

extern void func_801737C4(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);


/* Updates entity dimming, status behavior, and brightness recovery. */
void update_entity_dimming_and_brightness(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 entity_flags;
    u16 fade_ticks;
    s32 state;
    u8 shade;

    state = controller->action_phase;
    switch (state) {
    case 0:
        shade = sprite->color.c.b - 0xC;
        sprite->color.c.b = shade;
        sprite->color.c.g = shade;
        sprite->color.c.r = shade;
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_1;
        sprite->color.c.b = 0x40;
        sprite->color.c.g = 0x40;
        sprite->color.c.r = 0x40;
        {
            u8 *facing_frames = sprite->frameTable;
            select_sprite_entry(sprite,
                facing_frames[
                    ((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                0);
        }
        {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        {
            u8 next_state = controller->action_phase + 1;

            controller->action_phase = next_state;
            return;
        }

    case 1:
        if ((get_entity_effect_value(entity, STATUS_SLEEP) << 16) == 0) {
            if (sprite->flags & 0x8000) {
                s32 cleared_flags;

                sprite->color.c.b = 0x80;
                sprite->color.c.g = 0x80;
                sprite->color.c.r = 0x80;
                cleared_flags = entity->flags1C & 0xEFFFFFFF;
                entity->flags1C = cleared_flags & ~0x200;
                controller->unk_8C.address = nyuel_action_resume_address;
                return;
            }
        } else {
            if (g_dungeon_status.flags & 0x1000) {
                return;
            }
            if (entity->hp_delta != 0) {
                if (begin_ready_actor_directional_action(controller, context, sprite, 0) != 0) {
                    return;
                }
            }
            if (entity->mp == 0) {
                if (g_dungeon_status.flags & 0x2008) {
                    return;
                }
                advance_actor_pending_action(controller, context, sprite, entity);
                return;
            }
            if ((has_pending_actor_or_turn_action(entity) << 16) != 0) {
                return;
            }
            entity_flags = entity->flags1C;
            if (entity_flags & 0x100) {
                begin_pushed_actor_move(controller, context, sprite, entity);
                return;
            }
            if (entity_flags & 0x80000) {
                begin_actor_move_to_target_facing(controller, context, sprite, entity);
                func_801737C4(controller, context, sprite, entity);
                return;
            }
            if (entity->pending_turn_updates == 0) {
                return;
            }
            if ((has_pending_actor_or_turn_action(entity) << 16) != 0) {
                ActorRecord *owner = primary_actor_record;

                {
                    ObjectNodeHeader *previous_node;
                    void *previous_body;
                    ActorRecord *previous_actor;

                    previous_node = owner->previous_actor_header;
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
            if ((get_entity_effect_value(entity, STATUS_SLEEP) << 16) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 tile = ((sprite->room_index));

                if (((tile == origin->room_index) && (tile >= 0)) ||
                    ((s16)get_tile_chebyshev_distance(origin, sprite) < 2)) {
                    if (!(generate_random_value() & 7)) {
                        clear_slots_of_type(entity, STATUS_SLEEP);
                    }
                }
            }
            if ((get_entity_effect_value(entity, STATUS_SLEEP) << 16) != 0) {
                return;
            }

            if (sprite->flags & 0x8000) {
                s32 cleared_flags;

                sprite->color.c.b = 0x80;
                sprite->color.c.g = 0x80;
                sprite->color.c.r = 0x80;
                cleared_flags = entity->flags1C & 0xEFFFFFFF;
                entity->flags1C = cleared_flags & ~0x200;
                controller->unk_8C.address = nyuel_action_resume_address;
                return;
            }
        }
        {

            g_dungeon_status.activity_counts.parts.pending_action_count++;
        }
        controller->action_timer = 6;
        {
            u8 next_state = controller->action_phase + 1;

            controller->action_phase = next_state;
            return;
        }

    case 2:
    {
        s32 cleared_flags;

        shade = sprite->color.c.b + 0xC;
        sprite->color.c.b = shade;
        sprite->color.c.g = shade;
        sprite->color.c.r = shade;
        fade_ticks = controller->action_timer - 1;
        controller->action_timer = fade_ticks;
        if ((fade_ticks << 16) > 0) {
            return;
        }
        {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        cleared_flags = entity->flags1C & 0xEFFFFFFF;
        entity->flags1C = cleared_flags & ~0x200;
        controller->unk_8C.address = nyuel_action_resume_address;
    }

        return;
    }
}
