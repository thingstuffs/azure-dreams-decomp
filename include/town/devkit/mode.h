#ifndef TOWN_DEVKIT_MODE_H
#define TOWN_DEVKIT_MODE_H

#include "common.h"
#include "town/devkit/runtime_callback_owner_data.h"

/* The four-byte key of a lookup in the host's service table. */
typedef struct DevkitLookupKey {
    u8 bytes[4];
} DevkitLookupKey;

/* Two of the seven variable words behind the script of an image (0x12EC to 0x1304), linked at 0x12F0 and 0x12F4. Like
 * every address in the script they count from the start of the image, so their users add the load address
 * (OvWork.image_base). */
extern s32 script_overlay_kind;
extern s32 script_overlay_mode;
extern DevkitLookupKey devkit_kind_lookup_key;

void set_overlay_mode_to_nine(void);

#endif
