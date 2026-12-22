#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

#include "Math.hpp"
#include "Ball.hpp"
#include "Physics.hpp"
#include "Area.hpp"

//#define FRICTION 0.99f

#define BALL_BALL_COF 0.05f

#define BALL_CLOTH_CORR 0.01f // Coefficient of rolling resistance
#define BALL_CLOTH_COSF 0.2f // Coefficient of sliding friction
#define BALL_CLOTH_SDR 10.0f // Spin deceleration rate in radians per second squared

#define BALL_CUE_COF 0.6f

#define GRAVITY 982.0f

PhysicsHandler::PhysicsHandler(BallManager& _s_ball_manager, Area _area) 
: s_ball_manager(_s_ball_manager), area(_area)
{
}

bool PhysicsHandler::checkWallCollision(Ball& ball, Edge edge, float timestep){
    // Static overlap check - catches balls already through the wall
    Vector2f wall = subtractVector2f(edge.end, edge.start);
    Vector2f toBall = subtractVector2f(ball.getPosition(), edge.start);
    float t_closest = dotVector2f(toBall, wall) / dotVector2f(wall, wall);
    t_closest = std::fmax(0.0f, std::fmin(1.0f, t_closest));
    Vector2f closest = addVector2f(edge.start, scaleVector2f(wall, t_closest));
    float dist = lengthVector2f(subtractVector2f(ball.getPosition(), closest));
    if (dist < ball.getRadius()) return true;

    // Sweep check - catches balls about to hit the wall
    Vector2f offset_direction = subtractVector2f(edge.start, ball.getPosition());
    Vector2f normal = normalizeVector2f(projectVector2f(offset_direction, clockwiseVector2f(wall)));
    Vector2f offset = scaleVector2f(normal, ball.getRadius());
    Vector2f ballStart = addVector2f(ball.getPosition(), offset);
    Vector2f ballEnd = addVector2f(addVector2f(ball.getPosition(), scaleVector2f(ball.getVelocity(), timestep)), offset);
    Vector2f ball_path = subtractVector2f(ballEnd, ballStart);
    float denom = crossVector2f(ball_path, wall);
    if (std::fabs(denom) < 1e-9f) return false;
    Vector2f between = subtractVector2f(edge.start, ballStart);
    float t = crossVector2f(between, wall) / denom;
    float u = crossVector2f(between, ball_path) / denom;
    return (t >= 0.f && t <= 1.f && u >= 0.f && u <= 1.f);
}

void PhysicsHandler::solveWallCollision(Ball& ball, Edge edge){
    Vector2f wall = subtractVector2f(edge.end, edge.start);
    Vector2f toBall = subtractVector2f(ball.getPosition(), edge.start);
    Vector2f normal = normalizeVector2f(projectVector2f(toBall, clockwiseVector2f(wall)));
    float dist = dotVector2f(toBall, normal);
    float penetration = ball.getRadius() - dist;
    if (penetration >= 0.0f) 
    {
        ball.setPosition(addVector2f(ball.getPosition(), scaleVector2f(normal, penetration)));
    }
    Vector2f vel = ball.getVelocity();
    float velDot = dotVector2f(vel, normal);
    if (velDot < 0.0f)
        //reflect velocity
        ball.setVelocity(subtractVector2f(vel, scaleVector2f(normal, 2.0f * velDot)));
}

void PhysicsHandler::solveCornerCollision(Ball& ball, Edge edge1, Edge edge2) {
    // Find the shared vertex between the two edges
    Vector2f corner;
    if (edge1.end.x == edge2.start.x && edge1.end.y == edge2.start.y)
        corner = edge1.end;
    else if (edge1.start.x == edge2.end.x && edge1.start.y == edge2.end.y)
        corner = edge1.start;
    else
        return; // edges don't share a vertex

    Vector2f toBall = subtractVector2f(ball.getPosition(), corner);
    float dist = lengthVector2f(toBall);
    float penetration = ball.getRadius() - dist;
    if (penetration <= 0.0f) return;

    Vector2f normal = normalizeVector2f(toBall);
    ball.setPosition(addVector2f(ball.getPosition(), scaleVector2f(normal, penetration)));
    Vector2f vel = ball.getVelocity();
    float velDot = dotVector2f(vel, normal);
    if (velDot < 0.0f)
        ball.setVelocity(subtractVector2f(vel, scaleVector2f(normal, 2.0f * velDot)));
}

int getIndex(Edge edge, std::vector<Edge> vector){
    for(int i = 0; i < vector.size(); i++){
        if(vector[i] == edge){
            return i;
        }
    }
    return -1;
}

Edge PhysicsHandler::findAdjecentEdge(Edge edge, std::vector<Edge> edges){
    int index = getIndex(edge, area.edges);
    Edge right = index+1 == area.edges.size() ? area.edges[0] : area.edges[index+1] ;
    Edge left = index == 0 ? area.edges[area.edges.size()-1] : area.edges[index-1] ;
    if(getIndex(right, edges) != -1){
        return right; 
    } else if(getIndex(left, edges) != -1){
        return left;
    }     
    return Edge();
}

void PhysicsHandler::handleWallCollision(Ball& ball, float timestep) {
    std::vector<Edge> colliding_edges = {};
    for (Edge edge : area.edges) {
        if (checkWallCollision(ball, edge, timestep)) {
            colliding_edges.push_back(edge);
        }
    }
    if(colliding_edges.size() == 1){
        solveWallCollision(ball, colliding_edges[0]);
        return;
    } else if (colliding_edges.size() > 1){
        while(colliding_edges.size() != 0){
            for(Edge edge : colliding_edges){
                Edge adjecentEdge = findAdjecentEdge(edge, colliding_edges);
                if(adjecentEdge != Edge()){
                    solveCornerCollision(ball, edge, adjecentEdge);
                    int i1 = getIndex(edge, colliding_edges);
                    int i2 = getIndex(adjecentEdge, colliding_edges);
                    if (i1 > i2) {
                        colliding_edges.erase(colliding_edges.begin() + i1);
                        colliding_edges.erase(colliding_edges.begin() + i2);
                    } else {
                        colliding_edges.erase(colliding_edges.begin() + i2);
                        colliding_edges.erase(colliding_edges.begin() + i1);
                    }
                } else {
                    solveWallCollision(ball, edge);
                    colliding_edges.erase(colliding_edges.begin()+getIndex(edge, colliding_edges));
                }
                break;
            }
        }
    }
}

bool PhysicsHandler::checkBallCollision(Ball& ball1, Ball& ball2, float timestep){
    return lengthVector2f(subtractVector2f(ball2.getPosition(), ball1.getPosition())) <= ball1.getRadius()+ball2.getRadius();
}

void PhysicsHandler::handleBallCollision(Ball& ball, int ball_number, float timestep){
    std::unordered_map<int, Ball> balls = s_ball_manager.getBalls();
    for(auto it = balls.begin(); it!=balls.end();){
        int other_ball_number = it->first;
        if(other_ball_number == ball_number) {
            ++it;
            continue; // skip self
        };
        Ball& other_ball = s_ball_manager.getBall(other_ball_number);
        if(checkBallCollision(ball, other_ball, timestep)){
            Vector2f seperation = subtractVector2f(ball.getPosition(), other_ball.getPosition());
            float distance = lengthVector2f(seperation);
            Vector2f relative_velocity = subtractVector2f(ball.getVelocity(), other_ball.getVelocity());
            Vector2f normal(1.0f, 0.0f);
            if (distance > 0.0f) {
                normal = scaleVector2f(seperation, 1.0f / distance);
            } else {
                float relative_speed = lengthVector2f(relative_velocity);
                if (relative_speed > 0.0f) {
                    normal = scaleVector2f(relative_velocity, -1.0f / relative_speed);
                }
            }

            float radius_sum = ball.getRadius() + other_ball.getRadius();
            float penetration = radius_sum - distance;
            if (penetration > 0.0f) {
                Vector2f correction = scaleVector2f(normal, penetration * 0.5f);
                ball.setPosition(addVector2f(ball.getPosition(), correction));
                other_ball.setPosition(subtractVector2f(other_ball.getPosition(), correction));
            }

            float ball_mass = ball.get_mass();
            float other_ball_mass = other_ball.get_mass();
            float inverse_ball_mass = 1.0f / ball_mass;
            float inverse_other_ball_mass = 1.0f / other_ball_mass;
            float normal_velocity = dotVector2f(relative_velocity, normal);

            // Apply impulses only while the balls are approaching; this also prevents
            // the same overlap from applying friction repeatedly in one frame.
            if (normal_velocity < 0.0f) {
                constexpr float restitution = 1.0f;
                float normal_impulse = -(1.0f + restitution) * normal_velocity /
                    (inverse_ball_mass + inverse_other_ball_mass);
                ball.setVelocity(addVector2f(
                    ball.getVelocity(),
                    scaleVector2f(normal, normal_impulse * inverse_ball_mass)
                ));
                other_ball.setVelocity(subtractVector2f(
                    other_ball.getVelocity(),
                    scaleVector2f(normal, normal_impulse * inverse_other_ball_mass)
                ));

                Vector2f tangent(-normal.y, normal.x);
                Vector2f post_normal_relative_velocity = subtractVector2f(
                    ball.getVelocity(),
                    other_ball.getVelocity()
                );
                Vector3f ball_angular_velocity = ball.getAngularVelocity();
                Vector3f other_angular_velocity = other_ball.getAngularVelocity();
                float relative_tangent_velocity =
                    dotVector2f(post_normal_relative_velocity, tangent)
                    - ball_angular_velocity.z * ball.getRadius()
                    - other_angular_velocity.z * other_ball.getRadius();
                float ball_inertia = 0.4f * ball_mass * ball.getRadius() * ball.getRadius();
                float other_ball_inertia =
                    0.4f * other_ball_mass * other_ball.getRadius() * other_ball.getRadius();
                float inverse_tangent_mass =
                    inverse_ball_mass + inverse_other_ball_mass
                    + ball.getRadius() * ball.getRadius() / ball_inertia
                    + other_ball.getRadius() * other_ball.getRadius() / other_ball_inertia;
                float maximum_tangent_impulse = BALL_BALL_COF * normal_impulse;
                float tangent_impulse = std::clamp(
                    -relative_tangent_velocity / inverse_tangent_mass,
                    -maximum_tangent_impulse,
                    maximum_tangent_impulse
                );

                ball.setVelocity(addVector2f(
                    ball.getVelocity(),
                    scaleVector2f(tangent, tangent_impulse * inverse_ball_mass)
                ));
                other_ball.setVelocity(subtractVector2f(
                    other_ball.getVelocity(),
                    scaleVector2f(tangent, tangent_impulse * inverse_other_ball_mass)
                ));
                ball_angular_velocity.z -=
                    ball.getRadius() * tangent_impulse / ball_inertia;
                other_angular_velocity.z -=
                    other_ball.getRadius() * tangent_impulse / other_ball_inertia;
                ball.setAngularVelocity(ball_angular_velocity);
                other_ball.setAngularVelocity(other_angular_velocity);
            }
            handleWallCollision(ball, timestep);
        }
        ++it;
    }
}

void PhysicsHandler::updateVelocity(int ball_number, float timestep){

    float ball_radius = s_ball_manager.getBall(ball_number).getRadius();

    if (lengthVector2f(s_ball_manager.getBall(ball_number).getVelocity()) < 0.001f && lengthVector3f(s_ball_manager.getBall(ball_number).getAngularVelocity()) < 0.001f) {
        // Ball is stationary
        s_ball_manager.getBall(ball_number).setVelocity(Vector2f(0.0f, 0.0f));
        s_ball_manager.getBall(ball_number).setAngularVelocity(Vector3f(0.0f, 0.0f, 0.0f));
        return;
    }

    float z_angular_velocity = s_ball_manager.getBall(ball_number).getAngularVelocity().z;
    float spin_deceleration = (5 * BALL_CLOTH_SDR * GRAVITY) / (2 * ball_radius) * timestep;
    z_angular_velocity = std::copysign(
        std::fmax(0.0f, std::fabs(z_angular_velocity) - spin_deceleration),
        z_angular_velocity
    );
    
    if (lengthVector2f(s_ball_manager.getBall(ball_number).getVelocity()) < 0.001f && std::fabs(z_angular_velocity) > 0.001f) {
        // Ball is spinning in place on z axis
        s_ball_manager.getBall(ball_number).setVelocity(Vector2f(0.0f, 0.0f));
        s_ball_manager.getBall(ball_number).setAngularVelocity(Vector3f(0.0f, 0.0f, z_angular_velocity));
        return;
    }

     // Realtive velocity between ball and cloth given as u = v + w x r
    Vector3f relative_velocity = Vector3f(
        s_ball_manager.getBall(ball_number).getVelocity().x + s_ball_manager.getBall(ball_number).getAngularVelocity().y * s_ball_manager.getBall(ball_number).getRadius()*-1.0f,
        s_ball_manager.getBall(ball_number).getVelocity().y - s_ball_manager.getBall(ball_number).getAngularVelocity().x * s_ball_manager.getBall(ball_number).getRadius()*-1.0f,
        0.0f
    );

    s_ball_manager.getBall(ball_number).setRelativeVelocity(relative_velocity);

    // Handle rolling vs. sliding
    if (lengthVector3f(relative_velocity) <= 0.001f) {
        // Ball is rolling, apply rolling resistance
        Vector2f old_velocity = s_ball_manager.getBall(ball_number).getVelocity();
        float old_speed = lengthVector2f(old_velocity);
        float rolling_deceleration = BALL_CLOTH_CORR * GRAVITY * timestep;
        float new_speed = std::fmax(0.0f, old_speed - rolling_deceleration);
        Vector2f velocity_direction(0.0f, 0.0f);
        if (old_speed > 0.0f) {
            velocity_direction = scaleVector2f(old_velocity, 1.0f / old_speed);
        }
        s_ball_manager.getBall(ball_number).setVelocity(scaleVector2f(velocity_direction, new_speed));
        s_ball_manager.getBall(ball_number).setAngularVelocity(Vector3f(
            -velocity_direction.y * new_speed / ball_radius,
            velocity_direction.x * new_speed / ball_radius,
            z_angular_velocity
        ));

        /*
        float new_angular_velocity_md = lengthVector2f(s_ball_manager.getBall(ball_number).getVelocity()) / ball_radius;

        s_ball_manager.getBall(ball_number).setAngularVelocity(Vector3f(new_angular_velocity_md * velocity_direction.x, new_angular_velocity_md * velocity_direction.y, z_angular_velocity));
*/

    } else {
        // Ball is sliding, apply sliding friction
        Vector2f old_velocity = s_ball_manager.getBall(ball_number).getVelocity();
        s_ball_manager.getBall(ball_number).setVelocity(Vector2f(old_velocity.x - BALL_CLOTH_COSF * GRAVITY * timestep * unitVector3f(relative_velocity).x, old_velocity.y - BALL_CLOTH_COSF * GRAVITY * timestep * unitVector3f(relative_velocity).y));

        Vector3f relative_velocity_direction = unitVector3f(relative_velocity);

        Vector3f old_angular_velocity = s_ball_manager.getBall(ball_number).getAngularVelocity();
        Vector3f new_angular_velocity(
            old_angular_velocity.x - (5 * BALL_CLOTH_COSF * GRAVITY) / (2 * ball_radius) * timestep * relative_velocity_direction.y,
            old_angular_velocity.y + (5 * BALL_CLOTH_COSF * GRAVITY) / (2 * ball_radius) * timestep * relative_velocity_direction.x,
            z_angular_velocity
        );
        s_ball_manager.getBall(ball_number).setAngularVelocity(new_angular_velocity);

        Vector2f new_velocity = s_ball_manager.getBall(ball_number).getVelocity();
        Vector2f new_relative_velocity(
            new_velocity.x - new_angular_velocity.y * ball_radius,
            new_velocity.y + new_angular_velocity.x * ball_radius
        );
        float relative_velocity_dot =
            relative_velocity.x * new_relative_velocity.x +
            relative_velocity.y * new_relative_velocity.y;

        if (relative_velocity_dot <= 0.0f || lengthVector2f(new_relative_velocity) <= 0.001f) {
            s_ball_manager.getBall(ball_number).setAngularVelocity(Vector3f(
                -new_velocity.y / ball_radius,
                new_velocity.x / ball_radius,
                z_angular_velocity
            ));
        }

        /*Vector2f relative_velocity_transposed = Vector2f(relative_velocity_direction.y, -relative_velocity_direction.x);

        float new_angular_velocity_md = lengthVector3f(s_ball_manager.getBall(ball_number).getAngularVelocity()) - (5 * BALL_CLOTH_COSF * GRAVITY) / (2 * ball_radius) * timestep * lengthVector2f(relative_velocity_transposed);

        Vector3f old_angular_velocity = s_ball_manager.getBall(ball_number).getAngularVelocity();
        s_ball_manager.getBall(ball_number).setAngularVelocity(Vector3f(new_angular_velocity_md * relative_velocity_transposed.x, new_angular_velocity_md * relative_velocity_transposed.y, z_angular_velocity));*/

    }

    //s_ball_manager.getBall(ball_number).setVelocity(scaleVector2f(s_ball_manager.getBall(ball_number).getVelocity(), FRICTION));
    //ball.setVelocity(scaleVector2f(ball.getVelocity(), FRICTION));
};

void PhysicsHandler::updatePosition(int ball_number, float timestep){
    Ball& ball = s_ball_manager.getBall(ball_number);
    for (int i = 0; i<10; i++){
        handleBallCollision(ball, ball_number, timestep);
        handleWallCollision(ball, timestep);
    }
    //Vector2f new_position = addVector2f(ball.getPosition(), scaleVector2f(ball.getVelocity(), timestep));

    /*
    if (lengthVector2f(ball.getVelocity()) > 0.001f || lengthVector3f(ball.getAngularVelocity()) > 0.001f) {

    std::cout << "VELOCITY: " << ball.getVelocity().x << ", " << ball.getVelocity().y << std::endl;
    std::cout << "RELATIVE VELOCITY: " << ball.getRelativeVelocity().x << ", " << ball.getRelativeVelocity().y << ", " << ball.getRelativeVelocity().z << std::endl;
    std::cout << "ANGULAR VELOCITY: " << ball.getAngularVelocity().x << ", " << ball.getAngularVelocity().y << ", " << ball.getAngularVelocity().z << std::endl;

    }
    */

    Vector3f relative_velocity = ball.getRelativeVelocity();

    Vector2f new_position = Vector2f(ball.getPosition().x + ball.getVelocity().x * timestep - (0.5f * BALL_CLOTH_CORR * GRAVITY * (relative_velocity.x - relative_velocity.y) * timestep * timestep),
    ball.getPosition().y + ball.getVelocity().y * timestep - (0.5f * BALL_CLOTH_CORR * GRAVITY * (relative_velocity.y - relative_velocity.x) * timestep * timestep));

    /*
    if (lengthVector3f(ball.getRelativeVelocity()) > 0.001f) {
        // Sliding
        Vector2f new_position = addVector2f(ball.getPosition(), scaleVector2f(ball.getVelocity(), timestep));
        ball.setPosition(new_position);
    } else {
        // Rolling
        Vector2f new_position = addVector2f(ball.getPosition(), scaleVector2f(ball.getVelocity(), timestep));
        ball.setPosition(new_position);
    }
    */

    ball.setPosition(new_position);
};

void PhysicsHandler::updatePhysics(float timestep){
    std::unordered_map<int, Ball> balls = s_ball_manager.getBalls();
    for(auto it = balls.begin(); it!=balls.end();){
        int ball_number = it->first;
        updateVelocity(ball_number, timestep);
        updatePosition(ball_number, timestep);
        ++it;
    }
}
