#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/object.h"


#include "dungeon/monster/saber.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "shared/actor_action_flags.h"





/* Advances a timed directional action, triggers its effects, and resets the actor state. */
void advance_directional_effect_action(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    EffectDirectionOffsets offsets = saber_direction_tile_offsets;
    s32 coord_value;

    switch (action->action_phase) {
    case 0:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        action->action_timer = 0x14;
        action->action_phase++;
        break;

    case 1:
        if (((--action->action_timer) == 0x12) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SignedPair16 *offset;
            u16 flags;
            s32 height;
            s32 x_sum;
            s32 tile_x;
            s32 x_offset;
            s32 y_offset;
            ActorRecord *effect_actor;

            flags = sprite->flags;
            effect_actor = actor;
            sprite->flags = flags | SPRITE_ANIM_PAUSED;
            height = motion->z.w.i;
            tile_x = sprite->tile_x;
            offset = &offsets.entries[(actor->facing >> 9) & 7];
            x_offset = offset->x;
            x_sum = tile_x + x_offset;
            y_offset = offset->y;
            x_sum = x_sum & 0xFFFF;
            coord_value = sprite->tile_y + y_offset;
            saber_attack_actors_on_target_tile(effect_actor, x_sum, coord_value & 0xFFFF, height);
        }
        if ((action->action_timer == 0x0A) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x605);
        }
        if ((action->action_timer == 9) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SignedPair16 *offset;
            u16 angle;
            s32 height;
            s32 tile_x;
            s32 x;
            s32 x_sum;
            s32 y_offset;

            angle = actor->facing;
            offset = offsets.entries + ((angle >> 9) & 7);
            height = motion->z.w.i;
            tile_x = sprite->tile_x;
            coord_value = offset->x;
            x_sum = tile_x + coord_value;
            y_offset = offset->y;
            coord_value = sprite->tile_y + y_offset;
            x = x_sum & 0xFFFF;
            resolve_saber_hits_on_target_tile(actor, x, coord_value & 0xFFFF, height);
        }
        if ((action->action_timer <= 0) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            action->action_timer = 0;
            action->action_phase++;
        }
        break;

    case 2:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion,
                sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != saber_direction_frames) {
                u8 *facing_frames;

                sprite->frameTable = saber_direction_frames;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                facing_frames = sprite->frameTable;
                select_sprite_entry(sprite,
                    facing_frames[VIEW_DIRECTION(actor->facing)],
                    0);
                action->action_phase++;
            }
        }
        break;

    case 3:
        spend_actor_mp(actor, 0x400);
        action->unk_8C.handler = saber_behavior_entry;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;
    }
}
