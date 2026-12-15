#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <cmath>
#include <iostream>
#include <unordered_set>

#include "Ball.hpp"
#include "Math.hpp"
#include "TextureManager.hpp"
#include "RenderWindow.hpp"

#define BALL_AMOUNT 15
#define POWER_DIVDER 3
#define POWER_MULTIPLIER 20.0f
#define MINIMAL_VELOCITY 5.0f
#define DEFAULT_BALL "ball_cue_-1"
#define DEFAULT_DOT "ball_dot"
#define DEFAULT_CUE "pool_cue"
#define DEFAULT_POWER "cue_power"

Ball::Ball(TextureManager& p_texture_manager, float p_x, float p_y, std::string p_texture_name)
    :position(p_x, p_y)
{
    std::string texture_name = p_texture_name + "_";
    texture_front = p_texture_manager.get(texture_name + "0");
    texture_back = p_texture_manager.get(texture_name + "-1");
    effect_state = rand() % 4;
    radius = 10.45f;
    mass = 0.17f;
    flip_distance = PI*radius;
}

void Ball::print(){
    std::cout << "Velocity: ";
    velocity.print();
    std::cout << std::endl;
    std::cout << "Position: ";
    position.print();
    std::cout << std::endl;
}

void Ball::render(RenderWindow& window, TextureManager& p_texture_manager){
    SDL_Texture *shadow;
    SDL_Texture *shine;

    if (effect_state%2 == 0)
        shadow = p_texture_manager.get("shadow");
    else
        shadow = p_texture_manager.get("shadow_alt");

    if (std::floor(effect_state/2) == 0)
        shine = p_texture_manager.get("shine");
    else
        shine = p_texture_manager.get("shine_alt");

    window.render(*this, shadow, shine);
}

BallManager::BallManager(TextureManager& p_texture_manager)
    :s_texture_manager(p_texture_manager)
{

}

void BallManager::addBall(float p_x, float p_y, int p_ball_number) 
{
    if (p_ball_number > BALL_AMOUNT)
        return;

    std::string ball_name = "ball_" + std::to_string(p_ball_number);

    if (p_ball_number == 0)
        ball_name = "ball_cue";

    Ball temp_ball(s_texture_manager, p_x, p_y, ball_name);
    balls.insert({p_ball_number, temp_ball});
}

void BallManager::removeBall(int p_ball_number){
    balls.erase(p_ball_number);
};

void BallManager::render(RenderWindow& p_window)
{
    for (auto it  = balls.begin(); it != balls.end();) {
        Ball& ball = it->second;
        ball.render(p_window, s_texture_manager);
        ++it;
    }
}

void BallManager::setBallVelocities(Vector2f velocity)
{
    for (auto it = balls.begin(); it != balls.end();) {
        Ball& ball = it->second;
        ball.setVelocity(velocity);
        ++it;
    }
}
      
void BallManager::state_change(int p_state = -1)
{
    for (auto it = balls.begin(); it != balls.end();) {
        Ball& ball = it->second;
        ball.change_state(p_state);
        ++it;
    }
}


BallUtils::BallUtils(TextureManager& p_texture_manager, BallManager& p_ball_manager, Vector2f& p_window_size)
:spinOffset(0.0f, 0.0f), s_texture_manager(p_texture_manager), s_ball_manager(p_ball_manager), window_size(p_window_size)
{
    textures.insert({"spin_marker", s_texture_manager.get(DEFAULT_DOT)});
    textures.insert({"ball_texture", s_texture_manager.get(DEFAULT_BALL)});
    textures.insert({"cue_texture", s_texture_manager.get(DEFAULT_CUE)});
    textures.insert({"power_texture", s_texture_manager.get(DEFAULT_POWER)});
    textures.insert({"power_meter_texture", s_texture_manager.get("power_meter")});
}

void BallUtils::render(RenderWindow& p_window)
{
    float ball_width = s_ball_manager.getBall(0).getDiameter();
    Vector2f window_size = p_window.getWindowSize();
    Vector2f position = Vector2f(window_size.x - utils_border_buffer.x, utils_border_buffer.y);
    p_window.renderCenter(position.x, position.y, textures["ball_texture"], 2);
    p_window.renderCenter(position.x+spinOffset.x, position.y+spinOffset.y, textures["spin_marker"], 2);
    p_window.renderCenter(position.x-ball_width*1.5f, position.y, textures["power_texture"], 2);
    Vector2f power_meter_size = s_texture_manager.getSize("power_meter");
    SDL_FRect clip_rect;
    clip_rect.x = 0.0f;
    clip_rect.y = 0.0f;
    clip_rect.w = power_meter_size.x;
    clip_rect.h = round(power_meter_size.y*(std::min(power,100.0f)/100.0f));
    p_window.renderClipped(position.x-ball_width*2.0f-power_meter_size.x, position.y - power_meter_size.y+(power_meter_size.y-clip_rect.h)*2, textures["power_meter_texture"], clip_rect, 2);
    Vector2f cue_size = s_texture_manager.getSize("pool_cue");
    p_window.renderRotated(s_cue_position.x - cue_size.x - ball_width, s_cue_position.y - cue_size.y/2, textures["cue_texture"], s_cue_rotation, Vector2f(cue_size.x+ball_width, cue_size.y/2));
    const std::string next_ball_texture_name = "ball_" + std::to_string(next_ball) + "_0";
    SDL_Texture* next_ball = s_texture_manager.get(next_ball_texture_name);
    p_window.renderCenter(utils_border_buffer.x + 200, utils_border_buffer.y, next_ball, 2); 
}

bool BallUtils::ballsMoving()
{
    std::unordered_map<int, Ball> balls = s_ball_manager.getBalls();
    for(auto it = balls.begin(); it!=balls.end();){
        if (lengthVector2f(it->second.getVelocity()) > MINIMAL_VELOCITY) {
            balls_stopped = false;
            return true;
        }
        it++;
    }
    return false;
}

void BallUtils::setSpin(Vector2f new_spin)
{
    spinOffset = new_spin;
}

void BallUtils::updateCue(Vector2f new_position, float new_rotation)
{
    s_cue_position = new_position;
    s_cue_rotation = new_rotation;
}
void BallUtils::updateCue(Vector2f new_position)
{
    s_cue_position = new_position;
}
void BallUtils::updateCue(float new_rotation)
{
    s_cue_rotation = new_rotation;
}

void BallUtils::toggleSpinLock(bool p_state) {
    spin_lock = p_state;
}

void BallUtils::ballsStopped() {
    if (!balls_stopped) {
        break_shot = false;
        balls_stopped = true;
        if(!cueball_alive){
            s_ball_manager.getBall(0).setPosition(Vector2f(window_size.x*(1-79.0f/110.0f), window_size.y/2));
            cueball_alive = true;
        };
        s_ball_manager.setBallVelocities(Vector2f(0.0f, 0.0f));
        power = 0.0f;
    }
}

void BallUtils::setInitialMousePosition(Vector2f mouse) {
    initial_mouse_position = mouse;
}

void BallUtils::setPower(float new_power) {
    power = new_power;
}

void BallUtils::handleMouseInput(Vector2f mouse, bool mouse_down)
{
    float max_offset = 21.0f;
    float distance_to_center = lengthVector2f(subtractVector2f(mouse, Vector2f(window_size.x - utils_border_buffer.x, utils_border_buffer.y)));
    if (distance_to_center <= max_offset)
    {
        spinOffset = subtractVector2f(mouse, Vector2f(window_size.x - utils_border_buffer.x, utils_border_buffer.y));
    }

    if (!ballsMoving() && !spin_lock)
    {
        spin_lock = true;
    }
    if (mouse_down && spin_lock)
    {
        setPower(lengthVector2f(Vector2f(abs(mouse.x - initial_mouse_position.x)/POWER_DIVDER, abs(mouse.y - initial_mouse_position.y)/POWER_DIVDER)));
    }

}

void BallUtils::setCueballAlive(bool state) {
    cueball_alive = state;    
}

void BallUtils::initializeBalls(BallManager& ball_manager, Vector2f p_position, float spacing)
{
    std::unordered_set<int> ball_numbers;

    while (ball_numbers.size() < BALL_AMOUNT)
    {
        int random_number = rand() % BALL_AMOUNT + 1;
        ball_numbers.insert(random_number);
    }

    int middle_ball = std::ceil(BALL_AMOUNT / 2.0f);
    ball_numbers.erase(middle_ball);
    
    //Find first even and odd ball numbers to put in the corners
    int corner_1_ball = 0;
    int corner_2_ball = 0;

    for (auto it = ball_numbers.begin(); it != ball_numbers.end();)
    {
        if (corner_1_ball != 0 && corner_2_ball != 0)
        {
            break;
        }
        int value = *it;
        if (value < middle_ball && corner_1_ball == 0)
        {
            corner_1_ball = value;
            it = ball_numbers.erase(it);
        }
        else if (value > middle_ball && corner_2_ball == 0)
        {
            corner_2_ball = value;
            it = ball_numbers.erase(it);
        }
        else
        {
            ++it;
        }
    }

    int row_amount = (-1+sqrt(1+8*BALL_AMOUNT))/2;

    float s_x = p_position.x, s_y = p_position.y;

    int middle_ball_position = std::ceil(row_amount/2.0f)-1;

    //Place balls
    for (int i = 0; i < row_amount; i++)
    {
        float total_row_height = i*spacing;
        s_y = p_position.y - total_row_height/2;    
        for (int j = 0; j <= i; j++)
        {
            int ball_number = 0;

            //Determine special balls
            if (i == row_amount-1 && j == 0)
            {
                ball_number = corner_1_ball;
            } else if (i == row_amount-1 && j == row_amount-1)
            {
                ball_number = corner_2_ball;
            } else if (i == middle_ball_position && j == middle_ball_position-1) {
                ball_number = middle_ball;
            } else {
                auto it = ball_numbers.begin();
                ball_number = *it;
                it = ball_numbers.erase(it);
            }
            
            ball_manager.addBall(s_x, s_y, ball_number);
            
            s_y += spacing;
        }
        s_x += spacing;
    }

}

void BallUtils::ballPutted(int ball_number) {
    if (ball_number == next_ball)
    {
        int possible_next_ball = next_ball++;
        while (!s_ball_manager.ballExists(possible_next_ball))
        {
            possible_next_ball++;
        }
        next_ball = possible_next_ball;
    } else if (!break_shot) {
        shots++;
    }
}