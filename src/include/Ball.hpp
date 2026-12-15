#pragma once

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <unordered_map>

#include "Math.hpp"

class TextureManager;
class RenderWindow;

constexpr float PI = 3.14159265358979323846f;

class Ball {
    public:
        Ball(TextureManager& p_texture_manager, float p_x, float p_y, std::string p_texture_name);
        void print();
        void render(RenderWindow& window, TextureManager& p_texture_manager);
        SDL_Texture* getTexture()
        {
            if (flipped)
                return texture_back;
            return texture_front;
        }
        Vector2f getPosition()
        {
            return position;
        }
        Vector2f getVelocity()
        {
            return velocity;
        }
        Vector3f getAngularVelocity()
        {
            return angular_velocity;
        }
        Vector3f getRelativeVelocity()
        {
            return relative_velocity;
        }
        float get_mass(){
            return mass;
        }

        void setPosition(Vector2f new_position)
        {
            float distance_traveled_increment = lengthVector2f(subtractVector2f(new_position, position));
            distance_traveled += distance_traveled_increment;
            if (distance_traveled >= flip_distance)
            {
                distance_traveled -= flip_distance;
                flipped = !flipped;
            }
            
            position = new_position; 
        }

        void setVelocity(Vector2f new_velocity)
        {
            velocity = new_velocity;
        }
        
        void setAngularVelocity(Vector3f new_angular_velocity)
        {
            angular_velocity = new_angular_velocity;
        }
        
        void setRelativeVelocity(Vector3f new_relative_velocity)
        {
            relative_velocity = new_relative_velocity;
        }

        float getRadius(){
            return radius;
        }
  
        void change_state(int p_state = -1)
        {
            //-1 state means to just go to the next state
            if (p_state == -1)
                p_state = (effect_state + 1) % 4;
            
            //Clamp the state between 0 and 4 just in case
            p_state = std::min(p_state, 4);
            p_state = std::max(p_state, 0);

            effect_state = p_state;
        }
        float getDiameter()
        {
            return diameter;
        }
        void setDiameter(float new_diameter)
        {
            diameter = new_diameter;
        }
         

    private:
        SDL_Texture* texture_front;
        SDL_Texture* texture_back;
        float radius;
        Vector2f position;
        Vector2f velocity;
        Vector3f relative_velocity;
        Vector3f angular_velocity;
        int effect_state;
        float diameter = 20.9f;
        float mass;
        float distance_traveled = 0.0f;
        float flip_distance;
        bool flipped = false;
};

class BallManager {
    public:
        BallManager(TextureManager& p_texture_manager);
        void addBall(float p_x, float p_y, int p_ball_number);
        void removeBall(int p_ball_number);
        std::unordered_map<int, Ball> getBalls(){
            return balls;
        };
        void render(RenderWindow& p_window);
        Ball& getBall(int p_ball_number)
        {
            if (balls.find(p_ball_number) != balls.end())
            {
                return balls.at(p_ball_number);
            }
            return balls.at(0); // Return a default ball if not found
        };
        bool ballExists(int p_ball_number)
        {
            return balls.find(p_ball_number) != balls.end();
        }
        int getBallAmount()
        {
            return balls.size();
        };
        void setBallVelocities(Vector2f velocity); //Changes all ball velocities to a given velocity
        void state_change(int p_state); //Changes all balls at once to next state or a given state
  
    private:
        std::unordered_map<int, Ball> balls;
        TextureManager& s_texture_manager;
};

//For anything classed as "helper" functions
class BallUtils {
    public:
        BallUtils(TextureManager& p_texture_manager, BallManager& p_ball_manager, Vector2f& p_window_size);
        void render(RenderWindow& window);
        void handleMouseInput(Vector2f mouse, bool mouse_down);
        void setSpin(Vector2f new_spin);
        void initializeBalls(BallManager& ball_manager, Vector2f p_position = Vector2f(790.0f, 360.0f), float spacing = 25.0f);
        bool ballsMoving();
        void updateTexture(const char* texture_name, SDL_Texture* new_texture)
        {
            if (textures.find(texture_name) != textures.end())
            {
                textures[texture_name] = new_texture;
            } else {
                std::cout << "Texture not found: " << texture_name << std::endl;
            }
        }
        void updateCue(Vector2f new_position, float new_rotation);
        void updateCue(Vector2f new_position);
        void updateCue(float new_rotation);
        Vector2f getCuePosition() {
            return s_cue_position;
        }
        float getCueRotation() {
            return s_cue_rotation;
        }
        bool isSpinLocked() {
            return spin_lock;
        }
        Vector2f getSpin() {
            return spinOffset;
        }
        void toggleSpinLock(bool p_state);
        void ballsStopped();
        void setInitialMousePosition(Vector2f mouse);
        Vector2f getInitialMousePos() {
            return initial_mouse_position;
        }
        void setPower(float new_power);
        float getPower() {
            return power;
        }
        bool cueballAlive(){
            return cueball_alive;
        }
        void setCueballAlive(bool state);
        int getShots() {
            return shots;
        }
        void incrementShots() {
            shots++;
        }
        void setShots(int new_shots) {
            shots = new_shots;
        }
        void ballPutted(int ball_number);
        void setBreakShot(bool state) {
            break_shot = state;
        }
    private:
        TextureManager& s_texture_manager;
        BallManager& s_ball_manager;
        std::unordered_map<std::string, SDL_Texture*> textures;
        Vector2f spinOffset;
        Vector2 utils_border_buffer = Vector2(30, 30);
        Vector2f& window_size;
        Vector2f initial_mouse_position;
        Vector2f s_cue_position; // This is expresed as position of the tip
        float s_cue_rotation; // In degrees, 0 is default orientation, so right
        float power = 0.0f; // 0-100
        bool spin_lock = false;
        bool balls_stopped = true;
        bool cueball_alive = true;
        int shots = 0;
        int next_ball = 1;
        bool break_shot = true;
};
