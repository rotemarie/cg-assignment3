#pragma once

#define GLM_ENABLE_EXPERIMENTAL

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <glm/gtx/vector_angle.hpp>

#include <Debugger.h>
#include <Shader.h>

class Camera
{
    private:
        // View and Projection
        glm::mat4 m_View = glm::mat4(1.0f);
        glm::mat4 m_Projection = glm::mat4(1.0f);

        // View matrix paramters
        glm::vec3 m_Position = glm::vec3(0.0f, 0.0f, 0.0f);
        glm::vec3 m_Orientation = glm::vec3(0.0f, 0.0f, -1.0f);
        glm::vec3 m_Up = glm::vec3(0.0f, 1.0f, 0.0f);
        glm::mat4 m_SceneRotation = glm::mat4(1.0f);  // Rotation of the whole scene by the mouse, part of the View matrix

        // Projection matrix parameters
        bool m_Perspective = false;
        float m_Near = 0.1f; 
        float m_Far = 100.0f;
        int m_Width;
        int m_Height;

        // Perspective Projection parameters
        float m_FOVdegree = 45.0f;  // Vertical Field Of View angle

        // Orthographic Projection parameters: the view is as large as the Perspective view at this distance from the camera
        float m_OrthographicDistance = 10.0f;
    public:
        // Last mouse position, to compute how much the mouse moved
        double m_OldMouseX = 0.0;
        double m_OldMouseY = 0.0;
    public:
        Camera(int width, int height)
            : m_Width(width), m_Height(height) {};

        // Update Projection matrix for Orthographic mode
        void SetOrthographic(float nearPlane, float farPlane);

        // Update Projection matrix for Perspective mode (FOVdegree is the vertical angle, in degrees)
        void SetPerspective(float FOVdegree, float nearPlane, float farPlane);

        inline bool IsPerspective() const { return m_Perspective; }

        // Place the camera (it keeps looking in the same direction) and update the View matrix
        void SetPosition(const glm::vec3& position);

        // Place the camera and cancel the rotation of the scene
        void Reset(const glm::vec3& position);

        // Mouse movements. All of them change only the View matrix, and the mouse movement is given in pixels:
        // Rotate the whole scene: left-right around the global Y axis, up-down around the global X axis
        void RotateScene(float deltaX, float deltaY);
        // Move the camera up, down, left or right, so that the scene follows the mouse
        void Pan(float deltaX, float deltaY);
        // Move the camera along the Z axis (positive: forward, closer to the scene)
        void Zoom(float amount);

        // Handle inputs. The callbacks use a Scene, that main.cpp sets as the Window User Pointer
        void EnableInputs(GLFWwindow* window);

        // Update the window size (in the units of the mouse position) and the Projection matrix
        void SetSize(int width, int height);

        // The Z-Buffer formula: convert a value of the Depth Buffer (0 to 1) to the distance from the camera along its view axis
        float DepthToDistance(float depth) const;

        // Size of one pixel in world units, at the given distance from the camera (in Orthographic mode it's the same at any distance)
        float GetUnitsPerPixel(float distance) const;

        // The world translation / rotation that looks on the screen like the mouse movement (in pixels), in the current view.
        // The translation is for a point at the given distance, so that it stays under the mouse
        glm::vec3 GetMouseTranslation(float deltaX, float deltaY, float distance) const;
        glm::mat4 GetMouseRotation(float deltaX, float deltaY) const;

        // Rebuild the Projection matrix from the current mode and its parameters
        void UpdateProjection();

        // Rebuild the View matrix from the camera position and the scene rotation
        void UpdateView();

        inline glm::mat4 GetViewMatrix() const { return m_View; }
        inline glm::mat4 GetProjectionMatrix() const { return m_Projection; }
};