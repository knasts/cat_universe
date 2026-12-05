#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

enum class CameraMovement
{
    Forward,
    Backward,
    Left,
    Right,
    Up,
    Down
};

class Camera
{
public:
    Camera(const glm::vec3& startPosition, float startYaw, float startPitch, float startFieldOfView)
        : position(startPosition), yaw(startYaw), pitch(startPitch), fieldOfView(startFieldOfView)
    {
        updateVectors();
    }

    glm::mat4 getViewMatrix() const
    {
        return glm::lookAt(position, position + front, up);
    }

    glm::mat4 getProjectionMatrix(float aspect, float nearPlane, float farPlane) const
    {
        return glm::perspective(glm::radians(fieldOfView), aspect, nearPlane, farPlane);
    }

    const glm::vec3& getPosition() const
    {
        return position;
    }

    const glm::vec3& getFront() const
    {
        return front;
    }

    float getFieldOfView() const
    {
        return fieldOfView;
    }

    void move(CameraMovement direction, float distance)
    {
        position += getDirectionVector(direction) * distance;
    }

    void rotate(float xOffset, float yOffset)
    {
        yaw += xOffset * MOUSE_SENSITIVITY;
        pitch = glm::clamp(pitch + yOffset * MOUSE_SENSITIVITY, -MAX_PITCH, MAX_PITCH);
        updateVectors();
    }

    void zoom(float scrollOffset)
    {
        fieldOfView = glm::clamp(fieldOfView - scrollOffset * ZOOM_STEP, MIN_FIELD_OF_VIEW, MAX_FIELD_OF_VIEW);
    }

private:
    static constexpr float MOUSE_SENSITIVITY = 0.1f;
    static constexpr float MAX_PITCH = 89.0f;
    static constexpr float ZOOM_STEP = 2.0f;
    static constexpr float MIN_FIELD_OF_VIEW = 15.0f;
    static constexpr float MAX_FIELD_OF_VIEW = 75.0f;

    glm::vec3 position;
    glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 right = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
    float yaw;
    float pitch;
    float fieldOfView;

    glm::vec3 getDirectionVector(CameraMovement direction) const
    {
        switch (direction)
        {
        case CameraMovement::Forward:
            return front;
        case CameraMovement::Backward:
            return -front;
        case CameraMovement::Left:
            return -right;
        case CameraMovement::Right:
            return right;
        case CameraMovement::Up:
            return worldUp;
        case CameraMovement::Down:
            return -worldUp;
        }
        return glm::vec3(0.0f);
    }

    void updateVectors()
    {
        float yawRadians = glm::radians(yaw);
        float pitchRadians = glm::radians(pitch);
        front = glm::normalize(glm::vec3(
            std::cos(yawRadians) * std::cos(pitchRadians),
            std::sin(pitchRadians),
            std::sin(yawRadians) * std::cos(pitchRadians)));
        right = glm::normalize(glm::cross(front, worldUp));
        up = glm::normalize(glm::cross(right, front));
    }
};
