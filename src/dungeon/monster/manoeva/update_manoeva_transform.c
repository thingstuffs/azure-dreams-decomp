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
#include "shared/audio_commands.h"

#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"

/* ActorRecord.action_phase of the change into an actor or an item. */
enum ManoevaTransformPhase {
    MANOEVA_TRANSFORM_BEGIN = 0, /* wait for the end of the frames, play the sound */
    MANOEVA_TRANSFORM_FIND_TARGET = 1, /* after sixteen ticks (off screen at once) look on the tile ahead for an
                                        * actor or item the mode lets it copy; end without one */
    MANOEVA_TRANSFORM_SPAWN = 2, /* create the new form */
    MANOEVA_TRANSFORM_FADE_OUT = 3, /* fade the old one out */
    MANOEVA_TRANSFORM_FINISH = 4, /* change to MANOEVA_STATE_TRANSFORMED, give control back */
};

/* Manoeva makes a double that looks like the actor or item on the tile ahead, then fades out and leaves the double
 * in its own place. */
void update_manoeva_transform(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    ActorRecord *target;
    ObjectNodeHeader *spawned_node;
    ObjectNodeHeader *original_node;
    ObjectNodeHeader *node;
    ObjectNodeHeader *own_node;
    s32 target_x;
    s32 target_y;
    s32 direction;
    u8 *text_start;
    u8 *text_end;
    u8 *text_buffer;
    s32 tile_mask;
    s32 property_flags;
    u32 tile_x;
    u32 tile_y;
    s16 item_index;
    u16 sprite_flags;
    u8 phase;
    u8 fade_step;
    u8 species;

    phase = body->action_phase;
    if (phase > MANOEVA_TRANSFORM_FINISH) {
        return;
    }
    switch (phase) {
    case MANOEVA_TRANSFORM_BEGIN:
        sprite_flags = sprite->flags;
        if (!(sprite_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(AUDIO_MONSTER_ABILITY);
        }
        body->action_phase++;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            return;
        }
        body->action_timer = 16;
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

        direction = FACING_DIRECTION(actor->creature.facing);
        target_x = sprite->tile_x + (u16)dir_step_x[direction];
        target_y = sprite->tile_y + (u16)dir_step_y[direction];
        actor->creature.target = NULL;

        if (body->tail.scratch.manoeva.transform_mode == MANOEVA_COPY_ACTOR_OR_ITEM) {
            target = find_eligible_actor_at_tile_and_height(actor, target_x & 0xFFFF, target_y & 0xFFFF,
                                                            actor->creature.ground_height);
            actor->creature.target = target;
            if (target != NULL) {
                species = target->creature.species;
                if (species < MONSTER_HIKEWNE || species > MONSTER_MAXIMUM || (species == MONSTER_MANOEVA)) {
                    text_end = get_unused_text_buffer();
                    text_buffer = text_end;
                    text_end = append_entity_display_text(actor, text_start = text_buffer);
                    clear_byte_and_advance(expand_text_control_codes(
                        dungeon_manoeva_transform_refused_period_message,
                        append_entity_display_text(
                            target, write_text_byte_and_advance(
                                        SCRIPT_OP_NEW_LINE,
                                        expand_text_control_codes(manoeva_transform_refused_lead_text, text_end)))));
                    display_text_with_fullwidth_adjustment(text_start);
                    play_sound_if_enabled(AUDIO_REFUSED);
                    actor->creature.target = NULL;
                }
            }
        }

        if (body->tail.scratch.manoeva.transform_mode <= MANOEVA_COPY_ITEM_ONLY) {
            if (actor->creature.target == NULL) {
                item_index = find_floor_item_at_tile_and_height(target_x, target_y,
                                                                actor->creature.ground_height);
                if (item_index >= 0) {
                    /* No actor was taken: the target word holds the floor item's index plus one. */
                    *(s32 *)&actor->creature.target = item_index + 1;
                }
            }
        }

        if (actor->creature.target == NULL) {

            update_actor_status_and_mp(actor);
            body->action_callback.handler = update_manoeva_turn;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
            return;
        }

        body->action_phase++;
    /* fallthrough */
    case MANOEVA_TRANSFORM_SPAWN:
        property_flags = actor->creature.property_flags;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (property_flags & ACTOR_BASE_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);

        actor->creature.state_flags |= ACTOR_UNAVAILABLE;
        spawned_node = spawn_manoeva_transform_stand_in(body, position, sprite, actor);
        body->action_data.nodes[0] = spawned_node;
        if (spawned_node != NULL) {
            own_node = NODE_HEADER(body);
            original_node = own_node;
            unlink_node(original_node);
            register_node(original_node, draw_linked_sprites_with_zero_depth_adjustment);
            sprite->color.c.cd = 0;
            sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            unlink_entity_node(actor);
            node = own_node;
            *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
            body->action_phase++;
            return;
        }

        property_flags = actor->creature.property_flags;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (property_flags & ACTOR_BASE_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(tile_x, tile_y, tile_mask);
        actor->creature.state_flags &= ~ACTOR_UNAVAILABLE;
        return;

    case MANOEVA_TRANSFORM_FADE_OUT:
        fade_step = sprite->color.c.cd;
        if (fade_step < 7U) {
            sprite->color.c.cd = fade_step + 1;
            sprite->color.c.r += -sprite->color.c.r / (8 - sprite->color.c.cd);
            sprite->color.c.g += -sprite->color.c.g / (8 - sprite->color.c.cd);
            sprite->color.c.b += -sprite->color.c.b / (8 - sprite->color.c.cd);
            return;
        }

        own_node = NODE_HEADER(body);
        original_node = own_node;
        unlink_node(original_node);
        retire_first_tracked_effect_by_owner(original_node);
        sprite->color.c.cd = 0;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->flags |= SPRITE_ANIM_PAUSED;
        sprite->clut += CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        body->action_phase++;
        return;

    case MANOEVA_TRANSFORM_FINISH:
        body->action_id = MANOEVA_STATE_TRANSFORMED;
        body->action_phase = 0;
        body->action_callback.handler = update_manoeva_stand_in_and_restore;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.pending_turn_updates = 0;
        actor->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}
