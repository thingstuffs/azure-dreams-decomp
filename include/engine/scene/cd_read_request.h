#ifndef ENGINE_SCENE_CD_READ_REQUEST_H
#define ENGINE_SCENE_CD_READ_REQUEST_H

#include "common.h"

/* pack_tagged_resource_descriptor writes two consecutive words for
 * command 6. The first combines sector count and destination. */
enum {
    CD_READ_PACKED_TARGET,
    CD_READ_START_SECTOR
};

typedef struct ResourceChunkRequest {
    s32 words[2];
} ResourceChunkRequest;

#endif
