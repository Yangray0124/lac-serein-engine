#include <runtime/Runtime.h>

struct Demo final : runtime::View
{
    runtime::FlyCamera fly;
    wi::ecs::Entity cube{};
    void start() override
    {
        wi::renderer::SetOcclusionCullingEnabled(false);
        cube = scene->Entity_CreateCube("Cube");
        scene->materials.GetComponent(cube)->SetBaseColor({0.08f, 0.54f, 0.73f, 1});
        auto &sky = scene->weathers.Create(wi::ecs::CreateEntity());
        sky.SetRealisticSky();
        sky.ambient = {0.25f, 0.28f, 0.34f};
        auto sun = scene->Entity_CreateLight("Key", {}, {1, 1, 1}, 6, 100, wi::scene::LightComponent::DIRECTIONAL);
        scene->transforms.GetComponent(sun)->RotateRollPitchYaw(DirectX::XMFLOAT3{-0.8f, 0, 0.65f});
        fly.pos = {0, 1, -5};
        fly.pitch = -0.2f;
    }
    void tick(float dt) override
    {
        scene->transforms.GetComponent(cube)->RotateRollPitchYaw(DirectX::XMFLOAT3{0, dt, 0});
        fly.update(*camera, input, dt);
    }
    void afterFrame(HWND window, std::ostream &) override
    {
        if (frames == 600 && wi::arguments::HasArgument("verify"))
        {
            runtime::capture("cube.jpg");
            PostMessage(window, WM_CLOSE, 0, 0);
        }
    }
};
int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR args, int)
{
    static Demo demo;
    return runtime::run(L"Hello Cube", demo, args);
}


