#include "dungeon/actor/lifecycle.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/node.h"
#include "dungeon/actor/object.h"
#include "shared/sprite_frame_state.h"



#include "dungeon/data.h"


/* Resets object state, runs object setup, and updates property and status flags. */
void begin_actor_fade_draw(ActorRecord *object_state, ObjectPosition *unused_position, struct SpriteFrameState *properties, ActorRecord *status) {
    void *object;

    object_state->action_id = 0x13;
    object_state->action_phase = 0;
    object_state->unk_8C.handler = 0;
    properties->flags = (u16)(properties->flags & ~SPRITE_ANIM_PAUSED);
    object_state->action_timer = 0;
    object = NODE_HEADER(object_state);
    g_dungeon_status.activity_counts.parts.pending_action_count = (u16)(g_dungeon_status.activity_counts.parts.pending_action_count + 1);
    unlink_node(object);
    register_node(object, actor_fade_draw_address);
    properties->color.c.code = 0;
    properties->color.c.b = 0;
    properties->color.c.g = 0;
    properties->color.c.r = 0;
    properties->tpage_abr = 0x20;
    properties->clut = (u16)(properties->clut - 0x80);
    status->flags1C = (s32)(status->flags1C | 0x10000000);
}
