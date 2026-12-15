#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <cmath>
#include <ctime>
#include <cerrno>
#include <filesystem>
//#include <poll.h>
//#include <unistd.h>
#include <sstream>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

#include "Math.hpp"
#include "RenderWindow.hpp"
#include "TextureManager.hpp"
#include "Physics.hpp"
#include "Ball.hpp"
#include "Area.hpp"
#include "Utils.hpp"
#include "Font.hpp"

#define EFFECT_CHANGE_RATE 1.0f
#define POWER_DIVDER 2
#define POWER_MULTIPLIER 20.0f

static Vector2f window_size = Vector2f(1080, 720);

static std::mutex g_input_mutex;
static std::queue<std::string> g_input_lines;

bool init()
{
    //Used only for Linux Ubuntu, if not used, no sound will be played
    //SDL_AudioInit("ALSA");
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		std::cout << "SDL_Init HAS FAILED: " << SDL_GetError() << std::endl;
        return false;
    }
    /*if (!MIX_Init()) {
        std::cout << "MIX_Init HAS FAILED: " << SDL_GetError() << std::endl;
        return false;
    }*/
    if (!TTF_Init()) {
        std::cout << "TTF_init HAS FAILED: " << SDL_GetError() << std::endl;
        return false;
    }
	std::cout << "Everything has initialized sucessfully!" << std::endl;
    return true;
}

static bool SDLinit = init();

static RenderWindow window("Pool", window_size.x, window_size.y);

static float width = window.getWindowSize().x;
static float height = window.getWindowSize().y;

static TextureManager texture_manager(window);

static BallManager ball_manager(texture_manager);

static FontManager font_manager("res/font/8-BIT.ttf");

static std::vector<Area> holes = {
    Area(std::vector<Vector2f>{
        Vector2f(32, 164),
        Vector2f(69, 127),
        Vector2f(91, 149),
        Vector2f(83, 177),
        Vector2f(54, 186)
    }),
    Area(std::vector<Vector2f>{
        Vector2f(32, 555),
        Vector2f(69, 592),
        Vector2f(91, 570),
        Vector2f(83, 542),
        Vector2f(54, 533)
    }),
    Area(std::vector<Vector2f>{
        Vector2f(524, 603),
        Vector2f(555, 603),
        Vector2f(564, 577),
        Vector2f(546, 561),
        Vector2f(533, 561),
        Vector2f(515, 577)
    }),
    Area(std::vector<Vector2f>{
        Vector2f(997, 543),
        Vector2f(988, 571),
        Vector2f(1009, 592),
        Vector2f(1046, 555),
        Vector2f(1025, 534)
    }),
    Area(std::vector<Vector2f>{
        Vector2f(996, 177),
        Vector2f(1024, 186),
        Vector2f(1046, 164),
        Vector2f(1009, 127),
        Vector2f(987, 149)
    }),
    Area(std::vector<Vector2f>{
        Vector2f(546, 158),
        Vector2f(533, 158),
        Vector2f(515, 142),
        Vector2f(524, 117),
        Vector2f(555, 117),
        Vector2f(564, 142)
    })
};

static std::vector<Vector2f> area_corners = {
    Vector2f(68,200),
    Vector2f(68,519),
    Vector2f(32,555),
    Vector2f(69,592),
    Vector2f(105,556),
    Vector2f(509,556),
    Vector2f(524,603),
    Vector2f(555,603),
    Vector2f(570,556),
    Vector2f(973,556),
    Vector2f(1009,592),
    Vector2f(1046,555),
    Vector2f(1011,520),
    Vector2f(1011,199),
    Vector2f(1046,164),
    Vector2f(1009,127),
    Vector2f(973,163),
    Vector2f(570,163),
    Vector2f(555,117),
    Vector2f(524,117),
    Vector2f(509,163),
    Vector2f(105,163),
    Vector2f(69,127),
    Vector2f(32,164)
};

static Area tabel_area(area_corners);

static BallUtils ball_utils(texture_manager, ball_manager, window_size);

static PhysicsHandler physics_handler(ball_manager, tabel_area);

static float frame_time = 0;

static Uint64 current_tick = SDL_GetPerformanceCounter();
static Uint64 last_tick = 0;
static double delta_time_test = 0;

static bool game_running = true;

static int game_state = MENU;

void graphics()
{
    window.clear();

    const Vector2f screen_size = window.getWindowSize();
    const Vector2f table_center = Vector2f(screen_size.x/2, screen_size.y/2);
    std::string shot_text_str = "Shots: " + std::to_string(ball_utils.getShots());
    const char* shot_text = shot_text_str.c_str();

    if (game_state == TEST)
    {
        // Ball debugging info: posX, posY, velX, velY, angVelX, angVelY, angVelZ
        std::unordered_map<int, Ball> balls = ball_manager.getBalls();
        for(auto it = balls.begin(); it!=balls.end();){
            std::string ball_info_str = "Ball " + std::to_string(it->first) + ": pos(" + std::to_string(it->second.getPosition().x) + ", " + std::to_string(it->second.getPosition().y) + "), vel(" + std::to_string(it->second.getVelocity().x) + ", " + std::to_string(it->second.getVelocity().y) + "), angVel(" + std::to_string(it->second.getAngularVelocity().x) + ", " + std::to_string(it->second.getAngularVelocity().y) + ", " + std::to_string(it->second.getAngularVelocity().z) + "), relVel(" + std::to_string(it->second.getRelativeVelocity().x) + ", " + std::to_string(it->second.getRelativeVelocity().y) + ", " + std::to_string(it->second.getRelativeVelocity().z) + ")";
            const char* ball_info = ball_info_str.c_str();
            window.renderText(10, 50 + (it->first * 20), ball_info, font_manager.get(12), SDL_Color{255, 255, 255, 255});
            ++it;
        }
    }

    switch (game_state)
    {
    case MENU:
        // Render menu

        window.renderTextCenter(screen_size.x/2,100, "Pool", font_manager.get(32), SDL_Color{255, 255, 255, 255});
        window.renderText(100,screen_size.y/2-100, "Start Game", font_manager.get(20), SDL_Color{255, 255, 255, 255});
        window.renderText(100,screen_size.y/2, "Highscores", font_manager.get(20), SDL_Color{255, 255, 255, 255});
        window.renderText(100,screen_size.y/2+100, "Exit", font_manager.get(20), SDL_Color{255, 255, 255, 255});

        break;

    case PLAYING:
        // Render game
        
        window.renderCenter(table_center.x, table_center.y, texture_manager.get("pool_table"));
        
        ball_manager.render(window);

        if(!ball_utils.ballsMoving()){
            window.renderTextCenter(100,30, "Next Ball", font_manager.get(16), SDL_Color{255, 255, 255, 255});
            window.renderTextCenter(400,30, shot_text, font_manager.get(16), SDL_Color{255, 255, 255, 255});
            ball_utils.render(window);
        }

        /*
        window.renderArea(tabel_area);
        for(Area hole : holes){
            window.renderArea(hole);
        }
        */
      
        break;

    case PAUSED:
        // Render pause screen

        break;

    case END:
        // Render end screen

        window.renderTextCenter(screen_size.x/2,100, "Game Over", font_manager.get(32), SDL_Color{255, 255, 255, 255});
        window.renderTextCenter(screen_size.x/2,screen_size.y/2, shot_text, font_manager.get(20), SDL_Color{255, 255, 255, 255});
    case TEST:

        window.renderCenter(table_center.x, table_center.y, texture_manager.get("pool_table"));

        ball_utils.render(window);

        window.renderText(10, 10, "Test Mode", font_manager.get(16), SDL_Color{255, 255, 255, 255});

        ball_manager.render(window);

        break;

    default:
        break;
    }

    window.display();
}

void update()
{

    switch (game_state)
    {
    case MENU:
        // Update menu

        break;

    case PLAYING:
        // Update game
        if(ball_utils.cueballAlive()){
            Vector2f cueball_position = ball_manager.getBall(0).getPosition();
            ball_utils.updateCue(cueball_position);
        };

        //Check Puts
        for(Area hole : holes){
            std::unordered_map<int, Ball> balls = ball_manager.getBalls();
            for(auto it = balls.begin(); it!=balls.end();){
                if(inArea(hole, it->second.getPosition())){
                    if (it->first == 0 && ball_utils.cueballAlive()) {
                        ball_manager.getBall(0).setVelocity(Vector2f(0.0f, 0.0f));
                        ball_manager.getBall(0).setPosition(Vector2f(0, 0));
                        ball_utils.setCueballAlive(false);
                        ball_utils.incrementShots();
                    } else {
                        ball_manager.removeBall(it->first);
                        ball_utils.ballPutted(it->first);
                    }
                    if (ball_manager.getBallAmount() == 1)
                    {
                        game_state = END;
                    }
                    
                }
                ++it;
            }
        }
        

        physics_handler.updatePhysics(frame_time);

        if (!ball_utils.ballsMoving())
        {
            ball_utils.ballsStopped();
        }
        

        break;

    case PAUSED:
        // Update pause screen

        break;

    case TEST:

        ball_utils.updateCue(ball_manager.getBall(0).getPosition());

        physics_handler.updatePhysics(frame_time);

        if (!ball_utils.ballsMoving())
        {
            ball_utils.ballsStopped();
        }

        break;

    default:
        break;
    }
}

bool input(SDL_Event event, Vector2f mouse, bool mouse_down)
{
    bool mouse_clicked = false;
    float cue_rotation = SDL_atan2f(mouse.y - ball_utils.getCuePosition().y, mouse.x - ball_utils.getCuePosition().x) * 180 / PI - 180.0f;

    if (event.button.button == SDL_BUTTON_LEFT && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && !mouse_down)
    {
        mouse_down = true;
        mouse_clicked = true;
    }


    if (event.button.button == SDL_BUTTON_LEFT && event.type == SDL_EVENT_MOUSE_BUTTON_UP)
    {
        mouse_down = false;
    }

    switch (game_state)
    {
    case MENU:
        // Check input on menu
        if (mouse_clicked)
        {
            game_state = PLAYING;
        }
        
        break;
        
    case PLAYING:
        // Check input while playing

        if (!ball_utils.isSpinLocked()) {
            ball_utils.updateCue(cue_rotation);
        }

        if (mouse_clicked)
        {
            ball_utils.setInitialMousePosition(mouse);
            ball_utils.handleMouseInput(mouse, mouse_down);
            //mouse.print();
        }

        if (event.type == SDL_EVENT_KEY_DOWN)
        {
            if (event.key.key == SDLK_R)
            {
                ball_utils.setSpin(Vector2f(0.0f, 0.0f));
                ball_utils.toggleSpinLock(false);
            } 
            if (event.key.key == SDLK_H){
                ball_manager.getBall(0).setPosition(Vector2f(390.0f, 360.0f));
            }
        }

        if (mouse_down)
        {
            ball_utils.handleMouseInput(mouse, mouse_down);
        }

        if(!ball_utils.ballsMoving() && ball_utils.isSpinLocked() && ball_utils.getPower() > 5.0f && !mouse_down){
            float power = ball_utils.getPower() * POWER_MULTIPLIER;
            Vector2f shot_vel = scaleVector2f(rotateVector2f(Vector2f(1, 0), ball_utils.getCueRotation()), power); 
            ball_manager.getBall(0).setVelocity(shot_vel);
            ball_utils.toggleSpinLock(false);
            ball_utils.incrementShots();
        };

        break;

    case PAUSED:
        // Check input on pause screen

        break;

    case END:
        // Check input on end screen

        if (mouse_clicked)
        {
            game_state = MENU;
        }

        break;

    case TEST:
        // Check input while playing

        if (!ball_utils.isSpinLocked()) {
            ball_utils.updateCue(cue_rotation);
        }

        if (mouse_clicked)
        {
            ball_utils.setInitialMousePosition(mouse);
            ball_utils.handleMouseInput(mouse, mouse_down);
            //mouse.print();
        }

        if (event.type == SDL_EVENT_KEY_DOWN)
        {
            if (event.key.key == SDLK_O)
            {
                ball_utils.setSpin(Vector2f(0.0f, 0.0f));
                ball_utils.toggleSpinLock(false);
            }
            if (event.key.key == SDLK_H){
                ball_manager.getBall(0).setPosition(Vector2f(390.0f, 360.0f));
            }
            if (event.key.key == SDLK_R){
                ball_manager.getBall(0).setVelocity(Vector2f(0.0f, 0.0f));
                ball_manager.getBall(0).setPosition(Vector2f(390.0f, 360.0f));

                ball_manager.getBall(2).setVelocity(Vector2f(0.0f, 0.0f));
                ball_manager.getBall(2).setPosition(Vector2f(690.0f, 360.0f));
            }
        }

        if (mouse_down)
        {
            ball_utils.handleMouseInput(mouse, mouse_down);
        }

        if(!ball_utils.ballsMoving() && ball_utils.isSpinLocked() && ball_utils.getPower() > 5.0f && !mouse_down){
            float power = ball_utils.getPower() * POWER_MULTIPLIER;
            // Set velocity
            Vector2f shot_vel = scaleVector2f(rotateVector2f(Vector2f(1, 0), ball_utils.getCueRotation()), power);
            ball_manager.getBall(0).setVelocity(shot_vel);
            // Set angular velocity based on offset
            Vector2f offset = ball_utils.getSpin();
            float av = (5 * lengthVector2f(shot_vel) *lengthVector2f(offset)) / (2*pow(ball_manager.getBall(0).getRadius(), 2));
            float angle = SDL_atan2f(offset.y, offset.x);
            float av_y = av * SDL_sinf(angle);
            float av_z = av * SDL_cosf(angle);
            Vector3f local_av = Vector3f(0.0f, av_y, av_z);
            Vector3f world_av = tableRotateVector3f(local_av, ball_utils.getCueRotation());
            ball_manager.getBall(0).setAngularVelocity(world_av);

            ball_utils.toggleSpinLock(false);
        };

        break;

    default:
        break;
    }

    
    

    return mouse_down;
}

static void stdinReaderThread()
{
    std::string line;
    while (std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::lock_guard<std::mutex> lock(g_input_mutex);
        g_input_lines.push(std::move(line));
    }
    // stdin closed (EOF): thread ends, nothing more will arrive
}

bool pollTerminalCueInput()
{
    static bool reader_started = false;
    if (!reader_started) {
        reader_started = true;
        std::thread(stdinReaderThread).detach();
    }

    if (ball_utils.ballsMoving()) {
        return false;
    }

    std::string line;
    {
        std::lock_guard<std::mutex> lock(g_input_mutex);
        if (g_input_lines.empty()) {
            return false;
        }
        line = std::move(g_input_lines.front());
        g_input_lines.pop();
    }

    std::istringstream iss(line);
    float power, cue_rotation, spin_x, spin_y;
    if (!(iss >> power >> cue_rotation >> spin_x >> spin_y)) {
        std::cout << "Invalid input format." << std::endl;
        return false;
    }

    std::cout << "Input received: " << line << std::endl;
    ball_utils.setPower(power);
    ball_utils.updateCue(cue_rotation);
    ball_utils.setSpin(Vector2f(spin_x, spin_y));
    ball_utils.toggleSpinLock(true);
    return true;
}

/*
bool pollTerminalCueInput()
{
    static std::string input_buffer;
    static bool stdin_open = true;

    if (!stdin_open || ball_utils.ballsMoving()) {
        return false;
    }

    auto apply_input = [](const std::string& line) {
        std::istringstream iss(line);
        float power, cue_rotation, spin_x, spin_y;
        if (!(iss >> power >> cue_rotation >> spin_x >> spin_y)) {
            std::cout << "Invalid input format." << std::endl;
            return false;
        }

        std::cout << "Input received: " << line << std::endl;
        ball_utils.setPower(power);
        ball_utils.updateCue(cue_rotation);
        ball_utils.setSpin(Vector2f(spin_x, spin_y));
        ball_utils.toggleSpinLock(true);
        return true;
    };

    const auto process_buffered_line = [&]() {
        const std::size_t newline = input_buffer.find('\n');
        if (newline == std::string::npos) {
            return false;
        }

        std::string line = input_buffer.substr(0, newline);
        input_buffer.erase(0, newline + 1);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        return apply_input(line);
    };

    if (process_buffered_line()) {
        return true;
    }

    pollfd stdin_fd{STDIN_FILENO, POLLIN, 0};
    const int poll_result = poll(&stdin_fd, 1, 0);
    if (poll_result < 0) {
        if (errno != EINTR) {
            perror("poll stdin");
            stdin_open = false;
        }
        return false;
    }
    if (poll_result == 0) {
        return false;
    }
    if (stdin_fd.revents & (POLLERR | POLLNVAL)) {
        std::cerr << "Terminal input is unavailable." << std::endl;
        stdin_open = false;
        return false;
    }
    if (!(stdin_fd.revents & (POLLIN | POLLHUP))) {
        return false;
    }

    char buffer[256];
    const ssize_t bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));
    if (bytes_read < 0) {
        if (errno != EINTR) {
            perror("read stdin");
            stdin_open = false;
        }
        return false;
    }
    if (bytes_read == 0) {
        stdin_open = false;
        return false;
    }

    input_buffer.append(buffer, static_cast<std::size_t>(bytes_read));
    return process_buffered_line();
}
*/



void executeTerminalCue(bool mouse_down)
{
    if (game_state != TEST || ball_utils.ballsMoving() || !ball_utils.isSpinLocked() || mouse_down) {
        return;
    }

    std::cout << "Cue input executed." << std::endl;
    float power = ball_utils.getPower();
    Vector2f shot_vel = scaleVector2f(rotateVector2f(Vector2f(1, 0), ball_utils.getCueRotation()), power);
    ball_manager.getBall(0).setVelocity(shot_vel);

    Vector2f offset = ball_utils.getSpin();
    float av = (5 * lengthVector2f(shot_vel) * lengthVector2f(offset)) / (2 * pow(ball_manager.getBall(0).getRadius(), 2));
    float angle = SDL_atan2f(offset.y, offset.x);
    float av_y = av * SDL_sinf(angle);
    float av_z = av * SDL_cosf(angle);
    if (av_z < 0.001f && av_z > -0.001f) {
        av_z = 0.00f;
    }
    if (av_y < 0.001f && av_y > -0.001f) {
        av_y = 0.00f;
    }
    Vector3f local_av(0.0f, av_y, av_z);
    Vector3f world_av = tableRotateVector3f(local_av, ball_utils.getCueRotation());

    std::cout << "Setting velocity: (" << shot_vel.x << ", " << shot_vel.y << ")" << std::endl;
    std::cout << "Setting angular velocity: (" << world_av.x << ", " << world_av.y << ", " << world_av.z << ")" << std::endl;

    ball_manager.getBall(0).setAngularVelocity(world_av);

    ball_utils.toggleSpinLock(false);
}

int main( int argc, char *argv[] ) 
{
    srand(time(NULL));

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--test") {
            game_state = TEST;
        }
    }

    std::cout << std::filesystem::current_path() << std::endl;

    //Force max window size
    //window.scaleToScreen();

    window_size = window.getWindowSize();

    if (game_state == TEST)
    {
        std::cout << "Enter cue input: <power> <cue_rotation> <spin_x> <spin_y>" << std::endl;
        ball_manager.addBall(window_size.x*(1-79.0f/110.0f), window_size.y/2, 0);
        ball_manager.addBall(window_size.x*(79.0f/110.0f)+25.0f, window_size.y/2, 2);


    } else {
        ball_utils.initializeBalls(ball_manager, Vector2f(window_size.x*(79.0f/110.0f)+25.0f, window_size.y/2), 25.0f);
        ball_manager.addBall(window_size.x*(1-79.0f/110.0f), window_size.y/2, 0);
    }

    ball_manager.state_change(0);

    int window_refresh_rate = window.getRefreshRate();

    std::cout << "Window Refresh Rate: " << window_refresh_rate << std::endl;

    const float delta_time = 0.01f;
    float accumulator = 0.0f;
    float effect_accumulator = 0.0f;
    float current_time = utils::hireTimeInSeconds();
        
    bool mouse_down = false;

    while(game_running)
    {
        last_tick = current_tick;
        current_tick = SDL_GetPerformanceCounter();
        delta_time_test = (double)((current_tick - last_tick)*1000 / (double)SDL_GetPerformanceFrequency() );

        int start_ticks = SDL_GetTicks();

        float new_time = utils::hireTimeInSeconds();
        frame_time = new_time - current_time;

        current_time = new_time;

        accumulator += frame_time;

        //DEBUG - Enable for frame debug
        //std::cout << new_time << " - " << frame_time << " - " << current_time << " - " << accumulator << " - " << delta_time_test << std::endl;

        SDL_Event event;

        while (accumulator >= delta_time)
        {
            Vector2f mouse;
            SDL_GetMouseState(&mouse.x, &mouse.y);

            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_EVENT_QUIT) 
                {
                    game_running = false;
                }
                mouse_down = input(event, mouse, mouse_down);
            }
            accumulator -= delta_time;
        }

        if (game_state == TEST && pollTerminalCueInput()) {
            mouse_down = false;
        }
        executeTerminalCue(mouse_down);

        update();
        graphics();

        //Effects
        effect_accumulator += frame_time;
        if (effect_accumulator >= EFFECT_CHANGE_RATE) {
            effect_accumulator = 0.0f;
            ball_manager.state_change(-1);
        }
        const float alpha = accumulator / delta_time;

        int frame_ticks = SDL_GetTicks() - start_ticks;

        if (frame_ticks < 1000 / window.getRefreshRate()) {
            SDL_Delay(1000 / window.getRefreshRate() - frame_ticks);
        }
    }

    window.cleanUp();
    font_manager.cleanUp();
    SDL_Quit();
    TTF_Quit();

    return EXIT_SUCCESS;
}
