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
#include "dungeon/player/action_handlers_data.h"

/* The player's landing from a fall: a drop of more than 64 units makes the player let go of anything carried and
 * recover longer. */
void update_player_landing_recovery(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                    ActorRecord *entity) {
    u16 recovery_ticks;
    u16 sprite_flags;
    s32 held_item_word;
    s32 entity_flags;
    s32 object_flags;
    ActorRecord *linked_object;

    switch (player->actor.action_phase) {
    case PLAYER_LANDING_TOUCH_DOWN:
        if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
            return;
        }
        motion->velocity_z.v = 0;
        if ((entity->creature.ground_height - entity->creature.action_param) >= 0x41) {
            start_camera_shake(8, 0x10);
            if (entity->creature.state_flags & ACTOR_CARRYING) {
                linked_object = player->carried_or_pushed_object;
                held_item_word = *(s32 *)&held_item_record;
                object_flags = linked_object->creature.state_flags;
                CLEAR_ITEM_ENTRY(&held_item_record);
                linked_object->creature.state_flags = object_flags & ~ACTOR_LIFTED;
                entity_flags = entity->creature.state_flags;
                *(s32 *)&saved_held_item = held_item_word;
                entity->creature.state_flags = entity_flags & ~ACTOR_CARRYING;
            }
            recovery_ticks = 12;
            player->actor.action_timer = recovery_ticks;
        } else {
            player->actor.action_timer = 1;
        }
        player->actor.action_phase++;
                /* fall through */
    case PLAYER_LANDING_START:
        if (entity->creature.state_flags & ACTOR_CARRYING) {
            player->actor.action_callback.player_handler = handle_carrying_player_input;
            return;
        }
        sprite->frameTable = player_landing_direction_frames;
        set_sprite_animation_frame(sprite,
                                   player_landing_direction_frames[VIEW_DIRECTION(entity->creature.facing)],
                                   0, PLAYER_SPRITE_SLOT);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        player->actor.action_phase++;
        return;

    case PLAYER_LANDING_RECOVER:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite_flags = sprite->flags;
        sprite->flags = sprite_flags & ~SPRITE_ANIM_PAUSED;
        if ((sprite_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) != 0 || (has_action_input_without_modifier() != 0)) {
            player->actor.action_callback.player_handler = handle_player_input;
        }
        return;
    }
}
