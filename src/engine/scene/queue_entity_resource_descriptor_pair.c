#include "common.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "slus.h"
#include "engine/cd_commands.h"

/* Queue the sprite metadata read and the sprite image read for one resource ID. */
void queue_entity_resource_descriptor_pair(struct SpriteBundle *metadata, struct SpriteSheetImage *image,
                                           u16 resource_id) {
    Control_CD(CdlReadN, build_sprite_metadata_read_descriptor(resource_id, metadata), NULL);
    Control_CD(CdlReadN, build_sprite_image_read_descriptor(resource_id, image), NULL);
}
