#include "dungeon/player.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "records/Rec_D_80082E80.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"

/* Initialize the action state and select the actor's directional sprite. */
void begin_player_jump(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor) {
    state->action_id = 0x1A;
    state->action_phase = 0;
    state->unk_8C.handler = 0;
    if (actor->flags1C & ACTOR_CARRYING) {
        sprite->flags |= SPRITE_ANIM_ENDED;
    } else {
        sprite->frameTable = actor_attack_frames;
        set_sprite_animation_frame(sprite, actor_attack_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
    }
    play_sound_if_enabled(0x50A);
    state->action_timer = 0;
    state->unk_A0.parts.high = (u16)(state->unk_A0.parts.high & 0xFFEF);
}
