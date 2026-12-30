#include "shared/audio_commands.h"
#include "engine/message.h"
#include "engine/script.h"
#include "engine/script/vm.h"
#include "slus.h"
#include "slus/runtime_directory.h"

/* Opcode 0x01: End of message: unless in SCENE_CATEGORY_DUNGEON, rewind while the sound status is SOUND_STATUS_STARTING, then send SD_Call(AUDIO_FADE_CD); park the window. */
void script_end_message(MessageWindow *window) {
    if (runtime_dispatch_mode_alias[0] != SCENE_CATEGORY_DUNGEON) {
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
            SD_Call(AUDIO_FADE_CD);
        } else {
            window->message_handler = NULL;
            window->cursor--;
            return;
        }
    }
    window->message_handler = noop_runtime_record_idle;
}
