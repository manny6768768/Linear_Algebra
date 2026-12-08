#ifndef SCREEN_HPP
#define SCREEN_HPP
#include <windows.h>
#include <stdexcept>

// The screen class works as a handlerfor the canvas the user does not need to use this class directly, it is used by the canvas class to render the pixels to the screen.
class Screen
{
    public:
        Screen(int width, int height, const wchar_t* className) : width(width), height(height), CLASS_NAME(className) {
            // Register the window class.
            wc.lpfnWndProc   = WindowProc;
            wc.hInstance     = GetModuleHandle(NULL);
            wc.lpszClassName = CLASS_NAME;

            RegisterClassW(&wc);

        const DWORD style = WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME | WS_MAXIMIZEBOX);

        RECT r = { 0, 0, width, height };
        AdjustWindowRect(&r, style, FALSE);      // same style in both calls

        hwnd = CreateWindowExW(0, CLASS_NAME, L"Graphics Library", style,
                            CW_USEDEFAULT, CW_USEDEFAULT,
                            r.right - r.left, r.bottom - r.top,
                            nullptr, nullptr, wc.hInstance, this);

            

        if (hwnd == NULL)
        {
                throw std::runtime_error("Failed to create window");
            }
        

            ShowWindow(hwnd, SW_SHOW);
        }
    ~Screen()
    {
        DestroyWindow(hwnd);
    }
    bool poll_events()
    {
        MSG msg = {};

        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                return false;

            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return TRUE;
    }

    void render(int* c){
        canvas = c;
        InvalidateRect(hwnd, NULL, FALSE);
        UpdateWindow(hwnd); 
    }


            
    private:
        WNDCLASSW wc = { };
        HWND hwnd = NULL;
        int width;
        int height;
        const wchar_t* CLASS_NAME;
        int* canvas = nullptr;

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
        {
            switch (uMsg)
            {
            case WM_DESTROY:{
                PostQuitMessage(0);
                return 0;
                break;
            }
            case WM_PAINT:
                {
                    PAINTSTRUCT ps;
                    Screen* self = reinterpret_cast<Screen*>(
                        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
                    );
                    if (!self || !self->canvas) {
                        return DefWindowProcW(hwnd, uMsg, wParam, lParam);
                    }
                    HDC hdc = BeginPaint(hwnd, &ps);

                    // Render the canvas
                    BITMAPINFO bmi = {};

                    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                    bmi.bmiHeader.biWidth = self->width;
                    bmi.bmiHeader.biHeight = -self->height;
                    bmi.bmiHeader.biPlanes = 1;
                    bmi.bmiHeader.biBitCount = 32;
                    bmi.bmiHeader.biCompression = BI_RGB;

                    RECT cr;
                    GetClientRect(hwnd, &cr);

                    StretchDIBits(hdc,
                        0, 0, cr.right, cr.bottom,          // fill whatever the client area is
                        0, 0, self->width, self->height,    // from your 800x600 buffer
                        self->canvas, &bmi, DIB_RGB_COLORS, SRCCOPY);

                    EndPaint(hwnd, &ps);
                    return 0;
                }
            case WM_NCCREATE:
                {
                    CREATESTRUCTW* cs =
                        reinterpret_cast<CREATESTRUCTW*>(lParam);

                    Screen* self = static_cast<Screen*>(cs->lpCreateParams);

                    SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                                    reinterpret_cast<LONG_PTR>(self));
                    return TRUE;
                }
            }    
            return DefWindowProcW(hwnd, uMsg, wParam, lParam);
        }

};

#endif // SCREEN_HPP