#include "common.h"
#include "dungeon/effect/sprite.h"
#include "shared/entity.h"
#include "dungeon/effect/screen.h"



#include "dungeon/actor.h"
#include "dungeon/effect.h"

/* Adds 0x200 to the object's unk_64 and runs callbacks when its mode-2 check returns zero. */
void add_hp_delta_and_show_popup(ActorRecord *target, s32 unused, ActorRecord *source) {
    if (try_trigger_target_record_effect(target, 2, source) == 0) {
        target->hp_delta += 0x200;
        cap_pending_actor_value_delta(target);
        create_actor_value_popup(0x8004, target, target->hp_delta, 1);
        apply_clamped_actor_value_delta(target);
    }
}
