#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/ghosh.h"


/* Advances the object's counter and switches its script when the dungeon is ready. */
void resume_ghosh_action_when_idle(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    u8 previous_count;
    u8 count;

    previous_count = body->action_phase;
    count = previous_count + 1;
    body->action_phase = count;

    if (count == 1) {
        s32 state_code = (s32)g_dungeon_status.pending_display_owner;

        if (state_code == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = state_code & ~DISPLAY_OWNER_BUSY;
            return;
        }
    } else if (count >= 5) {

        body->action_phase = previous_count;
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) {
            create_scene_brighten_effect();
            body->tail.scratch.ghosh.progress.parts.mode = 1;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase = 0;
            body->action_callback.handler = update_main_actor_action_and_facing;
        }
    }
}
