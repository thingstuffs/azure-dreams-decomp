#include "common.h"
#include "engine/window.h"
#include "records/Rec_func_80036210_arg0.h"
#include "m2c_compat.h"

#include "slus/data.h"

/* Set the object's function pointer to display_speaker_name_plate. */
void install_speaker_name_plate_handler(Rec_func_80036210_arg0 *object) {
    object->unk_68 = &display_speaker_name_plate;
}
