#pragma once

#include "cinematic.h"
#include "core/device/swapchain.h"
#include "runtime/i_game_callbacks.h"
#include "render/output/recording.h"
#include "scene/camera.h"
#include "scene/camera/camera_rig.h"
#include <string>
#include <vector>

class BlackholeApp final : public GameRuntime::IGameCallbacks
{
public:
    explicit BlackholeApp(bool video_hdr = false) : _video_hdr(video_hdr) {}
    using Output = SwapchainManager::Output;
    bool run(Output output, const std::string &capture_path, bool verify_display);

    void on_init(GameRuntime::Runtime &runtime) override;
    uint32_t on_pre_input() override { return _capture ? UINT32_MAX : 0u; }
    void on_update(float dt) override;
    void on_fixed_update(float) override {}
    void on_shutdown() override;

private:
    struct SceneModel
    {
        std::string name;
        bool visible = true;
    };

    struct ModelInput
    {
        char path[1024]{};
        char name[128]{};
        glm::vec3 position{2.5f, 0.0240f, -2.0f};
        glm::vec3 rotation{0.0f};
        glm::vec3 scale{1.0f};
    };

    bool load_model();
    void draw_models();
    void set_models_visible(bool visible);
    void draw_ui();
    void draw_minimap();
    void draw_display();
    void toggle_recording();
    void update_output();
    void request_output(Output output);
    void reset_orbit(const glm::dvec3 &target);
    void set_free_camera(bool enabled);
    void start_cinematic();
    void stop_cinematic();
    void sample_cinematic();
    GameRuntime::Runtime *_runtime = nullptr;
    bool _show_ui = true;
    std::vector<SceneModel> _models;
    ModelInput _model_input;
    std::string _model_error;
    Cinematic::Preset _preset = Cinematic::Preset::SpiralDive;
    bool _cinematic = false;
    bool _playing = false;
    float _shot_time = 0.0f;
    float _near_radius = 1.25f;
    float _disk_start = 0.0f;
    float _disk_rate = 1.0f;
    Camera _saved_camera;
    CameraMode _saved_mode = CameraMode::Orbit;
    bool _saved_stars = true;
    bool _saved_shift = true;
    bool _saved_lensing = true;
    bool _show_minimap = true;
    bool _keep_minimap = false;
    glm::uvec2 _render_size{};
    bool _toggle_fullscreen = false;
    render_output::Recording _recording{"blackhole"};
    bool _video_hdr = false;
    std::shared_ptr<render_output::FrameCapture> _capture;
    render_output::DisplayCheck _display_check;
    bool _verify_display = false;
    bool _capture_done = false;
    Output _preferred_hdr = Output::ScRGB;
    Output _preferred_sdr = Output::SDR;
};
