#include "dungeon/player/saved_held_item_data.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "slus.h"
#include "dungeon/data.h"
#include "dungeon/player/held_item_kind_data.h"

#include "dungeon/player/input.h"
#include "shared/actor_status_flags.h"

/* Advances an actor's timed animation state and selects its next behavior. */
void update_player_landing_recovery(PlayerRecord *player, ObjectPosition *action, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 state_or_ticks;
    u16 sprite_flags;
    s32 state;
    s32 saved_status;
    s32 entity_flags;
    s32 object_flags;
    ActorRecord *linked_object;

    state = player->actor.action_phase;
    switch (state) {
    case 0:
        if (!(player->actor.unk_A0.parts.high & 0x10)) {
            return;
        }
        action->velocity_z.v = 0;
        if ((entity->ground_height - entity->unk_8A) >= 0x41) {
            initialize_timed_motion_step(8, 0x10);
            if (entity->flags1C & ACTOR_CARRYING) {
                linked_object = player->unk_124;
                saved_status = *(s32 *)&held_item_record;
                object_flags = linked_object->flags1C;
                *(s32 *)&held_item_record = 0;
                linked_object->flags1C = object_flags & ACTOR_LIFTED_CLEAR_MASK;
                entity_flags = entity->flags1C;
                saved_held_item_word = saved_status;
                entity->flags1C = entity_flags & ACTOR_CARRYING_CLEAR_MASK;
            }
            state_or_ticks = 0xC;
            player->actor.action_timer = state_or_ticks;
        } else {
            player->actor.action_timer = 1U;
        }
        player->actor.action_phase = (u8)(player->actor.action_phase + 1);
                /* fall through */
    case 1:
        if (entity->flags1C & ACTOR_CARRYING) {
            player->actor.unk_8C.handler = handle_carrying_player_input;
            return;
        }
        sprite->frameTable = player_landing_frame_set;
        set_sprite_animation_frame(sprite,
            player_landing_frame_set[VIEW_DIRECTION(entity->facing)],
            0, 1);
        sprite->flags = (u16)(sprite->flags | SPRITE_ANIM_PAUSED);
        player->actor.action_phase = (u8)(player->actor.action_phase + 1);
        return;

    case 2:
        state_or_ticks = player->actor.action_timer - 1;
        player->actor.action_timer = state_or_ticks;
        if ((state_or_ticks << 0x10) > 0) {
            return;
        }
        sprite_flags = sprite->flags;
        sprite->flags = (u16)(sprite_flags & ~SPRITE_ANIM_PAUSED);
        if ((sprite_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) != 0 || (has_action_input_without_modifier() != 0)) {
            player->actor.unk_8C.handler = handle_player_input;
        }
        return;
    }
}
