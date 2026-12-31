/**
 * @file game.cpp
 * @author Neil Kingdom
 * @since 14-10-2024
 * @version 1.0
 * @brief Oversees the execution of the game.
 */

#include "game.hpp"

static bool query_pointer_location = true;
static float delta_time; // In seconds
static float fps_ms;
static auto fps_count = std::atomic<unsigned>(0);

static Camera pov_cam{};
static Mvp mvp(pov_cam);
static Player player(pov_cam);
// For generating new chunk meshes
static std::queue<ChunkMapKey> chunk_queue{};
// For updating deferred chunk mesh updates
static std::queue<std::shared_ptr<Chunk>> mesh_update_queue{};

/**
 * @brief OpenGL callback for logging events.
 * @since 14-10-2024
 * @param[in] source Source of the event
 * @param[in] type The type/level of the message
 * @param[in] id Identifier for the message category
 * @param[in] severity The level of severity of the message
 * @param[in] length Size of the message
 * @param[in] msg Message text
 * @param[in] args Additional optional arguments
 */
static void GLAPIENTRY debug_callback(
   GLenum source,
   GLenum type,
   GLuint id,
   GLenum severity,
   GLsizei length,
   const GLchar *msg,
   const void *args
)
{
    // Unused
    (void)source;
    (void)id;
    (void)length;
    (void)args;

    std::cout
        << "debug_callback(): "
        << "\ntype = "     << ((type == GL_DEBUG_TYPE_ERROR) ? "GL ERROR" : "GL INFO")
        << "\nseverity = " << severity
        << "\nmessage = "  << msg
        << std::endl;
}

/**
 * @brief Default constructor for Game class.
 * @since 14-10-2024
 */
Game::Game()
{
    Settings &settings = Settings::get_instance();

    fps_ms = (float)KC::SEC_AS_MS.count() / settings.tgt_fps;

    /*** Create windows and create OpenGL context ***/

    this->kc_win = create_window("KingCraft", 1920, 1080);
    this->glx = create_opengl_context(this->kc_win);

//#ifdef DEBUG
#if 0
    this->imgui_win = create_window("ImGui", 400, 400);
    settings.init_imgui(imgui_win);
#endif

    /*** Bind graphics drivers to OpenGL API specification ***/

    glXMakeCurrent(this->kc_win.dpy, this->kc_win.win, this->glx);
    if (glewInit() != GLEW_OK)
    {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return;
    }

    /*** OpenGL options ***/

    // Enable debug logging
#if 0
//#ifdef DEBUG
    glEnable(GL_DEBUG_OUTPUT);
    if (glDebugMessageCallback)
    {
        glDebugMessageCallback(debug_callback, nullptr);
    }
    else
    {
        std::cerr << "WARNING: glDebugMessageCallback() is unavailable!" << std::endl;
    }
#endif

    // Enable depth buffering
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Enable culling
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);

    // Enable wireframe
    //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    /*** Create texture atlas ***/

    Texture texture_atlas("res/textures/texture_atlas.png", GL_NEAREST, GL_NEAREST);

    /*** Create skybox ***/

    auto skybox_tex_paths = std::array<std::filesystem::path, KC::CUBE_FACES>{
        "res/textures/skybox_right.png",
        "res/textures/skybox_left.png",
        "res/textures/skybox_front.png",
        "res/textures/skybox_back.png",
        "res/textures/skybox_top.png",
        "res/textures/skybox_bottom.png"
    };
    //auto skybox_tex_paths = std::array<std::filesystem::path, KC::CUBE_FACES>{};
    //std::fill(skybox_tex_paths.begin(), skybox_tex_paths.end(), "res/textures/test_skybox.png");
    SkyBox skybox(skybox_tex_paths, GL_LINEAR, GL_LINEAR);

    /*** Create shader programs ***/

    this->block_shader  = Shader("res/shaders/block.vs", "res/shaders/block.fs");
    this->skybox_shader = Shader("res/shaders/skybox.vs", "res/shaders/skybox.fs");

    /*** Other setup ***/

    // Set RNG seed
    srandom(settings.seed);

    // Start thread for tracking FPS
    this->fps_thread = std::thread([&]() {
        while (settings.is_running)
        {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            std::cout << "FPS: " << fps_count.exchange(0) << std::endl;
        }
    });

    /*** Game loop ***/

    // Constructor requires OpenGL context to be initialized
    ChunkManager &chunk_mgr = ChunkManager::get_instance();

    while (settings.is_running)
    {
        auto start = std::chrono::steady_clock::now();

        process_events();
        player.apply_gravity(delta_time);
        player.update_movement(pov_cam, delta_time);
        pov_cam.calculate_view_matrix();

        generate_terrain();
        process_chunk_mesh_updates();
        chunk_mgr.bind_terrain_mesh();

        render_frame(skybox);

#if 0
//#ifdef DEBUG
        // Update ImGui window once per 5 frames
        if (fps % 5 == 0)
        {
            glXMakeCurrent(this->imgui_win.dpy, this->imgui_win.win, this->glx);
            settings.process_imgui_events(this->imgui_win);
            settings.render_imgui_frame(this->imgui_win, camera);
            glXMakeCurrent(this->kc_win.dpy, this->kc_win.win, this->glx);
        }
#endif

        auto end = std::chrono::steady_clock::now();
        delta_time = std::chrono::duration<float>(end - start).count();
    }
}

/**
 * @brief Default destructor for Game class.
 * @since 14-10-2024
 */
Game::~Game()
{
    this->fps_thread.join();

    /*** ImGui window ***/

#if 0
//#ifdef DEBUG
    // Destroy context
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplX11_Shutdown();
    ImGui::DestroyContext();

    // Destroy window, colormap, and display
    XDestroyWindow(this->imgui_win.dpy, this->imgui_win.win);
    XFreeColormap(this->imgui_win.dpy, this->imgui_win.xwa.colormap);
    XCloseDisplay(this->imgui_win.dpy);
#endif

    /*** KingCraft window ***/

    // Destroy context
    glXMakeCurrent(this->kc_win.dpy, None, NULL);
    glXDestroyContext(this->kc_win.dpy, this->glx);

    // Restore normal cursor and free the custom one
    XFreePixmap(this->kc_win.dpy, this->kc_win.cur.pixmap);
    XUndefineCursor(this->kc_win.dpy, XDefaultRootWindow(this->kc_win.dpy));
    Cursor default_cursor = XCreateFontCursor(this->kc_win.dpy, XC_arrow);
    XDefineCursor(this->kc_win.dpy, XDefaultRootWindow(this->kc_win.dpy), default_cursor);
    XFreeCursor(this->kc_win.dpy, default_cursor);

    // Turn auto-repeat keys back on
    XAutoRepeatOn(kc_win.dpy);

    // Destroy window, colormap, and display
    XDestroyWindow(this->kc_win.dpy, this->kc_win.win);
    XFreeColormap(this->kc_win.dpy, this->kc_win.xwa.colormap);
    XCloseDisplay(this->kc_win.dpy);
}

/**
 * @brief Generates terrain according to the specified render distance.
 * TODO: params
 */
void Game::generate_terrain()
{
    Settings &settings = Settings::get_instance();
    ChunkManager &chunk_mgr = ChunkManager::get_instance();
    ChunkFactory &chunk_factory = ChunkFactory::get_instance();

    float time_elapsed_ms;
    const float frame_budget = 0.4f; // 40%
    auto start = std::chrono::steady_clock::now();

    // 1. Obtain visible chunk area
    Vec2_t top_left = { .v = {
        floorf(pov_cam.v_eye->x / KC::CHUNK_SIZE) - settings.render_distance,
        floorf(pov_cam.v_eye->y / KC::CHUNK_SIZE) - settings.render_distance
    }};
    Vec2_t btm_right = { .v = {
        floorf(pov_cam.v_eye->x / KC::CHUNK_SIZE) + settings.render_distance,
        floorf(pov_cam.v_eye->y / KC::CHUNK_SIZE) + settings.render_distance
    }};

    // 2. Unload chunks that are no longer visible
    std::erase_if(chunk_mgr.GCL.map, [=](const auto &kv_pair)
    {
        const auto &chunk = kv_pair.second;

        // Can't unload if chunk contains folliage for another chunk that hasn't been unloaded yet
        return (!chunk->tree_ref.expired()) ? false
            : !pov_cam.is_chunk_in_visible_radius(chunk->location);
    });

    // TODO: Gather z coordinate based on biome (min, max) chunk height
    // 3. Queue new chunks that need to be loaded
    for (int z = 8; z <= 10; ++z)
    {
        for (int y = top_left.y; y < btm_right.y; ++y)
        {
            for (int x = top_left.x; x < btm_right.x; ++x)
            {
                chunk_queue.push(ChunkMapKey((Vec3_t){ .v = { (float)x, (float)y, (float)z }}));
            }
        }
    }

    // 4. Generate as many chunks as possible given frame budget
    while (!chunk_queue.empty())
    {
        auto next = chunk_queue.front();
        chunk_queue.pop();
        Vec3_t chunk_location{ .v = { (float)next.x, (float)next.y, (float)next.z }};

        // Only process chunks that are still within visible radius and don't already exist in the GCL
        if (pov_cam.is_chunk_in_visible_radius(chunk_location)
            && !chunk_mgr.GCL.contains(chunk_location))
        {
            auto chunk = chunk_factory.make_chunk(chunk_location);
            chunk_mgr.GCL.insert(chunk);
            mesh_update_queue.push(chunk);

            // Plant trees
            if (chunk->location.z > ((float)KC::SEA_LEVEL / KC::CHUNK_SIZE))
            {
                auto deferred_chunks = chunk_mgr.plant_trees(chunk);
                for (auto &deferred : deferred_chunks.values())
                {
                    mesh_update_queue.push(deferred);
                }
            }
        }

        auto end = std::chrono::steady_clock::now();
        time_elapsed_ms = std::chrono::duration<float, std::milli>(end - start).count();
        if (time_elapsed_ms >= (fps_ms * frame_budget))
        {
            break;
        }
    }
}

void Game::process_chunk_mesh_updates()
{
    float time_elapsed_ms;
    const float frame_budget = 0.2f; // 20%
    auto start = std::chrono::steady_clock::now();

    while (!mesh_update_queue.empty())
    {
        auto next = mesh_update_queue.front();
        mesh_update_queue.pop();
        next->update_mesh();

        auto end = std::chrono::steady_clock::now();
        time_elapsed_ms = std::chrono::duration<float, std::milli>(end - start).count();
        if (time_elapsed_ms >= (fps_ms * frame_budget))
        {
            break;
        }
    }
}

/**
 * @brief Processes window events in the queue until there aren't any left.
 * @since 02-03-2024
 * @param[in,out] camera The active camera which will be updated on MotionNotify events
 * TODO: params
 */
void Game::process_events()
{
    Settings &settings = Settings::get_instance();

    while (XPending(kc_win.dpy) > 0)
    {
        // Blocks until event is received
        XNextEvent(kc_win.dpy, &kc_win.xev);

        switch (kc_win.xev.type)
        {
            // Window was resized
            case ConfigureNotify:
            {
                if (kc_win.xev.xconfigure.window == kc_win.win)
                {
                    kc_win.xwa.width = kc_win.xev.xconfigure.width;
                    kc_win.xwa.height = kc_win.xev.xconfigure.height;
                    settings.aspect = (float)kc_win.xwa.width / (float)kc_win.xwa.height;
                }
                break;
            }
            // Window was being overlapped by another window, but is now exposed
            case Expose:
            {
                // Set affine transform for viewport based on window width/height
                XGetWindowAttributes(kc_win.dpy, kc_win.win, &kc_win.xwa);
                glViewport(0, 0, kc_win.xwa.width, kc_win.xwa.height);
                break;
            }
            // Mouse was moved
            case MotionNotify:
            {
                // Only perform this check every other frame
                query_pointer_location = !query_pointer_location;
                if (query_pointer_location)
                {
                    pov_cam.update_rotation_from_pointer(kc_win);
                }
                break;
            }
            // Key was pressed
            case KeyPress:
            {
                KeySym sym = XLookupKeysym(&kc_win.xev.xkey, 0);
                if (key_binds.find(sym) != key_binds.end())
                {
                    SET_BIT(key_mask, key_binds.at(sym));
                }

                if (IS_BIT_SET(key_mask, KeyAction::EXIT_GAME))
                {
                    settings.is_running = false;
                }
                break;
            }
            // Key was released
            case KeyRelease:
            {
                KeySym sym = XLookupKeysym(&kc_win.xev.xkey, 0);
                if (key_binds.find(sym) != key_binds.end())
                {
                    UNSET_BIT(key_mask, key_binds.at(sym));
                }
                break;
            }
            // Mouse button was pressed
            case ButtonPress:
            {
                break;
            }
            // Mouse button was released
            case ButtonRelease:
            {
                auto block = pov_cam.cast_ray();
                if (block != std::nullopt)
                {
                    std::cout << "Ray did collide" << std::endl;
                }
                else
                {
                    std::cout << "Ray did not collide" << std::endl;
                }

                break;
            }
            default:
            {
                break;
            }
        }
    }
}

/**
 * @brief Renders the current game frame.
 * TODO: params
 */
void Game::render_frame(SkyBox &skybox)
{
    Settings &settings = Settings::get_instance();
    ChunkManager &chunk_mgr = ChunkManager::get_instance();

    Crosshair crosshair;

    unsigned u_model, u_view, u_proj;

    glClearColor(1.0f, 1.0, 1.0f, 1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /*** Render terrain ***/

    block_shader.bind();

    // Model
    mvp.m_model = qm_m4_ident;
    u_model = glGetUniformLocation(block_shader.id, "model");
    glUniformMatrix4fv(u_model, 1, GL_TRUE, (float*)mvp.m_model.m);

    // View
    u_view = glGetUniformLocation(block_shader.id, "view");
    glUniformMatrix4fv(u_view, 1, GL_TRUE, (float*)mvp.m_view->m);

    // Projection
    mvp.m_proj = qm_m4_projection(
        settings.aspect,
        settings.fov,
        settings.znear,
        settings.zfar
    );
    u_proj = glGetUniformLocation(block_shader.id, "proj");
    glUniformMatrix4fv(u_proj, 1, GL_TRUE, (float*)mvp.m_proj.m);

    // Issue draw call
    glBindVertexArray(chunk_mgr.terrain_mesh.vao);
    glDrawArrays(GL_TRIANGLES, 0, chunk_mgr.terrain_mesh.vertices.size());
    glBindVertexArray(0);

    block_shader.unbind();

    /*** Render skybox ***/

    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    skybox_shader.bind();

    // Model
    mvp.m_model = qm_m4_translate(pov_cam.v_eye->x, pov_cam.v_eye->y, pov_cam.v_eye->z);
    u_model = glGetUniformLocation(skybox_shader.id, "model");
    glUniformMatrix4fv(u_model, 1, GL_TRUE, (float*)mvp.m_model.m);

    // View
    u_view = glGetUniformLocation(skybox_shader.id, "view");
    glUniformMatrix4fv(u_view, 1, GL_TRUE, (float*)mvp.m_view->m);

    // Projection
    u_proj = glGetUniformLocation(skybox_shader.id, "proj");
    glUniformMatrix4fv(u_proj, 1, GL_TRUE, (float*)mvp.m_proj.m);

    // Issue draw call
    glBindVertexArray(skybox.mesh.vao);
    glDrawArrays(GL_TRIANGLES, 0, skybox.mesh.vertices.size());
    glBindVertexArray(0);

    skybox_shader.unbind();

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);

    crosshair.draw();

    // Blit
    glFlush();

    // Update FPS thread
    fps_count++;
}
