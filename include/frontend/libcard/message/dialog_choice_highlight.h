#ifndef FRONTEND_LIBCARD_MESSAGE_DIALOG_CHOICE_HIGHLIGHT_H
#define FRONTEND_LIBCARD_MESSAGE_DIALOG_CHOICE_HIGHLIGHT_H
/* Build a solid 19-pixel-high highlight eight pixels wide per glyph plus four pixels, and return the next packet. */

#include "common.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

#include "frontend/libcard/message_dialog.h"
#include "slus.h"
#include "engine/text.h"

ColorCommand *card_boot_build_choice_highlight_packet(CardMessageDialogBody *dialog, ColorCommand *packet,
                                                      s32 glyph_count);

#endif
