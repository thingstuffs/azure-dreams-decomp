#include "frontend/settings/title_and_settings_callbacks.h"
#include "common.h"
#include "frontend/libcard.h"

#include "slus/resource_transition_task.h"
#include "frontend/card.h"

/* If the resource transition starts, installs the update that brings back the title menu once it is done. */
void start_title_menu_after_transition(void *body) {
    ObjectNodeHeader *object;

    object = NODE_HEADER(body);
    if (create_resource_transition_for_descriptor_check(object) != NULL) {
        object->update_callback = create_title_menu_when_task_done;
    }
}
