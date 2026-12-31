#pragma once

#include "common.hpp"
#include "camera.hpp"
#include "constants.hpp"
#include "window.hpp"
#include "settings.hpp"
#include "shader.hpp"
#include "chunk_factory.hpp"
#include "chunk_manager.hpp"
#include "skybox.hpp"
#include "player.hpp"
#include "perlin_noise.hpp"
#include "mvp.hpp"
#include "utils.hpp"
#include "crosshair.hpp"

class Game
{
public:
    // Special member functions
    Game();
    ~Game();
    Game(const Game &game) = delete;
    Game &operator=(const Game &game) = delete;
    Game(Game &&game) = delete;
    Game &operator=(Game &&game) = delete;

private:
    // Member variables
    GLXContext glx;         // OpenGL Context
    KCWindow kc_win;        // KingCraft window
    KCWindow imgui_win;     // ImGui window
    std::thread fps_thread; // Thread for tracking game FPS

    // TODO: Not a fan of having these here...
    Shader block_shader;
    Shader skybox_shader;

    // General
    void generate_terrain();
    void process_chunk_mesh_updates();
    void check_collision();
    void apply_gravity();
    void process_events();
    void render_frame(SkyBox &skybox);
    void cleanup();
};
