#include "town/data.h"
#include "common.h"
#include "town/menu/window.h"
#include "town/scene.h"
#include "town/map/variant_data.h"
#include "engine/message/data.h"
#include "engine/message.h"
#include "shared/game_state.h"
#include "shared/town_scene_image.h"
#include "town/scene/flags/indexed_flag_data.h"

#define FLAG_TEST_PROGRAM ((FlagTestProgram *)LOADED_IMAGE_BASE)

/* flgtst: dispatches a packet containing the handler arguments and current global state. */
void flgtst(s32 handler_arg0, s32 handler_arg1, s32 handler_arg2, s32 handler_arg3) {
    SceneFlagTestCall packet;
    ScriptController *controller = &runtime_script_state;

    packet.program = FLAG_TEST_PROGRAM;
    packet.event_flags = GAME_STATE->event_flags;
    packet.variables = controller->variables;
    packet.draft_records = draft_scene_records;
    packet.handler_arg0 = handler_arg0;
    packet.handler_arg1 = handler_arg1;
    packet.handler_arg2 = handler_arg2;
    packet.handler_arg3 = handler_arg3;
    packet.mode = town_map_variant;
    packet.object_callbacks = town_object_callbacks;
    packet.service_handlers = controller->service_handlers;
    packet.variable_addresses = controller->variable_addresses;
    packet.program->run(&packet);
}
