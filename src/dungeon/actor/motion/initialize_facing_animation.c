#include "dungeon/player/actor_sprite_sources.h"
#include "common.h"
#include "slus.h"
#include "shared/game_work.h"
#include "dungeon/actor/motion.h"
#include "dungeon/system.h"

struct Dst;
struct Elem;

/* Initializes actor state and selects an animation from the adjusted facing angle. */
void initialize_facing_animation(ActorRecord *actor, ObjectPosition *unused, SpriteFrameState *anim,
                                 ActorRecord *facing_source) {
    actor->action_id = 0x38;
    actor->action_phase = 0;
    actor->unk_8C.handler = 0;
    anim->frameTable = actor_alternate_frames;
    select_record_entry_and_value(anim,
        actor_alternate_frames[((g_game_work.view.camera_rotation.parts.viewAngle + facing_source->facing + 0x100) >> 9) & 7], 0);
    play_sound_if_enabled(0x50A);
    actor->action_timer = 2;
    actor->unk_A0.parts.high = (u16) (actor->unk_A0.parts.high & 0xFFEF);
}
