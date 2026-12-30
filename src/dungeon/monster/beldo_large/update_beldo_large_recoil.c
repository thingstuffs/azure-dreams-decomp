#include "dungeon/data.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/monster/beldo_large_frames.h"

#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of ACTOR_STATE_RECOIL. */
enum BeldoRecoilPhase {
    BELDO_RECOIL_HIT = 0, /* clear the damage; from state 2 on turn to the player */
    BELDO_RECOIL_KNOCK_BACK = 1, /* fly back for six ticks */
    BELDO_RECOIL_GLIDE_BACK = 2, /* glide back to the tile for eight ticks and stop on the ninth */
    BELDO_RECOIL_WAIT_SCENE = 3, /* wait for the scripted scene, if one was asked for */
    BELDO_RECOIL_WAIT_CUE = 4, /* wait 80 ticks after the CD cue */
    BELDO_RECOIL_FINISH = 5, /* start the defeat without HP, or give control back */
};

/* Knock Beldo back, glide to the tile center and restore the facing frames for his form. Begin defeat at zero HP or
 * return to normal control. */
void update_beldo_large_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 facing_flags;
    s16 frame_count;
    u8 *anim_table;
    u8 *current_anim;
    DungeonGlobalStatus *world_state;

    switch (body->action_phase) {
    case BELDO_RECOIL_HIT:
        actor->creature.hp_delta = 0;
        body->action_phase++;
        encounter_recovery_flag = 0;
        body->action_timer = 6;
        if (body->tail.scratch.beldo_large.state < BELDO_STAGE_RETURN_TO_FIRST) {
            return;
        }
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
        body->sprite_direction = 1;
        return;

    case BELDO_RECOIL_KNOCK_BACK:
        frame_count = --body->action_timer;
        if (frame_count > 0) {
            position->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
            position->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
            return;
        }
        if (frame_count != 0) {
            return;
        }
        position->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
        position->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
        body->action_timer = 8;
        body->action_phase++;
        return;

    case BELDO_RECOIL_GLIDE_BACK:
        frame_count = body->action_timer;
        if (frame_count != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / frame_count;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / body->action_timer;
        }
        if ((body->action_timer--) > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_phase++;

        switch (body->tail.scratch.beldo_large.pose) {
        case BELDO_FORM_FIRST:
            anim_table = beldo_initial_form_direction_frames;
            if (sprite->frameTable == anim_table) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            return;
        case BELDO_FORM_UNUSED:
            current_anim = sprite->frameTable;
            anim_table = beldo_variant_form_direction_frames;
            if (current_anim == anim_table) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            return;
        case BELDO_FORM_SECOND:
            current_anim = sprite->frameTable;
            anim_table = beldo_mid_form_direction_frames;
            if (current_anim == anim_table) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            return;
        case BELDO_FORM_THIRD:
            anim_table = beldo_final_form_direction_frames;
            if (sprite->frameTable == anim_table) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            return;
        default:
            return;
        }

    case BELDO_RECOIL_WAIT_SCENE:
        if (encounter_recovery_flag != 0) {
            if (beldo_large_recovery_ready_flag == 0) {
                return;
            }
            if (actor->creature.hp == 0) {
                body->action_timer = 0;
                body->action_phase += 2;
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        body->action_phase += 2;
        return;

    case BELDO_RECOIL_WAIT_CUE:
        frame_count = ++body->action_timer;
        if (frame_count < 0x50) {
            return;
        }
        body->action_phase++;
        return;

    case BELDO_RECOIL_FINISH:
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            switch (body->tail.scratch.beldo_large.pose) {
            case BELDO_FORM_FIRST:
                begin_actor_defeat_with_frames(body, position, sprite, beldo_initial_form_defeat_direction_frames);
                return;
            case BELDO_FORM_UNUSED:
                begin_actor_defeat_with_frames(body, position, sprite, beldo_variant_form_defeat_direction_frames);
                return;
            case BELDO_FORM_SECOND:
                begin_actor_defeat_with_frames(body, position, sprite, beldo_mid_form_defeat_direction_frames);
                return;
            case BELDO_FORM_THIRD:
                begin_actor_defeat_with_frames(body, position, sprite, beldo_final_form_defeat_direction_frames);
                return;
            default:
                return;
            }
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        world_state = &g_dungeon_status;
        if (world_state->pending_display_owner == NODE_HEADER(actor)) {
            world_state->pending_display_owner = DISPLAY_OWNER_DONE(world_state->pending_display_owner);
        }
        body->action_callback.handler = update_beldo_large_turn;
        return;
    }
}
