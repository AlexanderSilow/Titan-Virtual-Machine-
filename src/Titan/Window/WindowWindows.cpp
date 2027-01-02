// Fönstret på Windows
#ifdef _WIN32

#include "Window.hpp"

#include <algorithm>
#include <stdexcept>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <timeapi.h>

using namespace Titan;

static LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        // Det finns ingen ram, så man flyttar fönstret genom att dra i bilden
        case WM_NCHITTEST: return HTCAPTION;
        case WM_SETCURSOR: SetCursor(LoadCursor(nullptr, IDC_ARROW)); return TRUE;
        case WM_DESTROY:   PostQuitMessage(0); return 0;
        default:           return DefWindowProcW(window, message, w, l);
    }
}

void Window::open() {
    if (isOpen()) return;

    SetProcessDPIAware();

    WNDCLASSW type{};
    type.lpfnWndProc   = windowProcedure;
    type.hInstance     = GetModuleHandleW(nullptr);
    type.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    type.lpszClassName = L"Titan";
    RegisterClassW(&type);

    // Så stort som får plats, men varje pixel blir lika stor
    int screenWidth  = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int scale = std::max(1, std::min(screenWidth / WIDTH, screenHeight * 9 / 10 / HEIGHT));

    int width  = WIDTH  * scale;
    int height = HEIGHT * scale;

    HWND window = CreateWindowExW(0, L"Titan", L"", WS_POPUP | WS_VISIBLE,
                                  (screenWidth - width) / 2, (screenHeight - height) / 2, width, height,
                                  nullptr, nullptr, type.hInstance, nullptr);

    if (window == nullptr) throw std::runtime_error("Could not open the window");

    SetForegroundWindow(window);
    timeBeginPeriod(1);     // annars kan sleep vänta 15 ms för länge

    handle = window;
}

void Window::close() {
    if (!isOpen()) return;

    DestroyWindow(static_cast<HWND>(handle));
    readEvents();
}

void Window::readEvents() {
    MSG message;

    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            handle = nullptr;
            timeEndPeriod(1);
            break;
        }

        // SYS är samma sak fast med Alt nere
        if (message.message == WM_KEYDOWN || message.message == WM_SYSKEYDOWN) keys[message.wParam & 0xFF] = true;
        if (message.message == WM_KEYUP   || message.message == WM_SYSKEYUP)   keys[message.wParam & 0xFF] = false;
        if (message.message == WM_CHAR) typed.push_back(static_cast<char16_t>(message.wParam));

        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    // Byter man fönster får vi aldrig veta att tangenten släpptes
    if (!isOpen() || GetForegroundWindow() != handle) std::fill(std::begin(keys), std::end(keys), false);
}

void Window::show() {
    HWND window = static_cast<HWND>(handle);

    BITMAPINFO info{};
    info.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth       = WIDTH;
    info.bmiHeader.biHeight      = -HEIGHT;     // minus = översta raden först
    info.bmiHeader.biPlanes      = 1;
    info.bmiHeader.biBitCount    = 32;
    info.bmiHeader.biCompression = BI_RGB;

    RECT size;
    GetClientRect(window, &size);

    HDC context = GetDC(window);
    SetStretchBltMode(context, COLORONCOLOR);
    StretchDIBits(context, 0, 0, size.right, size.bottom, 0, 0, WIDTH, HEIGHT,
                  pixels.data(), &info, DIB_RGB_COLORS, SRCCOPY);
    ReleaseDC(window, context);
}

#endif
