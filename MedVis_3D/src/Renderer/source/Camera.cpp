#include "../headers/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

Camera::Camera() :
    position(0.0f, 0.0f, 3.0f),
    front(0.0f, 0.0f, -1.0f),
    up(0.0f, 1.0f, 0.0f),
    right(1.0f, 0.0f, 0.0f),
    yaw(-90.0f),
    pitch(0.0f),
    movement_speed(2.5f),
    mouse_sensitivity(0.1f)
{
    updateVectors();
}

void Camera::processKeyboard(bool forward, bool backward, bool left_movement, bool right_movement, float delta_time)
{
    float velocity = movement_speed * delta_time;
    //qDebug() << "Calculated camera velocity! Velocity = " << velocity;

    if (forward)
    {
        position += front * velocity;
        //qDebug() << "Moving camera forward! Position!";

    }

    if (backward)
    {
        position -= front * velocity;
    }

    if (left_movement)
    {
        position -= right * velocity;
    }

    if (right_movement)
    {
        position += right * velocity;
    }
}

void Camera::ProcessMouseMovement(float xOffset, float yOffset)
{
    xOffset *= mouse_sensitivity;
    yOffset *= mouse_sensitivity;

    yaw   += xOffset;
    pitch += yOffset;

    if (pitch > 89.0f)
    {
        pitch = 89.0f;
    }

    if (pitch < -89.0f)
    {
        pitch = -89.0f;
    }

    //qDebug() << "Moving camera according to mouse! xOffset = " << xOffset << " yOffset = " << yOffset;

    updateVectors();
}

void Camera::updateVectors()
{
    glm::vec3 new_front;

    new_front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    new_front.y = sin(glm::radians(pitch));
    new_front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    front = glm::normalize(new_front);
    right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
    up    = glm::normalize(glm::cross(right, front));
}

glm::mat4 Camera::getMatrixView() const
{
    return glm::lookAt(position, position + front, up);
}

