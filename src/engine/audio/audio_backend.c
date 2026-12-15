#include "audio_backend.h"
#include "raylib.h"

#include <stdlib.h>

/** @brief Raylib-backed streaming music resource. */
struct MusicResource {
    Music music_data; /**< Raylib music stream handle. */
};

/** @brief Raylib-backed sound effect resource. */
struct SoundResource {
    Sound sound_data; /**< Raylib sound handle. */
};

/** @brief Raylib-backed procedural audio stream resource. */
struct AudioStreamResource {
    AudioStream stream;
    AudioStreamProcessor processor;
    void *user_data;
};
/*
 * Raylib's AudioCallback has no user_data parameter.
 * We therefore dispatch through the currently active stream resource.
 *
 * Only one procedural stream is supported at a time.
 */
static AudioStreamResource *g_active_stream = NULL;

static void audio_backend_stream_callback(void *buffer, unsigned int frames) {
    AudioStreamResource *resource = g_active_stream;

    if (resource == NULL || resource->processor == NULL)
        return;

    resource->processor(resource->user_data, buffer, frames);
}
AudioBackendResult audio_backend_create_stream(
    AudioStreamData stream_data,
    AudioStreamResource **out_resource
) {
    if (stream_data.sample_rate == 0 || stream_data.sample_size == 0 || stream_data.channels == 0 ||
        stream_data.processor == NULL || out_resource == NULL)
        return AUDIO_BACKEND_FAILURE;

    *out_resource = NULL;

    // Only one procedural stream is supported at a time.
    if (g_active_stream != NULL)
        return AUDIO_BACKEND_FAILURE;

    AudioStreamResource *resource = malloc(sizeof(*resource));

    if (resource == NULL)
        return AUDIO_BACKEND_OUT_OF_MEMORY;

    // Preserve the buffer size used by the original Tron implementation.
    SetAudioStreamBufferSizeDefault(1024);

    resource->stream = LoadAudioStream(stream_data.sample_rate, stream_data.sample_size, stream_data.channels);

    if (!IsAudioStreamValid(resource->stream)) {
        free(resource);
        return AUDIO_BACKEND_FAILURE;
    }

    resource->processor = stream_data.processor;
    resource->user_data = stream_data.user_data;

    // Set the resource before registering the callback.
    g_active_stream = resource;

    SetAudioStreamCallback(
        resource->stream,
        audio_backend_stream_callback
    );

    *out_resource = resource;

    return AUDIO_BACKEND_SUCCESS;
}

void audio_backend_play_stream(const AudioStreamResource *resource) {
    if (resource == NULL || resource != g_active_stream)
        return;

    PlayAudioStream(resource->stream);
}

void audio_backend_pause_stream(const AudioStreamResource *resource) {
    if (resource == NULL || resource != g_active_stream)
        return;

    PauseAudioStream(resource->stream);
}

void audio_backend_resume_stream(const AudioStreamResource *resource) {
    if (resource == NULL || resource != g_active_stream)
        return;

    ResumeAudioStream(resource->stream);
}

void audio_backend_stop_stream(const AudioStreamResource *resource) {
    if (resource == NULL || resource != g_active_stream)
        return;

    StopAudioStream(resource->stream);
}

bool audio_backend_stream_is_playing(const AudioStreamResource *resource) {
    return resource != NULL &&
        resource == g_active_stream &&
        IsAudioStreamPlaying(resource->stream);
}

void audio_backend_unload_stream(AudioStreamResource *resource) {
    if (resource == NULL)
        return;

    if (resource == g_active_stream) {
        // Stop playback and wait for any running callback to finish.
        StopAudioStream(resource->stream);

        // Detach the callback while holding Raylib's audio mutex.
        SetAudioStreamCallback(resource->stream, NULL);

        // No callback can access this pointer anymore.
        g_active_stream = NULL;
    }

    UnloadAudioStream(resource->stream);
    free(resource);
}

/* -------------------------------------------------- */
/* Music Related Func                                 */
/* -------------------------------------------------- */
AudioBackendResult audio_backend_load_music(const char *path, MusicResource **out_resource) {
    if (path == NULL || path[0] == '\0' || out_resource == NULL)
        return AUDIO_BACKEND_FAILURE;

    *out_resource = NULL;

    if (!FileExists(path))
        return AUDIO_BACKEND_FILE_NOT_FOUND;

    MusicResource *resource = malloc(sizeof(*resource));

    if (resource == NULL)
        return AUDIO_BACKEND_OUT_OF_MEMORY;

    resource->music_data = LoadMusicStream(path);

    if (!IsMusicValid(resource->music_data)) {
        free(resource);
        return AUDIO_BACKEND_FAILURE;
    }

    *out_resource = resource;

    return AUDIO_BACKEND_SUCCESS;
}

void audio_backend_update_music(const MusicResource *resource) {
    if (resource == NULL)
        return;

    if (!IsMusicValid(resource->music_data))
        return;

    UpdateMusicStream(resource->music_data);
}

void audio_backend_play_music(const MusicResource *resource) {
    if (resource == NULL)
        return;
    if (!IsMusicValid(resource->music_data))
        return;

    PlayMusicStream(resource->music_data);
}

void audio_backend_pause_music(const MusicResource *resource) {
    if (resource == NULL)
        return;
    if (!IsMusicValid(resource->music_data))
        return;

    PauseMusicStream(resource->music_data);
}
void audio_backend_resume_music(const MusicResource *resource) {
    if (resource == NULL)
        return;
    if (!IsMusicValid(resource->music_data))
        return;

    ResumeMusicStream(resource->music_data);
}

void audio_backend_stop_music(const MusicResource *resource) {
    if (resource == NULL)
        return;
    if (!IsMusicValid(resource->music_data))
        return;

    StopMusicStream(resource->music_data);
}


void audio_backend_unload_music(MusicResource *resource) {
    if (resource == NULL)
        return;

    UnloadMusicStream(resource->music_data);
    free(resource);
}

/* -------------------------------------------------- */
/* Sound Related Func                                 */
/* -------------------------------------------------- */
AudioBackendResult audio_backend_load_sound(const char *path, SoundResource **out_resource) {
    if (path == NULL || path[0] == '\0' || out_resource == NULL)
        return AUDIO_BACKEND_FAILURE;

    *out_resource = NULL;

    if (!FileExists(path))
        return AUDIO_BACKEND_FILE_NOT_FOUND;

    SoundResource *resource = malloc(sizeof(*resource));

    if (resource == NULL)
        return AUDIO_BACKEND_OUT_OF_MEMORY;

    resource->sound_data = LoadSound(path);

    if (!IsSoundValid(resource->sound_data)) {
        free(resource);
        return AUDIO_BACKEND_FAILURE;
    }

    *out_resource = resource;

    return AUDIO_BACKEND_SUCCESS;
}

void audio_backend_play_sound(const SoundResource *resource) {
    if (resource == NULL)
        return;
    if (!IsSoundValid(resource->sound_data))
        return;

    PlaySound(resource->sound_data);
}

void audio_backend_unload_sound(SoundResource *resource) {
    if (resource == NULL)
        return;

    UnloadSound(resource->sound_data);
    free(resource);
}

// cppcheck-suppress unusedFunction
void audio_backend_pause_sound(const SoundResource *resource) {
    if (resource == NULL)
        return;
    if (!IsSoundValid(resource->sound_data))
        return;

    PauseSound(resource->sound_data);
}

// cppcheck-suppress unusedFunction
void audio_backend_resume_sound(const SoundResource *resource) {
    if (resource == NULL)
        return;
    if (!IsSoundValid(resource->sound_data))
        return;

    ResumeSound(resource->sound_data);
}

// cppcheck-suppress unusedFunction
void audio_backend_stop_sound(const SoundResource *resource) {
    if (resource == NULL)
        return;
    if (!IsSoundValid(resource->sound_data))
        return;

    StopSound(resource->sound_data);
}

bool audio_backend_sound_is_playing(const SoundResource *resource) {
    if (resource == NULL || !IsSoundValid(resource->sound_data))
        return false;
    if (IsSoundPlaying(resource->sound_data))
        return true;
    return false;
}
