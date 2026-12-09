#ifndef AUDIO_STREAM_H
#define AUDIO_STREAM_H

#include <stdint.h>

typedef struct {
    uint32_t index;
    uint32_t generation;
} AudioStreamHandle;

#define AUDIO_STREAM_HANDLE_INVALID \
    ((AudioStreamHandle){0, 0})

typedef void (*AudioStreamProcessor)(
    void *user_data,
    void *buffer,
    unsigned int frames
);

typedef struct {
    unsigned int sample_rate;
    unsigned int sample_size;
    unsigned int channels;

    AudioStreamProcessor processor;
    void *user_data;
} AudioStreamData;

#endif // AUDIO_STREAM_H
