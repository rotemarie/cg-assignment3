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
    Shader& shader;
    glm::vec3 initialCameraPosition;

    BodyPart* selectedJoint = nullptr;    // nullptr until a joint key is pressed
    float rotationAngle = InitialAngle;   // Degrees per key press
    bool worldAxes = false;               // false: the joint's own axes, true: the global axes

    // Color Picking
    bool pickingMode = false;
    BodyPart* pickedPart = nullptr;       // The part under the mouse while a button is held (nullptr: the background)
    float pickedDepth = 1.0f;             // Its value in the Depth Buffer, at the clicked pixel

    Scene(Camera& camera, AL& al, Shader& shader, const glm::vec3& cameraPosition)
        : camera(camera), al(al), shader(shader), initialCameraPosition(cameraPosition) {}

    // Return all the picked parts to their places
    void ResetPicking()
    {
        al.ResetPicking();
        pickedPart = nullptr;
    }

    // Return to the state of the first load (the Picking Mode stays on if it was on)
    void Reset()
    {
        al.ResetJoints();
        ResetPicking();
        camera.Reset(initialCameraPosition);
        selectedJoint = nullptr;
        rotationAngle = InitialAngle;
        worldAxes = false;
    }
};
