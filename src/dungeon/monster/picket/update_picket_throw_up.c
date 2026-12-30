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
void update_picket_throw_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *entity) {
    u8 *facing_frames;
    void *entity_arg;
    s16 ticks_left;

    switch (body->action_phase) {
    case PICKET_THROW_UP_BEGIN:
        play_sound_if_enabled(AUDIO_PUT_DOWN);
        body->action_timer = 10;
        create_picket_held_item_sprite(position, animation, entity);
        entity->creature.carried_item.subtype = 0;
        entity->creature.carried_item.kind = ITEM_KIND_NONE;
        body->action_phase++;
    /* fallthrough */
    case PICKET_THROW_UP_HOLD:
        break;
    default:
        return;
    }

    if (!(animation->flags & SPRITE_OFFSCREEN)) {
        ticks_left = body->action_timer--;
        if (ticks_left > 0) {
            return;
        }
    }

    entity_arg = entity;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    animation->frameTable = picket_direction_frames;
    spend_actor_mp(entity_arg, MP_POINTS(2));
    facing_frames = animation->frameTable;
    select_sprite_entry(animation,
        facing_frames[VIEW_DIRECTION(entity->creature.facing)],
        0);
    body->action_callback.handler = update_picket_behavior;
    advance_status_timers(entity);
    entity->creature.pending_turn_updates = 0;
    entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
}
