#include "common.h"
#include "engine/audio/spu.h"
#include "engine/audio/spu/event_service_data.h"
#include "sdk/libapi.h"
#include "slus.h"
#include "slus/sound_streaming_transfer.h"
#include "slus/sound_dma_lifecycle.h"


/* Shuts down SPU event/callback state when the SPU service flag is active. */
void SpuQuit(void)
{
    if (spu_event_service_active == 1) {
        spu_event_service_active = 0;
        EnterCriticalSection();
        {
            void (*null_callback)(void) = 0;

            spu_transfer_callback = 0;
            D_80079994 = 0;
            set_dma_channel_4_callback(null_callback);
        }
        CloseEvent(spu_transfer_event_handle);
        DisableEvent(spu_transfer_event_handle);
        ExitCriticalSection();
    }
}
