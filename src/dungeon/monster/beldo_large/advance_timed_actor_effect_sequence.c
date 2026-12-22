#include "dungeon/monster/beldo_large_data.h"
#include "slus.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_frames.h"
#include "shared/actor_action_flags.h"

/* Sparse views for fields not covered by the existing record types. */

/* Advances a timed actor sequence, updating effects and directional animation before clearing completion flags. */
void advance_timed_actor_effect_sequence(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite_arg, ActorRecord *actor_arg) {
    s32 anim_mode;
    u8 *anim_table;
    u8 *current_anim_table;
    ActorRecord *effect_actor;
    s16 old_timer;
    s32 direction;
    SpriteFrameState *sprite = sprite_arg;
    ActorRecord *actor = actor_arg;
    switch (body->action_phase) {
    case 0:
        create_layered_sprite_pulse(transform);
        body->action_timer = 5;
        body->action_phase++;
        play_sound_if_enabled(0x703);
        encounter_blink_update_flag = 0;
        return;

    case 1:
        body->action_timer--;
        if ((s16)body->action_timer > 0 && !( sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_timer = 0; body->action_phase++;
        return;

    case 2:
        body->action_timer++;
        if ((s16)body->action_timer == 1) {
            create_eight_part_textured_ribbon(body, transform, sprite, &view_reference_entity);
        }
        if (body->action_timer == 2) {
            effect_actor = primary_actor_record;
            ((PlayerRecord *)effect_actor)->damage_reaction_flags |= 1;
            effect_actor->movement_facing = effect_actor->facing + 0x800;
            initialize_timed_motion_step(6, 0xC);
            play_sound_if_enabled(0x601);
            create_player_centered_sequence_effect(body, transform, sprite);
        }
        if (body->action_timer == 0xB) {
            body->action_timer = 0; body->action_phase++;
            return;
        }
        return;

    case 3:
        if (!( sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
        anim_mode = body->tail.scratch.beldo_large.pose;
        switch (anim_mode) {
        case BELDO_FORM_FIRST:
            current_anim_table = sprite->frameTable;
            anim_table = beldo_large_frame_set_2;
            break;
        case BELDO_FORM_UNUSED:
            current_anim_table = sprite->frameTable;
            anim_table = beldo_large_frame_set_2 + 0x8;
            break;
        case BELDO_FORM_SECOND:
            current_anim_table = sprite->frameTable;
            anim_table = beldo_large_frame_set_2 + 0x10;
            break;
        case BELDO_FORM_THIRD:
            current_anim_table = sprite->frameTable;
            anim_table = beldo_large_frame_set_2 + 0x18;
            break;
        default:
            body->action_timer = 0; body->action_phase++;
            return;
        }
        if (current_anim_table != anim_table) {
            sprite->frameTable = anim_table;
            direction = VIEW_DIRECTION(actor->facing);
            select_sprite_entry(sprite, *(u8 *)((u32)direction + (unsigned long)anim_table), 0); /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
        }
        goto advance;

    case 4:
        old_timer = body->action_timer++;
        if (old_timer < 0x50) {
            return;
        }
advance:
        body->action_timer = 0; body->action_phase++;
        return;

    case 5:
        actor->target_tile_x = actor->target_tile_y = 0;
        body->action_callback.handler = beldo_large_action_resume_address;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    default:
        return;
    }
}
