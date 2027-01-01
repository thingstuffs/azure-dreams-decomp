#include "shared/actor_status_ids.h"
#include "dungeon/monster/frog/turns_movement_and_floor_contact.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/monster_ids.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/animation.h"
#include "dungeon/player.h"
#include "sdk/bzero.h"
#include "slus.h"
#include "engine/entity.h"
#include "dungeon/actor/state_ids.h"

/* Turns the actor into a frog, saving a monster's species and update routine. The player instead lets go of what is
 * carried. */
ActorRecord *turn_actor_into_frog(ActorRecord *body) {
    SpriteFrameState *sprite;
    PlayerRecord *player;
    void *entity_arg;
    ObjectNodeHeader *node;
    ActorRecord *object;
    s32 view_sector;

    entity_arg = body;
    node = NODE_HEADER(body);
    if (g_dungeon_status.pending_display_owner == node) {
        g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(node);
    }

    sprite = node->sprite;
    if (body->creature.species == MONSTER_PLAYER) {
        clear_player_linked_action_flags();
        sprite->flags |= SPRITE_OFFSCREEN;
        sprite->clut = 0;
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        return body;
    } else {
        if (body->creature.species == MONSTER_TYRANT) {
            end_actor_status_effects(body, STATUS_GO_WILD);
        }

        if ((body->creature.species == MONSTER_PULUNPA) &&
            (body->action_data.pulunpa.alternate_variant != 0) &&
            (body->tail.scratch.pulunpa.recalled_slot_plus_one != 0)) {
            player = dungeon_player_actor;
            player->familiar_slot_state[body->tail.scratch.pulunpa.recalled_slot_plus_one - 1] = COLLAR_AVAILABLE;
        }
        object = NODE_BODY(node);
        bzero(&object->action_callback, 0x24);

        object->tail.scratch.frog.saved_callback = node->update_callback;
        node->update_callback = update_frog_motion_and_facing;
        *(u32 *)&node->update_callback &= ~NODE_CALLBACK_RUNS;
        object->tail.scratch.frog.saved_species = body->creature.species;
        body->creature.species = MONSTER_FROG;
        object->action_id = ACTOR_STATE_NONE;
        object->route_room = ROUTE_ROOM_NONE;
        object->action_callback.handler = update_frog_turn;
        sprite->frameTable = actor_action_frames;

        view_sector = (g_game_work.view.camera_rotation.parts.viewAngle + body->creature.facing + ANGLE_STEP / 2) >> 7;
        select_record_entry_and_value(sprite,
                                      actor_action_frames[(view_sector >> 2) & DIRECTION_MASK], 0);
        object->action_work.parts.ticks = 20;
        sprite->flags |= SPRITE_OFFSCREEN;
        sprite->clut = 0;
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        return body;
    }
}
