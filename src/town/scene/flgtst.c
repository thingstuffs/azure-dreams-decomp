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

/* The loaded image as flgtst calls it: its first word is the address of the routine that takes the packet. */
typedef struct SceneFlagTestImage {
    void (*run)(struct SceneFlagTestCall *call);
} SceneFlagTestImage;

typedef struct SceneFlagTestCall {
    SceneFlagTestImage *image;
    s32 descriptor;
    s32 pad8;
    s32 padC;
    s32 mode;
    s32 pad14;
    s32 data0;
    s32 data1;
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

    packet.image = (SceneFlagTestImage *)LOADED_IMAGE_BASE;
    packet.descriptor = (unsigned long)GAME_STATE->event_flags;
    packet.variables = controller->variables;
    packet.data0 = (s32)scene_flag_test_packet_data;
    packet.handler_arg0 = handler_arg0;
    packet.handler_arg1 = handler_arg1;
    packet.handler_arg2 = handler_arg2;
    packet.handler_arg3 = handler_arg3;
    packet.mode = town_map_variant;
    packet.data1 = (s32)town_object_callbacks;
    packet.service_handlers = controller->service_handlers;
    packet.variable_addresses = controller->variable_addresses;
    packet.image->run(&packet);
}
