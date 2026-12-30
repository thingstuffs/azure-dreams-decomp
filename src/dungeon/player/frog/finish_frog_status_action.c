#include "dungeon/player/actor_sprite_sources.h"
#include "shared/actor_status_ids.h"
#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/position.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor.h"
#include "engine/entity.h"

/* Apply the pending HP change; when the animation ends (or off screen), give control back, or at 0 HP end the frog
 * form instead. */
void finish_frog_status_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    ObjectNodeHeader *owner_node;

    if (body->action_phase == 0) {
        apply_actor_hp_delta(actor);
        body->action_phase++;
    }

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        sprite->frameTable = player_frog_direction_frames;
        select_record_entry_and_value(
            sprite,
            player_frog_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
            0);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }

        if (actor->creature.hp == 0) {
            actor->creature.hp = 0;
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            end_actor_status_effects(actor, STATUS_FROG);
            begin_player_defeat(body, position, sprite, actor);
            return;
        }

        body->action_timer = 8;
        body->action_callback.player_handler = update_actor_commands_and_facing;
    }
}
