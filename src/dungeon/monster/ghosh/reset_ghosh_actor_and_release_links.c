
struct ObjectNodeHeader;
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/monster/ghosh_frames.h"
#include "shared/game_state.h"
#include "shared/action_log_codes.h"

/* Resets the Ghosh actor action and animation, updates system flags, and relinks up to two attached
 * objects. */
void reset_ghosh_actor_and_release_links(ActorRecord *unused_body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *unused_actor)
{
    s32 i;
    void *object;
    ActorRecord *base;
    SpriteFrameState *linked;

    create_fade_message_effect();
    base = NODE_BODY(ghosh_actor_node);
    linked = ghosh_actor_node->sprite;
    base->action_flags &= 0x7FFF;
    GAME_STATE->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    reset_timed_sequence_data();
    base->tail.scratch.ghosh.phase = 1;
    base->tail.scratch.ghosh.script_active = 0;
    if (linked->frameTable != ghosh_frame_set_4) {
        linked->frameTable = ghosh_frame_set_4;
        select_sprite_entry(linked,
            ghosh_frame_set_4[VIEW_DIRECTION(base->facing)],
            0);
    }

    for (i = 0; i < 2; i++) {
        object = dungeon_actor_ring_anchor->tail.player.familiars[i];
        if (object != 0) {
            insert_node_before_primary_actor(NODE_HEADER(object));
        }
    }
}
