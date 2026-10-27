#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>
#include <QDebug>

class Camera
{
public:
    Camera();

    void processKeyboard(bool forward,
                         bool backward,
                         bool left_movement,
                         bool right_movement,
                         float delta_time);

    void ProcessMouseMovement(float xOffset, float yOffset);
    void updateVectors();

    glm::vec3 getPosition() const noexcept {return position;}
    glm::mat4 getMatrixView() const;

private:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;
    glm::vec3 right;

    float yaw;
    float pitch;

    float movement_speed;
    float mouse_sensitivity;
};

#endif // CAMERA_H
