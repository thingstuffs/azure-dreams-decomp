#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_trail_views.h"
#include "dungeon/actor/status.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/monster/picket.h"
#include "dungeon/monster/picket_frames.h"
#include "shared/item_ids.h"

/* ActorRecord.action_phase of the action with which Picket throws its carried item out. */
enum PicketThrowUpPhase {
    PICKET_THROW_UP_BEGIN = 0, /* play the sound and create the item sprite */
    /* Wait ten ticks including the starting tick, skip the wait off screen, then spend MP and resume behaviour. */
    PICKET_THROW_UP_HOLD = 1,
};

/* Start a separate item drop and clear Picket's carried item. After the hold, restore its standing frames, charge a
 * base 2 MP and end its turn. */
void update_picket_throw_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *facing_frames;
    ActorRecord *entity_arg;
    s16 ticks_left;

    switch (body->action_phase) {
    case PICKET_THROW_UP_BEGIN:
        play_sound_if_enabled(AUDIO_PUT_DOWN);
        body->action_timer = 10;
        create_picket_held_item_sprite(position, sprite, actor);
        actor->creature.carried_item.subtype = 0;
        actor->creature.carried_item.kind = ITEM_KIND_NONE;
        body->action_phase++;
    /* fallthrough */
    case PICKET_THROW_UP_HOLD:
        break;
    default:
        return;
    }

    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        ticks_left = body->action_timer--;
        if (ticks_left > 0) {
            return;
        }
    }

    entity_arg = actor;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    sprite->frameTable = picket_direction_frames;
    spend_actor_mp(entity_arg, MP_POINTS(2));
    facing_frames = sprite->frameTable;
    select_sprite_entry(sprite,
                        facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                        0);
    body->action_callback.handler = update_picket_turn;
    advance_status_timers(actor);
    actor->creature.pending_turn_updates = 0;
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
}
