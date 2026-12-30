#include "dungeon/effect.h"
#include "dungeon/item.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/action_log_codes.h"
#include "dungeon/player/action_handlers_data.h"

void begin_player_familiar_fusion(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                  ActorRecord *actor) {
    body->action_id = PLAYER_STATE_FUSE_FAMILIARS;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    clear_player_linked_action_flags();

    g_dungeon_status.active_actor = NODE_HEADER(body);
    start_camera_tracking_if_near(g_dungeon_status.active_actor, NODE_HEADER(body)->position, CAMERA_FOLLOW_FRAMES,
                                  CAMERA_FOLLOW_DEPTH);
    append_packed_action_record(actor, LOG_ACTION_FUSE_FAMILIARS, 0, 0);
}
