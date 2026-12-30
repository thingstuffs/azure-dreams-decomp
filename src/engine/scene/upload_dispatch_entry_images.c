#include "common.h"
#include "engine/scene.h"
#include "shared/runtime_dispatch.h"
#include "engine/scene/dispatch_image.h"

/* Passes the indexed entry's nested pointer to decode_and_upload_image_array if both pointers exist. */
void upload_dispatch_entry_images(u16 index) {
    DispatchResourceRecord *entry = &dispatch_resource_records[index];
    DispatchEntryHandlers *handlers = entry->handlers;

    if (handlers != NULL) {
        DispatchImage *images = handlers->images;

        if (images != NULL) {
            decode_and_upload_image_array(images);
        }
    }
}
