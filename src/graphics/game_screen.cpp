#include "graphics/game_screen.h"
#include "graphics/renderer.h"
#include "assets/tga_loader.h"
#include "assets/fit_parser.h"

#include <iostream>
#include <algorithm>

namespace mcgng {

GameScreen::~GameScreen() {
    auto& renderer = Renderer::instance();
    for (auto& elem : m_elements) {
        if (elem.normalTex != INVALID_TEXTURE) renderer.destroyTexture(elem.normalTex);
        if (elem.greyTex != INVALID_TEXTURE)   renderer.destroyTexture(elem.greyTex);
        if (elem.overTex != INVALID_TEXTURE)    renderer.destroyTexture(elem.overTex);
        if (elem.pressTex != INVALID_TEXTURE)   renderer.destroyTexture(elem.pressTex);
    }
}

TextureHandle GameScreen::loadTexture(const std::string& artDir, const std::string& name) {
    if (name.empty()) return INVALID_TEXTURE;

    std::string path = artDir + "/" + name;
    TgaImage img = TgaLoader::loadFromFile(path);
    if (!img.isValid()) {
        // Try backslash separator
        path = artDir + "\\" + name;
        img = TgaLoader::loadFromFile(path);
    }
    if (!img.isValid()) {
        std::cerr << "GameScreen: Failed to load texture: " << name << "\n";
        return INVALID_TEXTURE;
    }

    return Renderer::instance().createTexture(img.pixels.data(), img.width, img.height);
}

bool GameScreen::load(const std::string& fitPath, const std::string& artDir) {
    FitParser parser;
    if (!parser.parseFile(fitPath)) {
        std::cerr << "GameScreen: Failed to parse FIT file: " << fitPath << "\n";
        return false;
    }

    // Get element count from [Elements] block
    int numElements = 0;
    const FitBlock* elementsBlock = parser.findBlock("Elements");
    if (elementsBlock) {
        auto n = elementsBlock->getInt("numElements");
        if (n) numElements = static_cast<int>(*n);
    }

    if (numElements <= 0) {
        std::cerr << "GameScreen: No elements found in " << fitPath << "\n";
        return false;
    }

    m_elements.clear();
    m_elements.reserve(numElements);

    for (int i = 0; i < numElements; ++i) {
        std::string blockName = "Element" + std::to_string(i);
        const FitBlock* block = parser.findBlock(blockName);
        if (!block) continue;

        ScreenElement elem;

        // Element type
        auto typeVal = block->getInt("ElementType");
        if (typeVal) {
            elem.type = static_cast<ScreenElementType>(*typeVal);
        }

        // Position and size
        auto l = block->getInt("Left");
        auto t = block->getInt("Top");
        auto w = block->getInt("Width");
        auto h = block->getInt("Height");
        if (l) elem.left = static_cast<int>(*l);
        if (t) elem.top = static_cast<int>(*t);
        if (w) elem.width = static_cast<int>(*w);
        if (h) elem.height = static_cast<int>(*h);

        // Callback ID
        auto cb = block->getInt("Callback");
        if (cb) elem.callbackId = static_cast<int>(*cb);

        // Textures
        auto normalArt = block->getString("NormalArt");
        auto greyArt   = block->getString("GreyArt");
        auto overArt   = block->getString("OverArt");
        auto pressArt  = block->getString("PressArt");

        if (normalArt) elem.normalTex = loadTexture(artDir, *normalArt);
        if (greyArt)   elem.greyTex   = loadTexture(artDir, *greyArt);
        if (overArt)   elem.overTex   = loadTexture(artDir, *overArt);
        if (pressArt)  elem.pressTex  = loadTexture(artDir, *pressArt);

        m_elements.push_back(elem);
    }

    std::cout << "GameScreen: Loaded " << m_elements.size() << " elements from " << fitPath << "\n";
    return !m_elements.empty();
}

void GameScreen::render() {
    auto& renderer = Renderer::instance();

    for (const auto& elem : m_elements) {
        TextureHandle tex = INVALID_TEXTURE;

        if (elem.type == ScreenElementType::Button) {
            if (!elem.enabled && elem.greyTex != INVALID_TEXTURE) {
                tex = elem.greyTex;
            } else if (elem.pressed && elem.pressTex != INVALID_TEXTURE) {
                tex = elem.pressTex;
            } else if (elem.hovered && elem.overTex != INVALID_TEXTURE) {
                tex = elem.overTex;
            } else if (elem.greyTex != INVALID_TEXTURE) {
                // Normal state uses GreyArt (the "un-highlighted" version)
                tex = elem.greyTex;
            } else {
                tex = elem.normalTex;
            }
        } else {
            tex = elem.normalTex;
        }

        if (tex != INVALID_TEXTURE) {
            renderer.drawTexture(tex, elem.left, elem.top);
        }
    }
}

void GameScreen::onMouseMove(int x, int y) {
    for (auto& elem : m_elements) {
        if (elem.type == ScreenElementType::Button && elem.enabled) {
            elem.hovered = elem.containsPoint(x, y);
            if (!elem.hovered) {
                elem.pressed = false;
            }
        }
    }
}

void GameScreen::onMouseDown(int x, int y) {
    for (auto& elem : m_elements) {
        if (elem.type == ScreenElementType::Button && elem.enabled && elem.containsPoint(x, y)) {
            elem.pressed = true;
        }
    }
}

int GameScreen::onMouseUp(int x, int y) {
    int clickedCallback = -1;

    for (auto& elem : m_elements) {
        if (elem.type == ScreenElementType::Button && elem.pressed) {
            if (elem.containsPoint(x, y)) {
                clickedCallback = elem.callbackId;
                if (m_callback) {
                    m_callback(elem.callbackId);
                }
            }
            elem.pressed = false;
        }
    }

    return clickedCallback;
}

} // namespace mcgng
