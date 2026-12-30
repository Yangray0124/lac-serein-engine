#pragma once
#include "WickedEngine.h"
#include <algorithm>
#include <cmath>
#include <ostream>

namespace runtime
{
struct Input
{
    bool keys[256]{}, taps[256]{};
    float mouseX = 0, mouseY = 0, wheel = 0;
};
struct FlyCamera
{
    DirectX::XMFLOAT3 pos{0, 0, -5};
    float yaw = 0, pitch = 0, speed = 5, sensitivity = 0.003f;
    void update(wi::scene::CameraComponent &, const Input &, float dt);
};
struct View : wi::RenderPath3D
{
    Input input;
    uint64_t frames = 0;
    float fps = 0;
    virtual void start() = 0;
    virtual void tick(float dt) = 0;
    virtual void afterFrame(HWND, std::ostream &)
    {
    }
    void Update(float dt) final;
};
void capture(const char *filename);
int run(const wchar_t *title, View &view, LPWSTR args);
} // namespace runtime
