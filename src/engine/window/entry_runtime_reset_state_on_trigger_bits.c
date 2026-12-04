#include "common.h"

#include "records/Rec_func_80036210_arg0.h"

#include "records/Rec_D_80081FDC.h"
#include "engine/window.h"
#include "slus/data.h"


typedef struct S_80036210_2 {
    u8 pad_00[0x80];
    void *unk_80;
} S_80036210_2;   /* create_window_cursor_and_install_reset uses the message object's linked state to initialize the cursor. */

/* Initialize the object's runtime state and set its next handler. */
void create_window_cursor_and_install_reset(Rec_func_80036210_arg0 *object) {
    create_cursor_object(&triggered_cursor_node_storage, &triggered_cursor_record_storage, object, 0,
        ((S_80036210_2 *)(object->unk_74))->unk_80);
    object->unk_4C = 0;
    object->unk_68 = &reset_state_on_button_press;
}
