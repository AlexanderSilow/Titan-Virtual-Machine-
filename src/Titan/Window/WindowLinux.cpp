// Fönstret på Linux och Raspberry Pi
#ifdef __linux__

#include "Window.hpp"

#include <algorithm>
#include <stdexcept>

#include <SDL.h>

using namespace Titan;

static SDL_Renderer* renderer = nullptr;
static SDL_Texture*  texture  = nullptr;

// SDL har egna nummer på tangenterna. Gör om dem till samma som på Windows, 0 = okänd.
static u8 toKey(SDL_Keycode key) {
    if (key >= SDLK_a  && key <= SDLK_z)   return 'A' + (key - SDLK_a);
    if (key >= SDLK_0  && key <= SDLK_9)   return '0' + (key - SDLK_0);
    if (key >= SDLK_F1 && key <= SDLK_F12) return 112 + (key - SDLK_F1);

    switch (key) {
        case SDLK_BACKSPACE: return 8;
        case SDLK_TAB:       return 9;
        case SDLK_RETURN:    return 13;
        case SDLK_KP_ENTER:  return 13;
        case SDLK_LSHIFT:    return 16;
        case SDLK_RSHIFT:    return 16;
        case SDLK_LCTRL:     return 17;
        case SDLK_RCTRL:     return 17;
        case SDLK_LALT:      return 18;
        case SDLK_RALT:      return 18;
        case SDLK_CAPSLOCK:  return 20;
        case SDLK_ESCAPE:    return 27;
        case SDLK_SPACE:     return 32;
        case SDLK_PAGEUP:    return 33;
        case SDLK_PAGEDOWN:  return 34;
        case SDLK_END:       return 35;
        case SDLK_HOME:      return 36;
        case SDLK_LEFT:      return 37;
        case SDLK_UP:        return 38;
        case SDLK_RIGHT:     return 39;
        case SDLK_DOWN:      return 40;
        case SDLK_INSERT:    return 45;
        case SDLK_DELETE:    return 46;
        case SDLK_PLUS:      return 187;
        case SDLK_COMMA:     return 188;
        case SDLK_MINUS:     return 189;
        case SDLK_PERIOD:    return 190;
        case SDLK_LESS:      return 226;
        case 0xE5:           return 221;    // å
        case 0xE4:           return 222;    // ä
        case 0xF6:           return 192;    // ö
        default:             return 0;
    }
}

// SDL ger text som UTF-8, där å, ä och ö tar två bytes
static void addText(std::u16string& typed, const char* text) {
    while (*text != 0) {
        u8 first = *text++;
        u32 character = first;
        int more = 0;

        if      (first >= 0xF0) { character = first & 0x07; more = 3; }
        else if (first >= 0xE0) { character = first & 0x0F; more = 2; }
        else if (first >= 0xC0) { character = first & 0x1F; more = 1; }

        for (; more > 0 && *text != 0; more--) character = (character << 6) | (*text++ & 0x3F);

        // Emojis får inte plats i 16 bitar
        if (character <= 0xFFFF) typed.push_back(static_cast<char16_t>(character));
    }
}

void Window::open() {
    if (isOpen()) return;

    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");      // så att Ctrl+C stoppar Titan
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");    // skarpa pixlar

    if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(std::string("Could not start SDL: ") + SDL_GetError());

    SDL_Window* window = SDL_CreateWindow("", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          WIDTH, HEIGHT, SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (window != nullptr) renderer = SDL_CreateRenderer(window, -1, 0);
    if (renderer != nullptr) {
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    }
    if (texture == nullptr) throw std::runtime_error(std::string("Could not open the window: ") + SDL_GetError());

    // Så stort som får plats, men varje pixel blir lika stor
    SDL_RenderSetLogicalSize(renderer, WIDTH, HEIGHT);
    SDL_RenderSetIntegerScale(renderer, SDL_TRUE);

    SDL_ShowCursor(SDL_DISABLE);
    SDL_StartTextInput();

    handle = window;
}

void Window::close() {
    if (!isOpen()) return;

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(static_cast<SDL_Window*>(handle));
    SDL_Quit();

    texture  = nullptr;
    renderer = nullptr;
    handle   = nullptr;

    std::fill(std::begin(keys), std::end(keys), false);
}

void Window::readEvents() {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            close();
            return;
        }

        if (event.type == SDL_KEYDOWN) {
            u8 key = toKey(event.key.keysym.sym);
            keys[key] = true;

            // De här räknas inte som text i SDL
            if (key == Key::Backspace || key == Key::Tab || key == Key::Enter || key == Key::Escape) typed.push_back(key);
        }

        if (event.type == SDL_KEYUP)     keys[toKey(event.key.keysym.sym)] = false;
        if (event.type == SDL_TEXTINPUT) addText(typed, event.text.text);

        // Byter man fönster får vi aldrig veta att tangenten släpptes
        if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            std::fill(std::begin(keys), std::end(keys), false);
        }
    }

    keys[0] = false;    // okända tangenter
}

void Window::show() {
    SDL_UpdateTexture(texture, nullptr, pixels.data(), WIDTH * sizeof(u32));

    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
}

#endif
