#include "common.h"

#include "records/Rec_D_80081FDC.h"
#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus/data.h"

/* Initialize the object's runtime state and set its next handler. */
void create_window_cursor_and_install_reset(WindowOverlayBody *object) {
    create_cursor_object(&triggered_cursor_node_storage, &triggered_cursor_record_storage, object, 0,
        object->message->controller);
    object->state = 0;
    object->handler = &reset_state_on_button_press;
}
