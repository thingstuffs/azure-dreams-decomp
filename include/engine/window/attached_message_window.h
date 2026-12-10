#ifndef ENGINE_WINDOW_ATTACHED_MESSAGE_WINDOW_H
#define ENGINE_WINDOW_ATTACHED_MESSAGE_WINDOW_H
#include "common.h"
#include "engine/window/cursor_body.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"


/* Body of the attached message window node initialize_attached_message_window_node makes; its handler slot runs
 * install_speaker_name_plate_handler, display_speaker_name_plate and the grow and shrink handlers, which the
 * node update dispatch_window_fade_and_update_extents calls with the node position and sprite. */
typedef struct AttachedMessageWindowBody {
    WindowRenderPrefix render;
    u8 pad_0C[8];
    s32 initial_state_14;
    s32 initial_state_18;
    u8 pad_1C[0x28];
    void *parent_window;
    u8 active;
    u8 pad_49;
    s16 object_id;
    u8 pad_4C[0x18];
    /* 0x64 */ s16 counter;
    /* 0x66 */ u8 pad_66[2];
    void (*handler)();
    u8 pad_6C[8];
    void *owner;
    u8 unk_78;
} AttachedMessageWindowBody;
void shrink_window_and_signal_linked_record(AttachedMessageWindowBody *state, ObjectPosition *position, void *unused_data);
#endif
