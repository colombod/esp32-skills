#ifndef WAVESHARE_AMOLED_PCM_QUEUE_H
#define WAVESHARE_AMOLED_PCM_QUEUE_H

#include <stdint.h>

/* Pure admission decision. The caller owns synchronization and copying. */
static inline uint32_t pcm_next_used(uint32_t capacity, uint32_t used, uint32_t incoming)
{
    if (used > capacity || incoming > capacity - used) {
        return used;
    }
    return used + incoming;
}

#endif
