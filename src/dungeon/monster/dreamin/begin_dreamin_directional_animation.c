#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/dreamin.h"


struct SpriteFrameState;

// Initializes state and configures the context from an eight-way direction lookup.
void begin_dreamin_directional_animation(ActorRecord *body, ObjectPosition *unused, SpriteFrameState *context, ActorRecord *directionSource) {
    body->action_id = 0x10;
    body->action_phase = 0;
    body->unk_A4.halves.low = 8;
    context->frameTable = dreamin_action_16_direction_frames;
    select_sprite_entry(context, dreamin_action_16_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + directionSource->facing + 0x100) >> 9) & 7], 0);
}
