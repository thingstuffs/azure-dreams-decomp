#include "common.h"
#include "frontend/libcard/card_chooser.h"

void card_dev_set_chooser_request_and_mode(CardChooserBody *menu, ObjectNodeHeader *request, s32 mode) {
    menu->request = request;
    menu->mode = mode;
}
