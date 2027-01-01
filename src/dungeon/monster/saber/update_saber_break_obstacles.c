#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/object.h"

#include "dungeon/monster/saber.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Saber attacks actors and breaks walls and rocks within reach on the tile ahead. The base cost is 4 MP. */
void update_saber_break_obstacles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    EffectDirectionOffsets offsets = saber_direction_tile_offsets;
    s32 target_y_or_x_offset;

    switch (body->action_phase) {
    case ACTOR_BREAK_OBSTACLES_BEGIN:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_timer = 20;
        body->action_phase++;
        break;

    case ACTOR_BREAK_OBSTACLES_STRIKE:
        if (((--body->action_timer) == 18) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SignedPair16 *offset;
            s32 height;
            s32 x_sum;
            s32 tile_x;
            s32 y_offset;

            sprite->flags |= SPRITE_ANIM_PAUSED;
            height = position->z.w.i;
            tile_x = sprite->tile_x;
            offset = &offsets.entries[FACING_DIRECTION(actor->creature.facing)];
            x_sum = tile_x + offset->x;
            y_offset = offset->y;
            x_sum &= 0xFFFF;
            target_y_or_x_offset = sprite->tile_y + y_offset;
            prepare_attack_on_actors_on_tile(actor, x_sum, target_y_or_x_offset & 0xFFFF, height);
        }
        if ((body->action_timer == 10) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SWING_WEAPON);
        }
        if ((body->action_timer == 9) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SignedPair16 *offset;
            u16 angle;
            s32 height;
            s32 tile_x;
            s32 x_sum;
            s32 y_offset;

            angle = actor->creature.facing;
            offset = offsets.entries + FACING_DIRECTION(angle);
            height = position->z.w.i;
            tile_x = sprite->tile_x;
            target_y_or_x_offset = offset->x;
            x_sum = tile_x + target_y_or_x_offset;
            y_offset = offset->y;
            target_y_or_x_offset = sprite->tile_y + y_offset;
            strike_actors_and_obstacles_on_tile(actor, x_sum & 0xFFFF, target_y_or_x_offset & 0xFFFF, height);
        }
        if ((body->action_timer <= 0) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 0;
            body->action_phase++;
        }
        break;

    case ACTOR_BREAK_OBSTACLES_PLAY_OUT:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position,
                                           sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != saber_direction_frames) {
                u8 *facing_frames;

                sprite->frameTable = saber_direction_frames;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                facing_frames = sprite->frameTable;
                select_sprite_entry(sprite,
                                    facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                                    0);
                body->action_phase++;
            }
        }
        break;

    case ACTOR_BREAK_OBSTACLES_FINISH:
        spend_actor_mp(actor, MP_POINTS(4));
        body->action_callback.handler = saber_behavior_entry;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;
    }
}
