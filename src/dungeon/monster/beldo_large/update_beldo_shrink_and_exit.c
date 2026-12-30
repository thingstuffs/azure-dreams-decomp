
#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_links.h"
#include "slus.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/effect/particle.h"
#include "sdk/libc.h"

/* Shrinks Beldo for 120 ticks amid particles, adds sparks, then only sparks until other code moves the phase on;
 * later phases turn, move and hide the sprite. */
void update_beldo_shrink_and_exit(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 facing_flags;
    s32 direction;
    s32 count;
    s32 phase_active;
    s16 turn_ticks;
    s16 turned_angle;
    u16 angle;
    u8 phase;
    ActorRecord *beldo_actor;
    ActorRecord *familiar;
    SpriteFrameState *familiar_sprite;
    u32 view_angle;
    s16 *direction_offsets;
    u16 table_angle;
    u32 table_index;

    beldo_actor = NODE_BODY(beldo_actor_node);
    for (count = 1; count >= 0; count--) {
        familiar = dungeon_player_actor->actor.tail.player.familiars[count];
        if (familiar != NULL) {
            familiar_sprite = NODE_HEADER(familiar)->sprite;
            familiar_sprite->flags &= ~SPRITE_UPDATED_THIS_FRAME;
        }
    }
    phase = actor->action_id;
    switch (phase) {
    case BELDO_EFFECT_SHRINK: {
        s32 shrink_offset_z;
        beldo_actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
        actor->action_timer++;
        sprite->scale_y -= 0x14;
        sprite->scale_x -= 0x14;
        shrink_offset_z = -(sprite->scale_y << 6) / ONE;
        for (count = 0; count < 6; count++) {
            create_random_velocity_child_effect(NODE_HEADER(actor), COLOR_WHITE, 14, 0, 0, shrink_offset_z);
        }
        if (actor->action_timer == 1)
            play_sound_if_enabled(AUDIO_FADE_SEQUENCE_FAST);
        phase_active = (actor->action_timer < 120);
        if (phase_active == 0) {
            actor->action_id++;
            actor->action_timer = 0;
        }
        break;
    }
    case BELDO_EFFECT_PARTICLES_AND_SPARKS: {
        s32 burst_offset_z;
        beldo_actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
        burst_offset_z = -(sprite->scale_y << 6) / ONE;
        for (count = 0; count < 6; count++) {
            create_random_velocity_child_effect(NODE_HEADER(actor), COLOR_WHITE, 14, 0, 0, burst_offset_z);
        }
        actor->action_timer++;
        if (!(actor->action_timer & 1)) {
            create_offset_half_scale_spark(position, (rand() & 0x1F) - 0xF, (rand() & 0x1F) - 0xF,
                                           -(rand() & 0x1F) - 0xA);
        }
        if (!(actor->action_timer & 7))
            play_sound_if_enabled(AUDIO_EXPLOSION);
        phase_active = (actor->action_timer < 20);
        if (phase_active == 0) {
            actor->action_id++;
            actor->action_timer = 0;
        }
        break;
    }
    case BELDO_EFFECT_SPARKS:
        actor->action_timer++;
        if (!(actor->action_timer & 7))
            play_sound_if_enabled(AUDIO_EXPLOSION);
        if (!(actor->action_timer & 1)) {
            create_offset_half_scale_spark(position, (rand() & 0x1F) - 0xF, (rand() & 0x1F) - 0xF,
                                           -(rand() & 0x1F) - 0xA);
        }
        break;
    case BELDO_ENCOUNTER_TURN_AWAY:
        turn_ticks = ++actor->action_timer;
        if ((turn_ticks == 3) || (turn_ticks == 6) || (turn_ticks == 9) || (turn_ticks == 12)) {
            angle = beldo_actor->creature.facing;
            turned_angle = angle - ANGLE_STEP;
            angle = turned_angle;
            if (turned_angle < 0)
                angle += ANGLE_FULL_TURN;
            beldo_actor->creature.facing = angle;
        }
        if (actor->action_timer < 14)
            break;
        actor->action_timer = 0;
        direction_offsets = beldo_large_direction_offsets;
        actor->action_id++;
        table_angle = beldo_actor->creature.facing;
        table_index = FACING_DIRECTION(table_angle);
        position->velocity_x.v = direction_offsets[table_index * 2] * 0x30000;
        table_index = FACING_DIRECTION(beldo_actor->creature.facing);
        position->velocity_y.v = direction_offsets[table_index * 2 + 1] * 0x30000;
        break;
    case BELDO_ENCOUNTER_MOVE_AWAY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        actor->action_timer++;
        if (actor->action_timer < 6)
            break;
        actor->action_timer = 0;
        actor->action_id++;
        break;
    case BELDO_EFFECT_HIDE:
        sprite->flags |= SPRITE_HIDDEN;
        position->x.w.i = position->y.w.i = 1;
        break;
    default:
        break;
    }
    if (beldo_actor_node != NULL) {
        s16 sprite_direction;
        s32 old_direction;
        view_angle = g_game_work.view.camera_rotation.parts.viewAngle;
        direction = NEAREST_DIRECTION((s32)view_angle + beldo_actor->creature.facing);
        old_direction = actor->sprite_direction;
        sprite_direction = direction;
        if (old_direction != sprite_direction) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite, facing_frames[sprite_direction], sprite->frame_index);
            actor->sprite_direction = direction;
        }
        advance_sprite_animation_and_textures(sprite);
    }
}
