#include "town/data.h"
#include "common.h"
#include "town/menu/window.h"
#include "town/scene.h"
#include "town/map/variant_data.h"
#include "engine/message/data.h"
#include "engine/message.h"
#include "shared/game_state.h"
#include "shared/town_scene_image.h"



struct SceneFlagTestCall;

/* A draft scene program: its first word is the address of its routine that takes the packet. Five of the 25 disc
 * records in draft_scene_records begin like this; the other 20 hold script only. The programs are linked at
 * 0x80700000, above the memory of the console, but the CD queue reads each record to LOADED_IMAGE_BASE and nowhere
 * else. initialize_town_resource_context then stores the town state over the first word. So the call cannot work in
 * the released game, and no shipped script makes it. This is read from the code and the disc, not seen in a run. */
typedef struct FlagTestProgram {
    void (*run)(struct SceneFlagTestCall *call);
} FlagTestProgram;

#define FLAG_TEST_PROGRAM ((FlagTestProgram *)LOADED_IMAGE_BASE)

typedef struct SceneFlagTestCall {
    FlagTestProgram *program;
    u32 *event_flags;
    s32 pad8;
    s32 padC;
    s32 mode;
    s32 pad14;
    CdReadCommand *draft_records; /* 25, one for each draft scene */
    TownObjectCallback *object_callbacks;
    ScriptNative *service_handlers;
    void **variable_addresses;
    s32 *variables;
    s32 handler_arg0;
    s32 handler_arg1;
    s32 handler_arg2;
    s32 handler_arg3;
} SceneFlagTestCall;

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
