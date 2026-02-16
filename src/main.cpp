/**
 * MechCommander Gold: Next Generation
 *
 * A modern reimplementation of MechCommander Gold (1998) for Windows 11+.
 * Users provide their legal copy of the game; MCG-NG extracts assets
 * and runs them in a modern engine.
 */

#include "core/engine.h"
#include "core/config.h"
#include "graphics/renderer.h"
#include "graphics/game_screen.h"
#include "audio/audio_system.h"
#include "audio/music_manager.h"

#ifdef MCGNG_HAS_SDL2
#include <SDL.h>
#endif

#include <iostream>
#include <string>
#include <memory>
#include <unordered_map>

// ---- Globals ----
static std::string g_artDir;
static std::unique_ptr<mcgng::GameScreen> g_currentScreen;
static std::string g_currentScreenName;
static mcgng::MusicHandle g_musicTrack = mcgng::INVALID_MUSIC;

// Screen FIT file mapping
static const std::unordered_map<std::string, std::string> g_screenFiles = {
    {"main",        "mainscreen.fit"},
    {"load",        "loadscreen.fit"},
    {"save",        "savescreen.fit"},
    {"preferences", "prefscreen.fit"},
};

void printBanner() {
    std::cout << R"(
  __  __  ____ ____       _   _  ____
 |  \/  |/ ___|  _ \ ___ | \ | |/ ___|
 | |\/| | |   | |_) |___ |  \| | |  _
 | |  | | |___|  _ < ___ | |\  | |_| |
 |_|  |_|\____|_| \_\___ |_| \_|\____|

 MechCommander Gold: Next Generation
 Version 0.1.0

)" << std::endl;
}

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options]\n\n";
    std::cout << "Options:\n";
    std::cout << "  --assets <path>    Path to extracted game assets\n";
    std::cout << "  --config <path>    Path to configuration file\n";
    std::cout << "  --windowed         Start in windowed mode\n";
    std::cout << "  --fullscreen       Start in fullscreen mode\n";
    std::cout << "  --width <n>        Window width\n";
    std::cout << "  --height <n>       Window height\n";
    std::cout << "  --help             Show this help message\n";
}

// Forward declaration
void switchScreen(const std::string& screenName);

void onScreenCallback(int callbackId) {
    // Main menu callbacks
    if (g_currentScreenName == "main") {
        switch (callbackId) {
            case 1:  // Save
                switchScreen("save");
                break;
            case 2:  // Load
                switchScreen("load");
                break;
            case 3:  // Preferences
                switchScreen("preferences");
                break;
            case 7:  // Quit
                mcgng::Engine::instance().quit();
                break;
            default:
                std::cout << "Main menu callback: " << callbackId << " (not implemented)\n";
                break;
        }
    }
    // Sub-screen callbacks (cancel buttons)
    else if (g_currentScreenName == "load" || g_currentScreenName == "save") {
        if (callbackId == 11) { // Cancel
            switchScreen("main");
        } else {
            std::cout << g_currentScreenName << " callback: " << callbackId << " (not implemented)\n";
        }
    }
    else if (g_currentScreenName == "preferences") {
        if (callbackId == 35 || callbackId == 36) { // Cancel or OK
            switchScreen("main");
        } else {
            std::cout << "Preferences callback: " << callbackId << " (not implemented)\n";
        }
    }
}

void switchScreen(const std::string& screenName) {
    auto it = g_screenFiles.find(screenName);
    if (it == g_screenFiles.end()) {
        std::cerr << "Unknown screen: " << screenName << "\n";
        return;
    }

    // Destroy old screen first (releases textures)
    g_currentScreen.reset();

    auto screen = std::make_unique<mcgng::GameScreen>();
    std::string fitPath = g_artDir + "/" + it->second;

    if (!screen->load(fitPath, g_artDir)) {
        std::cerr << "Failed to load screen: " << screenName << "\n";
        return;
    }

    screen->setCallback(onScreenCallback);
    g_currentScreen = std::move(screen);
    g_currentScreenName = screenName;

    std::cout << "Switched to screen: " << screenName << "\n";
}

void initializeAudio(const std::string& assetsPath) {
    auto& audio = mcgng::AudioSystem::instance();
    if (!audio.initialize()) return;

    auto& music = mcgng::MusicManager::instance();
    if (!music.initialize()) return;

    std::string musicPaths[] = {
        assetsPath + "/DATA/SOUND/MUSIC00.WAV",
        assetsPath + "\\DATA\\SOUND\\MUSIC00.WAV",
    };

    for (const auto& path : musicPaths) {
        g_musicTrack = music.loadTrack(path);
        if (g_musicTrack != mcgng::INVALID_MUSIC) {
            music.play(g_musicTrack, 2.0f);
            music.setVolume(0.5f);
            std::cout << "Music started\n";
            return;
        }
    }
}

int main(int argc, char* argv[]) {
    printBanner();

    mcgng::EngineOptions options;
    bool showHelp = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            showHelp = true;
        } else if (arg == "--assets" && i + 1 < argc) {
            options.assetsPath = argv[++i];
        } else if (arg == "--config" && i + 1 < argc) {
            options.configPath = argv[++i];
        } else if (arg == "--windowed") {
            mcgng::ConfigManager::instance().get().fullscreen = false;
        } else if (arg == "--fullscreen") {
            mcgng::ConfigManager::instance().get().fullscreen = true;
        } else if (arg == "--width" && i + 1 < argc) {
            mcgng::ConfigManager::instance().get().windowWidth = std::stoi(argv[++i]);
        } else if (arg == "--height" && i + 1 < argc) {
            mcgng::ConfigManager::instance().get().windowHeight = std::stoi(argv[++i]);
        } else {
            std::cerr << "Unknown option: " << arg << "\n";
            showHelp = true;
        }
    }

    if (showHelp) {
        printUsage(argv[0]);
        return 0;
    }

    if (options.assetsPath.empty()) {
        auto& config = mcgng::ConfigManager::instance().get();
        if (config.assetsPath.empty()) {
            std::cerr << "Error: No assets path specified.\n";
            std::cerr << "Use --assets <path> to specify the extracted game assets.\n";
            return 1;
        }
        options.assetsPath = config.assetsPath;
    }

    // Set art directory (where TGA files live)
    g_artDir = options.assetsPath + "/ART.FST";

    // Initialize engine
    auto& engine = mcgng::Engine::instance();
    if (!engine.initialize(options)) {
        std::cerr << "Failed to initialize engine\n";
        return 1;
    }

    // Initialize audio
    initializeAudio(options.assetsPath);

    // Load the main menu screen
    switchScreen("main");

    // SDL event callback for mouse/keyboard
    engine.setSDLEventCallback([](const void* eventPtr) {
#ifdef MCGNG_HAS_SDL2
        const SDL_Event* event = static_cast<const SDL_Event*>(eventPtr);
        if (!g_currentScreen) return;

        auto& renderer = mcgng::Renderer::instance();

        switch (event->type) {
            case SDL_MOUSEMOTION: {
                // Convert window coords to logical coords
                float lx, ly;
                SDL_RenderWindowToLogical(
                    static_cast<SDL_Renderer*>(renderer.getRendererHandle()),
                    event->motion.x, event->motion.y, &lx, &ly);
                g_currentScreen->onMouseMove(static_cast<int>(lx), static_cast<int>(ly));
                break;
            }
            case SDL_MOUSEBUTTONDOWN: {
                if (event->button.button == SDL_BUTTON_LEFT) {
                    float lx, ly;
                    SDL_RenderWindowToLogical(
                        static_cast<SDL_Renderer*>(renderer.getRendererHandle()),
                        event->button.x, event->button.y, &lx, &ly);
                    g_currentScreen->onMouseDown(static_cast<int>(lx), static_cast<int>(ly));
                }
                break;
            }
            case SDL_MOUSEBUTTONUP: {
                if (event->button.button == SDL_BUTTON_LEFT) {
                    float lx, ly;
                    SDL_RenderWindowToLogical(
                        static_cast<SDL_Renderer*>(renderer.getRendererHandle()),
                        event->button.x, event->button.y, &lx, &ly);
                    g_currentScreen->onMouseUp(static_cast<int>(lx), static_cast<int>(ly));
                }
                break;
            }
            case SDL_KEYDOWN: {
                if (event->key.keysym.sym == SDLK_ESCAPE) {
                    if (g_currentScreenName != "main") {
                        switchScreen("main");
                    } else {
                        mcgng::Engine::instance().quit();
                    }
                }
                break;
            }
        }
#else
        (void)eventPtr;
#endif
    });

    // Update callback for music fading
    engine.setUpdateCallback([](float deltaTime) {
        mcgng::MusicManager::instance().update(deltaTime);
    });

    // Render callback
    engine.setRenderCallback([]() {
        if (g_currentScreen) {
            g_currentScreen->render();
        }
    });

    engine.run();

    // Cleanup
    g_currentScreen.reset();
    mcgng::MusicManager::instance().shutdown();
    mcgng::AudioSystem::instance().shutdown();
    engine.shutdown();

    std::cout << "Thank you for playing!\n";
    return 0;
}
