#include "common.h"

#include "engine/cd.h"
#include "engine/scene.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/* Read the movie overlay code (the first read descriptor) from disc once and mark it loaded. */
void load_movie_overlay_once(void) {
    if (movie_overlay_loaded == 0) {
        Control_CD(CdlReadN, &resource_read_descriptors, NULL);
        drain_cd_command_queue();
        movie_overlay_loaded = 1;
    }
}
