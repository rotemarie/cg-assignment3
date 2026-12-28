#pragma once

#include <AL.h>
#include <Camera.h>

// Everything the input callbacks need. A pointer to it is set as the Window User Pointer
struct Scene
{
    static constexpr float InitialAngle = 10.0f;
    static constexpr float MinAngle = 5.0f;
    static constexpr float MaxAngle = 80.0f;

    Camera& camera;
    AL& al;
    glm::vec3 initialCameraPosition;

    BodyPart* selectedJoint = nullptr;    // nullptr until a joint key is pressed
    float rotationAngle = InitialAngle;   // Degrees per key press
    bool worldAxes = false;               // false: the joint's own axes, true: the global axes

    Scene(Camera& camera, AL& al, const glm::vec3& cameraPosition)
        : camera(camera), al(al), initialCameraPosition(cameraPosition) {}

    // Return to the state of the first load
    void Reset()
    {
        al.ResetJoints();
        camera.SetPosition(initialCameraPosition);
        selectedJoint = nullptr;
        rotationAngle = InitialAngle;
        worldAxes = false;
    }
};
