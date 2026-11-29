/**
 * @file audio_device.h
 * @brief Declares audio-device initialization and shutdown.
 */

#ifndef AUDIO_DEVICE_H
#define AUDIO_DEVICE_H

#include <stdbool.h>

/**
 * @brief Initializes the audio device.
 * @return true if the audio device was initialized.
 */
bool audio_device_init(void);

/**
 * @brief Closes the initialized audio device.
 */
void audio_device_close(void);

#endif // AUDIO_DEVICE_H
