#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/effect.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "engine/node.h"
#include "dungeon/item/message.h"
#include "dungeon/item/message/text.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect/screen.h"





#include "dungeon/data.h"
#include "shared/dungeon_floor.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "shared/monster_ids.h"

ActorRecord *find_eligible_actor_at_tile_and_height(ActorRecord *actor, s32 x, s32 y_in, s16 height);

/* ActorRecord.action_phase of the change into an actor or an item. */
enum ManoevaTransformPhase {
    MANOEVA_TRANSFORM_BEGIN = 0, /* wait for the end of the frames, play the sound */
    MANOEVA_TRANSFORM_FIND_TARGET = 1, /* after sixteen ticks look for an actor or an item on the tile ahead; end without one */
    MANOEVA_TRANSFORM_SPAWN = 2, /* create the new form */
    MANOEVA_TRANSFORM_FADE_OUT = 3, /* fade the old one out */
    MANOEVA_TRANSFORM_FINISH = 4, /* change to MANOEVA_STATE_TRANSFORMED, give control back */
};

/* Manoeva takes the actor or item on the tile ahead, creates its double, fades out and leaves the double in its
 * place. */
void update_manoeva_transform(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorRecord *target;
    ObjectNodeHeader *effect;
    ObjectNodeHeader *object;
    ObjectNodeHeader *callback_flags;
    void *node_storage;
    s32 target_x;
    s32 target_y;
    s32 direction_offset;
    u8 *text_start;
    u8 *text_end;
    u8 *text_buffer;
    s32 tile_mask;
    s32 map_flags;
    u32 sound_x;
    u32 sound_y;
    s16 tile_index;
    u16 sprite_flags;
    u8 state;

    state = body->action_phase;
    if (state > MANOEVA_TRANSFORM_FINISH) {
        return;
    }
    switch (state) {
    case MANOEVA_TRANSFORM_BEGIN:
        sprite_flags = sprite->flags;
        if (!(sprite_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(0x80D);
        }
        body->action_phase++;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            return;
        }
        body->action_timer = 0x10;
        return;

    case MANOEVA_TRANSFORM_FIND_TARGET:
        if (!(body->action_timer & 3)) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                spawn_offset_motion_object(body, position, sprite, 0);
                spawn_offset_motion_object(body, position, sprite, 1);
            }
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        direction_offset = (actor->facing >> 8) & 0xE;
        target_x = sprite->tile_x + (u16)dir_step_x[direction_offset >> 1];
        target_y = sprite->tile_y + (u16)dir_step_y[direction_offset >> 1];
        actor->target = 0;

        if (body->tail.scratch.manoeva.action.parts.mode == 0) {
            target = find_eligible_actor_at_tile_and_height(actor, target_x & 0xFFFF, target_y & 0xFFFF,
                                   actor->ground_height);
            actor->target = target;
            if (target != 0) {
                state = target->species;
                if (state < 1 || state > MONSTER_MAXIMUM || (state == MONSTER_MANOEVA)) {
                    text_end = get_unused_text_buffer();
                    text_buffer = text_end;
                    text_end = append_entity_display_text(actor, text_start = text_buffer);
                    clear_byte_and_advance(
                        expand_text_control_codes(dungeon_manoeva_transform_refused_period_message,
                            append_entity_display_text(target,
                                write_text_byte_and_advance(0xA,
                                    expand_text_control_codes(manoeva_transform_refused_lead_text, text_end)))));
                    display_text_with_fullwidth_adjustment(text_start);
                    play_sound_if_enabled(0x506);
                    actor->target = 0;
                }
            }
        }

        if (body->tail.scratch.manoeva.action.parts.mode < 2U) {
            if (actor->target == 0) {
                tile_index = find_floor_item_at_world_position(target_x, target_y,
                                     actor->ground_height);
                if (tile_index >= 0) {
                    /* With no actor ahead, the target word holds the floor item's index plus one. */
                    *(s32 *)&actor->target = tile_index + 1;
                }
            }
        }

        if (actor->target == 0) {

            update_actor_status_and_mp(actor);
            body->action_callback.handler = update_manoeva_behavior;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->flags1C &= ~ACTOR_NO_STATUS_TINT;
            return;
        }

        body->action_phase++;
    /* fallthrough */
    case MANOEVA_TRANSFORM_SPAWN:
        map_flags = actor->flags14;
        sound_x = sprite->tile_x;
        sound_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (map_flags & ACTOR_CLASS_ENABLED) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(sound_x, sound_y, tile_mask);

        actor->flags1C |= ACTOR_UNAVAILABLE;
        effect = spawn_manoeva_from_record(body, position, sprite, actor);
        body->action_data.address = effect;
        if (effect != 0) {
            node_storage = NODE_HEADER(body);
            object = node_storage;
            unlink_node(object);
            register_node(object, process_linked_states_mode_zero);
            sprite->color.c.code = 0;
            sprite->clut -= CLUT_ROWS(2);
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            unlink_entity_node(actor);
            callback_flags = node_storage;
            *(u32 *)&callback_flags->update_callback |= 0x80000000;
            body->action_phase++;
            return;
        }

        map_flags = actor->flags14;
        sound_x = sprite->tile_x;
        sound_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (map_flags & ACTOR_CLASS_ENABLED) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        cycle_map_cell_flags(sound_x, sound_y, tile_mask);
        actor->flags1C &= ~ACTOR_UNAVAILABLE;
        return;

    case MANOEVA_TRANSFORM_FADE_OUT:
        state = sprite->color.c.code;
        if (state < 7U) {
            sprite->color.c.code = state + 1;
            sprite->color.c.r += -sprite->color.c.r / (8 - sprite->color.c.code);
            sprite->color.c.g += -sprite->color.c.g / (8 - sprite->color.c.code);
            sprite->color.c.b += -sprite->color.c.b / (8 - sprite->color.c.code);
            return;
        }

        node_storage = NODE_HEADER(body);
        object = node_storage;
        unlink_node(object);
        retire_tracked_effect_by_id(object);
        sprite->color.c.code = 0;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->flags |= SPRITE_ANIM_PAUSED;
        sprite->clut += CLUT_ROWS(2);
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        body->action_phase++;
        return;

    case MANOEVA_TRANSFORM_FINISH:
        {

            body->action_id = MANOEVA_STATE_TRANSFORMED;
            body->action_phase = 0;
            body->action_callback.handler = transfer_linked_object_state;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->pending_turn_updates = 0;
            actor->flags1C &= ~ACTOR_NO_STATUS_TINT;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
}
