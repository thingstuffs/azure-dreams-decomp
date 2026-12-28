#include "shared/actor_status_ids.h"
#include "dungeon/actor/movement_path_g00371.h"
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
void *turn_actor_into_frog(ActorRecord *body)
{
    SpriteFrameState *child;
    PlayerRecord *player;
    void *entity_arg;
    ObjectNodeHeader *parent;
    ActorRecord *object;
    s32 frame_index;

    entity_arg = body;
    parent = NODE_HEADER(body);
    if (g_dungeon_status.pending_display_owner == parent) {
        g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(parent);
    }

    child = parent->sprite;
    if (body->creature.species == 0) {
        clear_player_linked_action_flags();
        child->flags |= SPRITE_OFFSCREEN;
        child->clut = 0;
        child->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        return body;
    } else {
        if (body->creature.species == MONSTER_TYRANT) {
            end_actor_status_effects(body, STATUS_GO_WILD);
        }

        if ((body->creature.species == MONSTER_PULUNPA) &&
            (body->action_data.bytes[3] != 0) &&
            (body->tail.scratch.pulunpa.recalled_slot_plus_one != 0)) {
            player = (PlayerRecord *)dungeon_player_actor;
            player->familiar_slot_state[body->tail.scratch.pulunpa.recalled_slot_plus_one - 1] = 1;
        }
        object = NODE_BODY(parent);
        bzero(&object->action_callback, 0x24);

        object->tail.scratch.common.unk_AC.address = parent->update_callback;
        parent->update_callback = update_actor_movement_and_contact;
        *(u32 *)&parent->update_callback &= ~NODE_CALLBACK_RUNS;
        object->tail.scratch.common.unk_A8 = body->creature.species;
        body->creature.species = MONSTER_FROG;
        object->action_id = ACTOR_STATE_NONE;
        object->route_room = -1;
        object->action_callback.handler = update_idle_actor_turn;
        child->frameTable = actor_action_frames;

        frame_index = (g_game_work.view.camera_rotation.parts.viewAngle + body->creature.facing + ANGLE_STEP / 2) >> 7;
        select_record_entry_and_value(child,
                      actor_action_frames[(frame_index >> 2) & DIRECTION_MASK], 0);
        object->action_work.parts.ticks = 0x14;
        child->flags |= SPRITE_OFFSCREEN;
        child->clut = 0;
        child->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        return body;
    }
}
