#ifndef DUNGEON_PLAYER_INPUT_STEPS_H
#define DUNGEON_PLAYER_INPUT_STEPS_H

#include "sdk/abs.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/pad_state.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/menu/state.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/player/motion.h"
#include "engine/graphics.h"
#include "engine/menu.h"
#include "slus.h"

/* Steps of the player's input handlers, with free hands and while carrying. */
enum {
    WAIT_BUTTONS = PAD_TRIANGLE | PAD_CIRCLE
};

static __inline__ void start_player_frames(SpriteFrameState *sprite, u8 *frames,
                                          const ActorRecord *actor) {
    sprite->frameTable = frames;
    set_sprite_animation_frame(sprite, frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                               PLAYER_SPRITE_SLOT);
}

/* During paralysis, holding Square outside playback requests the menu instead of waiting. */
static __inline__ void handle_paralyzed_player(PlayerRecord *player, ObjectPosition *motion,
                                               SpriteFrameState *sprite, ActorRecord *actor,
                                               GameWork *input) {
    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK) && (input->controller.held & PAD_SQUARE)) {
        actor->creature.action_param = MENU_ACTOR_PLAYER;
        dungeon_menu_action_state.argument = MENU_ACTOR_PLAYER;
        begin_player_menu_action(&player->actor, motion, sprite,
                                 &create_animated_selection_menu_owner);
        selected_item_record_alias.subject.item = NULL;
        player->wait_object = NULL;
        player->selected_familiar = NULL;
        return;
    }
    begin_player_wait_turn(&player->actor, motion, sprite, actor);
}

/* Take one octant step. For gaps over half a turn, change the high bits
 * of the current facing so the comparison takes the shorter way around. */
static __inline__ void step_toward_facing(ActorRecord *actor, s16 target_angle) {
    if (abs(actor->creature.facing - target_angle) > ANGLE_HALF_TURN) {
        actor->creature.facing = (target_angle & ~ANGLE_MASK) | (actor->creature.facing & ANGLE_MASK);
    }
    if (target_angle < actor->creature.facing) {
        actor->creature.facing -= ANGLE_STEP;
    } else {
        actor->creature.facing += ANGLE_STEP;
    }
}

static __inline__ s32 logged_familiar_slot(u8 payload) {
    return (payload & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT;
}

#endif
