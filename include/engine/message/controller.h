#ifndef ENGINE_MESSAGE_CONTROLLER_H
#define ENGINE_MESSAGE_CONTROLLER_H
#include "common.h"
#include "engine/object/runtime_linked_node.h"
#include "sdk/libgpu_types.h"
#include "shared/town_pointees.h"

/* A routine the script bytes install (opcode 0x4C by address, the service tables of opcodes 0x2E and
 * 0x2F): called with script variables 0-3, its result goes to variable 15. */
typedef s32 (*ScriptNative)(s32, s32, s32, s32);

typedef struct ScriptController ScriptController;
typedef struct MessageWindow MessageWindow;

typedef void (*MessageWindowHandler)(MessageWindow *);

typedef struct ScriptReturnStack {
    u8 *addresses[16];
    u8 **next;
} ScriptReturnStack;

enum MessageTextAdvance {
    MESSAGE_TEXT_PACED = 0,
    MESSAGE_TEXT_HELD_SKIP = 1,
    MESSAGE_TEXT_INSTANT = 2
};

struct MessageWindow {
    RECT texture_rect;
    s16 x_offset;
    s16 scroll_offset;
    s16 width;
    s16 height;
    MessageWindowHandler message_handler;
    u8 pad14[4];
    s16 countdown;
    u8 pad1A[2];
    u8 *cursor;
    s16 column;
    s16 row;
    u8 column_count;
    u8 row_count;
    u8 choice_count; /* number of choices the window overlay's menu handlers cycle through */
    u8 choice_selection; /* the choice a menu handler confirmed, choice_count when a timed menu ran out */
    s8 text_speed;
    u8 pad29;
    u8 spacing;
    u8 pad2B[3];
    u8 text_advance_mode; /* enum MessageTextAdvance */
    u8 entry_index;
    s16 wait_flag; /* the event flag opcode 0x13 waits for */
    s8 service_index;
    s8 service_entry;
    u32 last_service_result;
    u8 pad38[4];
    ScriptReturnStack returns;
    ScriptController *controller;
    s8 advance_requested; /* set by the window overlay's menu handlers when the button prompt or the menu has closed */
    s8 active;
    u8 previous_active;
    s8 skip_disabled;
    u8 loop_counter; /* opcode 0x54 sets it, opcode 0x55 counts it down */
    s8 motion_timer;
};

struct ScriptController {
    u8 reset_requested;
    u8 speaker_id;
    u8 window_mode;
    s8 text_speed;
    s8 previous_text_speed;
    u8 pad05[3];
    RuntimeLinkedNode object_list;
    u8 decimal_text[21]; /* Ten fullwidth digits and the terminator. */
    u8 pad29[0x0B];
    u8 *pending_script;
    u8 *script_start;
    u8 cd_cue_param;
    u8 field3D;
    u8 pad3E[2];
    ScriptNative *service_handlers;
    s32 **variable_addresses;
    ScriptVariableBlock script_data;
    MessageWindow window;
};

/* ScriptController.script_data.variables reserves a slot for the result of a script operation. */
#define SCRIPT_RESULT_SLOT 15 /* Store the return value of a call or the result of a subtraction */

typedef struct MessageWindowLinks {
    MessageWindow *window;
    ScriptController *controller;
} MessageWindowLinks;

/* The shop writes its selection and decision into ScriptController.script_data.variables on closing. */
enum ShopScriptVariable {
    SHOP_SELECTION_VARIABLE = 13, /* Return the highlighted item index to the script */
    SHOP_RESULT_VARIABLE = 14, /* Report cancellation or acceptance to the script when the shop closes */
};

#endif
