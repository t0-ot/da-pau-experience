#ifndef AUDIO_BACKEND_H
#define AUDIO_BACKEND_H

#include <stdint.h>
#include <stdbool.h>
#include "engine/audio/audio_stream.h"

typedef struct MusicResource MusicResource;
typedef struct SoundResource SoundResource;
typedef struct AudioStreamResource AudioStreamResource;

typedef enum : uint8_t {
    AUDIO_BACKEND_SUCCESS,
    AUDIO_BACKEND_FILE_NOT_FOUND,
    AUDIO_BACKEND_OUT_OF_MEMORY,
    AUDIO_BACKEND_FAILURE
} AudioBackendResult;

/* -------------------------------------------------- */
/* Procedural Audio Related Func                      */
/* -------------------------------------------------- */
AudioBackendResult audio_backend_create_stream(AudioStreamData stream_data, AudioStreamResource **out_resource);
void audio_backend_play_stream(const AudioStreamResource *resource);
void audio_backend_pause_stream(const AudioStreamResource *resource);
void audio_backend_resume_stream(const AudioStreamResource *resource);
void audio_backend_stop_stream(const AudioStreamResource *resource);
bool audio_backend_stream_is_playing(const AudioStreamResource *resource);
void audio_backend_unload_stream(AudioStreamResource *resource);

/* -------------------------------------------------- */
/* Music Related Func                                 */
/* -------------------------------------------------- */
AudioBackendResult audio_backend_load_music(const char *path, MusicResource **out_resource);
void audio_backend_unload_music(MusicResource *resource);
void audio_backend_update_music(const MusicResource *resource);
void audio_backend_pause_music(const MusicResource *resource);
void audio_backend_resume_music(const MusicResource *resource);
void audio_backend_play_music(const MusicResource *resource);
void audio_backend_stop_music(const MusicResource *resource);

/* -------------------------------------------------- */
/* Sound Related Func                                 */
/* -------------------------------------------------- */
AudioBackendResult audio_backend_load_sound(const char *path, SoundResource **out_resource);
void audio_backend_unload_sound(SoundResource *resource);
void audio_backend_pause_sound(const SoundResource *resource);
void audio_backend_resume_sound(const SoundResource *resource);
void audio_backend_play_sound(const SoundResource *resource);
void audio_backend_stop_sound(const SoundResource *resource);
bool audio_backend_sound_is_playing(const SoundResource *resource);


#endif // AUDIO_BACKEND_H
