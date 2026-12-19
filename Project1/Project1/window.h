#pragma once

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <cstdint>
#include <string>
#include <vector>
#include "image.h"

class Window {
public:
    int width = 0;
    int height = 0;
    bool isOpen = false;
    bool dragging = false;
    int lastMouseX = 0;
    int lastMouseY = 0;
    float dragDeltaX = 0.0f;
    float dragDeltaY = 0.0f;
    float wheelDelta = 0.0f;
    char lastKeyPressed = 0;

    Window(int w, int h, const std::string& title) : width(w), height(h), bgra(w * h) {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = wndProc;
        wc.hInstance = GetModuleHandleA(nullptr);
        wc.lpszClassName = "OpenGLAtHomeWindow";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassA(&wc);

        RECT rect = { 0, 0, width, height };
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX, FALSE);

        hwnd = CreateWindowA(
            wc.lpszClassName,
            title.c_str(),
            WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
            CW_USEDEFAULT, CW_USEDEFAULT,
            rect.right - rect.left, rect.bottom - rect.top,
            nullptr, nullptr, wc.hInstance, this
        );

        if (hwnd) {
            ShowWindow(hwnd, SW_SHOW);
            UpdateWindow(hwnd);
            isOpen = true;
        }
    }

    ~Window() {
        if (hwnd) DestroyWindow(hwnd);
    }

    void setTitle(const std::string& title) {
        if (hwnd) SetWindowTextA(hwnd, title.c_str());
    }

    void pollEvents() {
        dragDeltaX = 0.0f;
        dragDeltaY = 0.0f;
        wheelDelta = 0.0f;
        lastKeyPressed = 0;

        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                isOpen = false;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    void present(const Image& image) {
        if (!hwnd) return;

        const int count = width * height;
        for (int i = 0; i < count; ++i) {
            uint8_t r = image.pixels[i * 3 + 0];
            uint8_t g = image.pixels[i * 3 + 1];
            uint8_t b = image.pixels[i * 3 + 2];
            bgra[i] = (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
        }

        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = width;
        bmi.bmiHeader.biHeight = height;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        HDC hdc = GetDC(hwnd);
        StretchDIBits(
            hdc,
            0, 0, width, height,
            0, 0, width, height,
            bgra.data(), &bmi, DIB_RGB_COLORS, SRCCOPY
        );
        ReleaseDC(hwnd, hdc);
    }

private:
    HWND hwnd = nullptr;
    std::vector<uint32_t> bgra;

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        Window* self = reinterpret_cast<Window*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));

        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTA*>(lParam);
            self = reinterpret_cast<Window*>(cs->lpCreateParams);
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return TRUE;
        }

        if (!self) return DefWindowProcA(hwnd, msg, wParam, lParam);

        switch (msg) {
        case WM_CLOSE:
            self->isOpen = false;
            PostQuitMessage(0);
            return 0;

        case WM_LBUTTONDOWN:
            self->dragging = true;
            self->lastMouseX = GET_X_LPARAM(lParam);
            self->lastMouseY = GET_Y_LPARAM(lParam);
            SetCapture(hwnd);
            return 0;

        case WM_LBUTTONUP:
            self->dragging = false;
            ReleaseCapture();
            return 0;

        case WM_MOUSEMOVE:
            if (self->dragging) {
                int x = GET_X_LPARAM(lParam);
                int y = GET_Y_LPARAM(lParam);
                self->dragDeltaX += (float)(x - self->lastMouseX);
                self->dragDeltaY += (float)(y - self->lastMouseY);
                self->lastMouseX = x;
                self->lastMouseY = y;
            }
            return 0;

        case WM_MOUSEWHEEL:
            self->wheelDelta += (float)GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
            return 0;

        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE) {
                self->isOpen = false;
                PostQuitMessage(0);
            } else {
                self->lastKeyPressed = (char)wParam;
            }
            return 0;
        }

        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
};
