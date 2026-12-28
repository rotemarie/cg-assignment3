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

    // Initial view, for the reset
    glm::vec3 initialCameraPosition;
    float FOVdegree;
    float nearPlane;
    float farPlane;

    BodyPart* selectedJoint = nullptr;    // nullptr until a joint key is pressed
    float rotationAngle = InitialAngle;   // Degrees per key press
    bool worldAxes = false;               // false: the joint's own axes, true: the global axes

    bool limitsOn = false;                // true: ignore rotations that pass the limits of the joint

    // Color Picking
    bool pickingMode = false;
    BodyPart* pickedPart = nullptr;       // The part under the mouse while a button is held (nullptr: the background)
    float pickedDepth = 1.0f;             // Its value in the Depth Buffer, at the clicked pixel

    Scene(Camera& camera, AL& al, Shader& shader, const glm::vec3& cameraPosition, float FOVdegree, float nearPlane, float farPlane)
        : camera(camera), al(al), shader(shader), initialCameraPosition(cameraPosition),
          FOVdegree(FOVdegree), nearPlane(nearPlane), farPlane(farPlane) {}

    void ToggleProjection()
    {
        if (camera.IsPerspective())
        {
            camera.SetOrthographic(nearPlane, farPlane);
        }
        else
        {
            camera.SetPerspective(FOVdegree, nearPlane, farPlane);
        }
    }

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
        camera.SetPerspective(FOVdegree, nearPlane, farPlane);
        camera.Reset(initialCameraPosition);
        selectedJoint = nullptr;
        rotationAngle = InitialAngle;
        worldAxes = false;
        limitsOn = false;
    }
};
