/**
 * @file audio_manager.h
 * @brief Declares audio resource loading and playback operations.
 */

#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#include "engine/resources/resource_group_manager.h"
#include "engine/audio/audio_stream.h"
#include "engine/audio/music.h"
#include "engine/audio/sound.h"

/**
 * @brief Opaque manager for music and sound resources.
 */
typedef struct AudioManager AudioManager;

/**
 * @brief Error codes produced by audio-loading operations.
 */
typedef enum : uint8_t {
    AUDIO_ERROR_NONE,
    AUDIO_ERROR_INVALID_ARGUMENT,
    AUDIO_ERROR_INVALID_GROUP,
    AUDIO_ERROR_FILE_NOT_FOUND,
    AUDIO_ERROR_OUT_OF_MEMORY,
    AUDIO_ERROR_BACKEND
} AudioError;

/**
 * @brief Music handle and status returned by a load request.
 */
typedef struct {
    MusicHandle handle; /**< Loaded or reused music; invalid on failure. */
    AudioError error; /**< Failure reason, or AUDIO_ERROR_NONE. */
    bool reused; /**< Whether an existing music resource was reused. */
} MusicLoadResult;

/**
 * @brief Sound handle and status returned by a load request.
 */
typedef struct {
    SoundHandle handle; /**< Loaded or reused sound; invalid on failure. */
    AudioError error; /**< Failure reason, or AUDIO_ERROR_NONE. */
    bool reused; /**< Whether an existing sound resource was reused. */
} SoundLoadResult;

typedef struct {
    AudioStreamHandle handle;
    AudioError error;
} AudioStreamCreateResult;

AudioStreamCreateResult audio_manager_create_stream(
    AudioManager *manager,
    ResourceGroupHandle group,
    AudioStreamData stream_data
);

bool audio_manager_play_stream(
    AudioManager *manager,
    AudioStreamHandle stream
);

bool audio_manager_stop_stream(
    AudioManager *manager,
    AudioStreamHandle stream
);

/**
 * @brief Pauses or resumes all audio currently managed by the application.
 *
 * Resources that were playing when paused resume when unpaused. Resources
 * that were already stopped or paused remain stopped or paused.
 */
void audio_manager_set_paused(AudioManager *manager, bool paused);

/**
 * @brief Loads a sound into a resource group or reuses its existing entry.
 * @param manager Audio manager.
 * @param group Owning resource group.
 * @param path Sound file path.
 * @return Handle and error details for the load request.
 */
SoundLoadResult audio_manager_load_sound(AudioManager *manager, ResourceGroupHandle group, const char *path);

/**
 * @brief Plays a loaded sound effect.
 * @param manager Audio manager.
 * @param sound Sound handle to play.
 * @return true if the handle was resolved and playback started.
 */
bool audio_manager_play_sound(AudioManager *manager, SoundHandle sound);

bool audio_manager_is_sound_playing(AudioManager *manager, SoundHandle sound);

/**
 * @brief Loads music into a resource group or reuses its existing entry.
 * @param manager Audio manager.
 * @param group Owning resource group.
 * @param path Music file path.
 * @return Handle and error details for the load request.
 */
MusicLoadResult audio_manager_load_music(AudioManager *manager, ResourceGroupHandle group, const char *path);

/**
 * @brief Starts playback of a loaded music resource.
 * @param manager Audio manager.
 * @param music Music handle to play.
 * @return true if the handle was resolved and playback started.
 */
bool audio_manager_play_music(AudioManager *manager, MusicHandle music);

/**
 * @brief Pauses the currently playing music.
 * @param manager Audio manager.
 * @return true if music was paused.
 */
bool audio_manager_pause_music(AudioManager *manager);

/**
 * @brief Resumes paused music.
 * @param manager Audio manager.
 * @return true if music was resumed.
 */
bool audio_manager_resume_music(AudioManager *manager);

/**
 * @brief Stops the currently playing music.
 * @param manager Audio manager.
 * @return true if music was stopped.
 */
bool audio_manager_stop_music(AudioManager *manager);

#endif // AUDIO_MANAGER_H
