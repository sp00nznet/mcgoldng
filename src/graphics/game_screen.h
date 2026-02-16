#ifndef MCGNG_GAME_SCREEN_H
#define MCGNG_GAME_SCREEN_H

#include "graphics/renderer.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace mcgng {

enum class ScreenElementType {
    Background = 0,
    Button     = 1,
    ScrollPane = 5,
    Image      = 6,
    Slider     = 9,
    Checkbox   = 10
};

struct ScreenElement {
    ScreenElementType type = ScreenElementType::Background;
    int left = 0, top = 0, width = 0, height = 0;
    int callbackId = -1;

    // Textures for different states
    TextureHandle normalTex  = INVALID_TEXTURE;
    TextureHandle greyTex    = INVALID_TEXTURE;
    TextureHandle overTex    = INVALID_TEXTURE;
    TextureHandle pressTex   = INVALID_TEXTURE;

    // Interactive state
    bool hovered = false;
    bool pressed = false;
    bool enabled = true;

    bool containsPoint(int x, int y) const {
        return x >= left && x < left + width && y >= top && y < top + height;
    }
};

using ScreenCallback = std::function<void(int callbackId)>;

/**
 * A game screen loaded from a FIT definition file.
 * Handles rendering all elements and mouse interaction for buttons.
 */
class GameScreen {
public:
    GameScreen() = default;
    ~GameScreen();

    GameScreen(GameScreen&&) = default;
    GameScreen& operator=(GameScreen&&) = default;
    GameScreen(const GameScreen&) = delete;
    GameScreen& operator=(const GameScreen&) = delete;

    /**
     * Load a screen from a FIT file.
     * @param fitPath Path to the FIT definition file
     * @param artDir  Directory containing the TGA art files
     * @return true on success
     */
    bool load(const std::string& fitPath, const std::string& artDir);

    /**
     * Render all screen elements.
     */
    void render();

    /**
     * Handle a mouse motion event (in logical coordinates).
     */
    void onMouseMove(int x, int y);

    /**
     * Handle a mouse button down event.
     */
    void onMouseDown(int x, int y);

    /**
     * Handle a mouse button up event.
     * Returns the callback ID of the clicked button, or -1 if none.
     */
    int onMouseUp(int x, int y);

    /**
     * Set the callback handler for button clicks.
     */
    void setCallback(ScreenCallback cb) { m_callback = std::move(cb); }

    /**
     * Get the elements (for inspection/customization).
     */
    const std::vector<ScreenElement>& elements() const { return m_elements; }

private:
    TextureHandle loadTexture(const std::string& artDir, const std::string& name);

    std::vector<ScreenElement> m_elements;
    ScreenCallback m_callback;
};

} // namespace mcgng

#endif // MCGNG_GAME_SCREEN_H
