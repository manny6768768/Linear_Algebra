#ifndef SCREEN_HPP
#define SCREEN_HPP

// Trim windows.h before including it. The full header preprocesses to ~94,000
// lines and is the single biggest cost in building this project; LEAN_AND_MEAN
// drops OLE, RPC and winsock, none of which this file touches. NOMINMAX stops
// its min/max macros from colliding with std::min / std::max in canvas.hpp.
// Both are guarded in case the including program defined them first.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <stdexcept>
#include <queue>

// The screen class works as a handler for the canvas the user does not need to use this class directly, it is used by the canvas class to render the pixels to the screen.
struct Event {
    UINT message = 0;   // 0 means "no event". Defaults matter: main reads this
    int  key     = 0;   // virtual-key code (WM_KEYDOWN), NOT a character
    int  x       = 0;   // client-space position, for mouse events
    int  y       = 0;
};
class Screen
{
    public:
        Screen(int width, int height, const wchar_t* className) : width(width), height(height), CLASS_NAME(className) {
            // Register the window class.
            wc.lpfnWndProc   = WindowProc;
            wc.hInstance     = GetModuleHandle(NULL);
            wc.lpszClassName = CLASS_NAME;
            wc.hCursor = LoadCursor(NULL, IDC_ARROW);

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
        
        // Pumps the OS queue, then hands back the next pending event:
        //
        //   returns true  - `e` holds an event.
        //   returns false - nothing left this frame; `e` is cleared.
        //
        // This answers ONE question: is there another event? It says nothing
        // about whether the program should keep running — the window closing
        // arrives as an ordinary event with message == WM_QUIT, and what to
        // do about it is the caller's decision.
        //
        // Call it in an inner loop that runs to exhaustion, so a burst of
        // events is handled in the frame it arrived:
        //
        //   while (running) {
        //       Event e;
        //       while (screen.next_event(e)) { ...handle e... }
        //       ...draw a frame...
        //   }
        bool next_event(Event& e){
            MSG msg;
            // nullptr, not hwnd: PostQuitMessage posts WM_QUIT to the THREAD's
            // queue, not to a window, so a window-filtered peek never sees it.
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                if (msg.message == WM_QUIT) {
                    // Not a window message, so there is nothing to dispatch
                    // it to. Turn it into an event and let the caller see it.
                    Event q;
                    q.message = WM_QUIT;
                    events.push(q);
                    continue;
                }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (!events.empty()) {
                e = events.front();
                events.pop();
                return true;
            }
            e = Event();                // clear, so last frame's event is gone
            return false;
        }
            
        bool get_mouse_position(int& x, int& y){
            POINT p;
            if (GetCursorPos(&p)) {
                ScreenToClient(hwnd, &p);
                x = p.x;
                y = p.y;
                return true;
            }
            return false;
        }

        void title(const wchar_t* title){
            SetWindowTextW(hwnd, title);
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
        std::queue<Event> events;

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
        {
            switch (uMsg)
            {
            case WM_DESTROY:{
                PostQuitMessage(0);
                return 0;
                break;
            }
            case WM_SIZE:{
                //todo
            }
            // Both halves of a keystroke are reported. A program that only
            // sees WM_KEYDOWN cannot tell held from tapped, and has to rely
            // on auto-repeat, which does not start for ~250 ms and then runs
            // at ~31/s - far too coarse to steer anything with.
            case WM_KEYDOWN:
            case WM_KEYUP:
                {
                    Screen* self = reinterpret_cast<Screen*>(
                        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
                    );
                    if (!self) {
                        return DefWindowProcW(hwnd, uMsg, wParam, lParam);
                    }
                    Event e;
                    e.message = uMsg;                   // WM_KEYDOWN or WM_KEYUP
                    e.key = static_cast<int>(wParam);   // virtual-key code
                    self->events.push(e);
                    return 0;
                }
            case WM_LBUTTONDOWN:
                {
                    Screen* self = reinterpret_cast<Screen*>(
                        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
                    );
                    if (!self) {
                        return DefWindowProcW(hwnd, uMsg, wParam, lParam);
                    }
                    Event e;
                    e.message = WM_LBUTTONDOWN;
                    // The click's own position, already in client coords.
                    e.x = static_cast<int>(static_cast<short>(LOWORD(lParam)));
                    e.y = static_cast<int>(static_cast<short>(HIWORD(lParam)));
                    self->events.push(e);
                    return 0;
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

                    SetDIBitsToDevice(
                        hdc,
                        0, 0,                    // destination position
                        self->width, self->height, // width and height
                        0, 0,                    // source position
                        0,                       // starting scan line
                        self->height,            // number of scan lines
                        self->canvas,
                        &bmi,
                        DIB_RGB_COLORS
                    );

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