/**
 * @file renderer.h
 * @brief Declares the application's rendering and window management functions.
 *
 * Provides the interface for initializing the rendering environment,
 * managing drawing frames, and closing the application window.
 */

#ifndef RENDERER_H
#define RENDERER_H


typedef struct AssetManager AssetManager;
typedef struct TextureHandle TextureHandle;
#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Initializes the application's rendering environment.
 *
 * Creates the application window using the specified dimensions and title.
 *
 * @param width Width of the application window in pixels.
 * @param height Height of the application window in pixels.
 * @param title Title displayed on the application window.
 * @return true if initialization succeeds, false otherwise.
 */
bool renderer_init(int width, int height, const char *title);

/**
 * @brief Closes the application window and rendering environment.
 */
void renderer_close(void);

/**
 * @brief Checks whether the application window should close.
 *
 * @return true if the window should close, false otherwise.
 */
bool renderer_should_close(void);

/**
 * @brief Begins a new rendering frame.
 *
 * Starts the drawing process, clears the background using the
 * application's default dark color, and draws the pink window border.
 */
void renderer_begin_frame(void);

/**
 * @brief Ends the current rendering frame.
 *
 * Completes the drawing process and presents the rendered frame.
 */
void renderer_end_frame(void);

/**
 * @brief Retrieves the time elapsed during the previous frame.
 *
 * @return The frame time in seconds.
 */
float renderer_get_delta_time(void);

/**
 * @brief Draws an entire texture into a destination rectangle.
 * @param manager Asset manager used to resolve the texture handle.
 * @param texture Texture handle to draw.
 * @param texture_data Destination rectangle in window coordinates.
 * @return true if the texture was resolved and drawn; otherwise false.
 */
bool renderer_draw_texture(
    const AssetManager *manager,
    TextureHandle texture,
    Rectangle texture_data
);

/**
 * @brief Draws a source region of a texture into a destination rectangle.
 * @param manager Asset manager used to resolve the texture handle.
 * @param texture Texture handle to draw.
 * @param source Source rectangle within the texture.
 * @param destination Destination rectangle in window coordinates.
 * @param origin Origin used for rotation, in destination coordinates.
 * @param rotation Rotation angle in degrees.
 * @return true if the region was resolved and drawn; otherwise false.
 */
bool renderer_draw_texture_region(
    const AssetManager *manager,
    TextureHandle texture,
    Rectangle source,
    Rectangle destination,
    Vector2 origin,
    float rotation
);

#endif // RENDERER_H
