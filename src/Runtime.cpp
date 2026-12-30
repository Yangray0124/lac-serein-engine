#include <filesystem>
#include <fstream>
#include <runtime/Runtime.h>
using namespace DirectX;
namespace runtime
{
void View::Update(float dt)
{
    if (++frames == 1)
        start();
    tick(dt);
    std::fill_n(input.taps, 256, false);
    input.mouseX = input.mouseY = input.wheel = 0;
    if (dt > 0)
        fps = 0.95f * fps + 0.05f / dt;
    wi::RenderPath3D::Update(dt);
}
void FlyCamera::update(wi::scene::CameraComponent &cam, const Input &input, float dt)
{
    speed = std::clamp(speed * powf(1.2f, input.wheel), 0.1f, 800.f);
    yaw += input.mouseX * sensitivity;
    pitch = std::clamp(pitch - input.mouseY * sensitivity, -1.54f, 1.54f);

    XMFLOAT3 dir = {sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)};
    float distance = speed * std::min(dt, 0.08f) * (input.keys[VK_SHIFT] ? 5 : 1);
    float forward = distance * (input.keys['W'] - input.keys['S']),
          right = distance * (input.keys['D'] - input.keys['A']);
    pos.x += forward * dir.x + right * cosf(yaw);
    pos.y += forward * dir.y + distance * (input.keys['E'] - input.keys['Q']);
    pos.z += forward * dir.z - right * sinf(yaw);
    cam.Eye = pos;
    cam.At = dir;
    cam.Up = {0, 1, 0};
    cam.UpdateCamera();
}
namespace
{
POINT last{};
bool dragging = false, relative = false;
struct Host final : wi::Application
{
    View *view = nullptr;
    void Initialize() override
    {
        wi::Application::Initialize();
        view->init(canvas);
        view->Load();
        ActivatePath(view);
    }
} app;

// Borderless window covering the monitor. The swap chain follows through WM_SIZE.
void setFullscreen(HWND h, bool enabled)
{
    static WINDOWPLACEMENT windowed{sizeof(WINDOWPLACEMENT)};
    if (enabled)
    {
        MONITORINFO area{sizeof(MONITORINFO)};
        GetWindowPlacement(h, &windowed);
        if (!GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &area)) return;
        const RECT &r = area.rcMonitor;
        SetWindowLongPtrW(h, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(h, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED);
    }
    else
    {
        SetWindowLongPtrW(h, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPlacement(h, &windowed);
        SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}

LRESULT CALLBACK windowProc(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    auto &input = app.view->input;
    POINT point = {short(LOWORD(l)), short(HIWORD(l))};
    switch (msg)
    {
    case WM_SIZE:
    case WM_DPICHANGED:
        // alwaysactive keeps rendering without focus, so its buffers must follow the window too.
        if ((app.is_window_active || wi::arguments::HasArgument("alwaysactive")) && !IsIconic(h))
            app.SetWindow(h);
        break;
    case WM_INPUT:
    {
        wi::input::rawinput::ParseMessage((void *)l);
        if (dragging && GetCapture() == h)
        {
            RAWINPUT raw{};
            UINT bytes = sizeof(raw);
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(l), RID_INPUT, &raw, &bytes,
                                sizeof(RAWINPUTHEADER)) != UINT(-1) && raw.header.dwType == RIM_TYPEMOUSE &&
                !(raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE))
            {
                relative = true;
                input.mouseX += raw.data.mouse.lLastX;
                input.mouseY += raw.data.mouse.lLastY;
            }
        }
        return DefWindowProc(h, msg, w, l);
    }
    case WM_SETFOCUS:
        app.is_window_active = true;
        break;
    case WM_KILLFOCUS:
        app.is_window_active = false;
        input = {};
        if (GetCapture() == h) ReleaseCapture();
        dragging = false;
        break;
    case WM_CAPTURECHANGED:
        dragging = false;
        break;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        relative = false;
        last = point;
        dragging = true;
        SetCapture(h);
        break;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        if (w & (MK_LBUTTON | MK_RBUTTON)) break;
        dragging = false;
        ReleaseCapture();
        break;
    case WM_MOUSEMOVE:
        if (dragging && !relative)
        {
            input.mouseX += point.x - last.x;
            input.mouseY += point.y - last.y;
            last = point;
        }
        break;
    case WM_MOUSEWHEEL:
        input.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.f;
        break;
    case WM_SYSKEYDOWN:
        if (w == VK_RETURN && !(l & (1 << 30)))
        {
            wi::graphics::GetDevice()->WaitForGPU();
            setFullscreen(h, (GetWindowLongPtrW(h, GWL_STYLE) & WS_CAPTION) == WS_CAPTION);
            return 0;
        }
        return DefWindowProc(h, msg, w, l);
    case WM_SYSCHAR:
        if (w == VK_RETURN) return 0;
        return DefWindowProc(h, msg, w, l);
    case WM_KEYDOWN:
        if (w == VK_ESCAPE)
        {
            DestroyWindow(h);
            return 0;
        }
        if (w < 256 && !input.keys[w])
            input.taps[w] = input.keys[w] = true;
        break;
    case WM_KEYUP:
        if (w < 256)
            input.keys[w] = false;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProc(h, msg, w, l);
    }
    return 0;
}
} // namespace
void capture(const char *file)
{
    auto gpu = wi::graphics::GetDevice();
    gpu->WaitForGPU();
    wi::helper::screenshot(gpu->GetBackBuffer(&app.swapChain), file);
}
int run(const wchar_t *title, View &view, LPWSTR args)
{
    app.view = &view;
    auto instance = GetModuleHandleW(nullptr);
    try
    {
        wchar_t path[MAX_PATH];
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        std::filesystem::current_path(std::filesystem::path(path).parent_path());
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        wi::arguments::Parse(args);
        wi::renderer::SetShaderSourcePath("shaders/");
        wi::renderer::SetShaderPath("shadercache/");
        std::filesystem::create_directories("shadercache");
        WNDCLASSW wc{};
        wc.lpfnWndProc = windowProc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"RuntimeWindow";
        if (!RegisterClassW(&wc))
            throw std::runtime_error("RegisterClass failed");
        int width = std::min(1600, GetSystemMetrics(SM_CXSCREEN) - 80);
        int height = std::min(width * 9 / 16, GetSystemMetrics(SM_CYSCREEN) - 120);
        HWND h =
            CreateWindowW(wc.lpszClassName, title, WS_OVERLAPPEDWINDOW, (GetSystemMetrics(SM_CXSCREEN) - width) / 2, 32,
                          width, height, nullptr, nullptr, instance, nullptr);
        if (!h)
            throw std::runtime_error("CreateWindow failed");
        ShowWindow(h, SW_SHOW);
        app.SetWindow(h);
        if (wi::arguments::HasArgument("fullscreen")) setFullscreen(h, true);
        std::ofstream log("viewer.log");
        log << wi::graphics::GetDevice()->GetAdapterName() << std::endl;
        MSG msg{};
        while (msg.message != WM_QUIT)
        {
            if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            else
            {
                app.Run();
                if (view.frames)
                    view.afterFrame(h, log);
                if (view.frames == 1 || (view.frames > 0 && view.frames % 300 == 0))
                    log << view.frames << " frames, FPS " << view.fps << ", shader errors "
                        << wi::renderer::GetShaderErrorCount() << ", missing " << wi::renderer::GetShaderMissingCount()
                        << std::endl;
            }
        }
        wi::jobsystem::ShutDown();
        return 0;
    }
    catch (const std::exception &e)
    {
        std::ofstream("error.log") << e.what() << std::endl;
        MessageBoxA(nullptr, e.what(), "Runtime", MB_ICONERROR);
        return 1;
    }
}
} // namespace runtime
