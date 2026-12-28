#include <Camera.h>
#include <Scene.h>

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>

// Mouse sensitivity
static const float rotationSpeed = 0.5f;  // Degrees per pixel
static const float scrollSpeed = 0.5f;    // World units per scroll step

// Limits of the camera's Z position. AL reaches at most 3.54 units from the origin in his initial pose,
// so from minDistance the camera doesn't enter him. At maxDistance he is still in front of the far plane (100)
static const float minDistance = 3.7f;
static const float maxDistance = 90.0f;

void Camera::SetOrthographic(float nearPlane, float farPlane)
{
    m_Near = nearPlane;
    m_Far = farPlane;

    // Rest Projection and View matrices
    m_Projection = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, nearPlane, farPlane);
    UpdateView();
}

void Camera::SetPerspective(float FOVdegree, float nearPlane, float farPlane)
{
    m_FOVdegree = FOVdegree;
    m_Near = nearPlane;
    m_Far = farPlane;

    // Reset Projection and View matrices (glm::perspective expects the angle in radians)
    float aspectRatio = (float) m_Width / (float) m_Height;
    m_Projection = glm::perspective(glm::radians(m_FOVdegree), aspectRatio, m_Near, m_Far);
    UpdateView();
}

void Camera::UpdateView()
{
    // The scene is rotated first and only then moved away from the camera,
    // so moving the camera is always relative to what is seen on the screen
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up) * m_SceneRotation;
}

void Camera::SetPosition(const glm::vec3& position)
{
    m_Position = position;
    UpdateView();
}

void Camera::Reset(const glm::vec3& position)
{
    m_SceneRotation = glm::mat4(1.0f);
    SetPosition(position);
}

void Camera::RotateScene(float deltaX, float deltaY)
{
    glm::mat4 rotationY = glm::rotate(glm::mat4(1.0f), glm::radians(deltaX * rotationSpeed), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 rotationX = glm::rotate(glm::mat4(1.0f), glm::radians(deltaY * rotationSpeed), glm::vec3(1.0f, 0.0f, 0.0f));

    // The new step is multiplied on the left, so it is around the global axes and not around the axes that were already rotated.
    // Float errors add up over many steps, so normalize to keep it a pure rotation
    glm::mat4 rotation = rotationX * rotationY * m_SceneRotation;
    m_SceneRotation = glm::mat4_cast(glm::normalize(glm::quat_cast(rotation)));
    UpdateView();
}

void Camera::Pan(float deltaX, float deltaY)
{
    // Size of one pixel in world units, at the distance of the scene's center (the plane z = 0):
    // the window height covers 2 * distance * tan(FOV / 2) units
    float unitsPerPixel = 2.0f * m_Position.z * std::tan(glm::radians(m_FOVdegree) / 2.0f) / (float) m_Height;

    // The camera moves opposite to the mouse, so the scene follows the mouse (the mouse Y axis points down)
    m_Position.x -= deltaX * unitsPerPixel;
    m_Position.y += deltaY * unitsPerPixel;
    UpdateView();
}

void Camera::Zoom(float amount)
{
    m_Position.z = glm::clamp(m_Position.z - amount, minDistance, maxDistance);
    UpdateView();
}

/////////////////////
// Input Callbacks //
/////////////////////

static void SelectJoint(Scene& scene, const std::string& partName)
{
    scene.selectedJoint = scene.al.FindPart(partName);
    std::cout << "Selected joint: " << (scene.selectedJoint ? partName : "none, '" + partName + "' wasn't loaded") << std::endl;
}

static void RotateSelectedJoint(Scene& scene, const glm::vec3& axis, float direction)
{
    if (!scene.selectedJoint)
    {
        std::cout << "Select a joint first (H or 0-9)" << std::endl;
        return;
    }
    scene.al.RotateJoint(*scene.selectedJoint, axis, direction * scene.rotationAngle, scene.worldAxes);
}

void KeyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
{
    Scene* scene = (Scene*) glfwGetWindowUserPointer(window);
    if (!scene) {
        std::cout << "Warning: Scene wasn't set as the Window User Pointer! KeyCallback is skipped" << std::endl;
        return;
    }

    const glm::vec3 xAxis(1.0f, 0.0f, 0.0f);
    const glm::vec3 yAxis(0.0f, 1.0f, 0.0f);
    const glm::vec3 zAxis(0.0f, 0.0f, 1.0f);

    // Rotation keys: holding a key keeps rotating
    if (action == GLFW_PRESS || action == GLFW_REPEAT)
    {
        switch (key)
        {
            case GLFW_KEY_UP:    RotateSelectedJoint(*scene, xAxis, -1.0f); break;
            case GLFW_KEY_DOWN:  RotateSelectedJoint(*scene, xAxis,  1.0f); break;
            case GLFW_KEY_LEFT:  RotateSelectedJoint(*scene, zAxis,  1.0f); break;
            case GLFW_KEY_RIGHT: RotateSelectedJoint(*scene, zAxis, -1.0f); break;
            case GLFW_KEY_I:     RotateSelectedJoint(*scene, yAxis,  1.0f); break;
            case GLFW_KEY_O:     RotateSelectedJoint(*scene, yAxis, -1.0f); break;
            default: break;
        }
    }

    // Selection and state keys: once per press ("L" and "R" are AL's own sides)
    if (action == GLFW_PRESS)
    {
        switch (key)
        {
            case GLFW_KEY_H: SelectJoint(*scene, "face"); break;
            case GLFW_KEY_1: SelectJoint(*scene, "uparmL"); break;
            case GLFW_KEY_2: SelectJoint(*scene, "uparmR"); break;
            case GLFW_KEY_3: SelectJoint(*scene, "lowarmL"); break;
            case GLFW_KEY_4: SelectJoint(*scene, "lowarmR"); break;
            case GLFW_KEY_5: SelectJoint(*scene, "handL"); break;
            case GLFW_KEY_6: SelectJoint(*scene, "handR"); break;
            case GLFW_KEY_7: SelectJoint(*scene, "uplegL"); break;
            case GLFW_KEY_8: SelectJoint(*scene, "uplegR"); break;
            case GLFW_KEY_9: SelectJoint(*scene, "lowlegL"); break;
            case GLFW_KEY_0: SelectJoint(*scene, "lowlegR"); break;

            case GLFW_KEY_Z:
                scene->rotationAngle = std::max(scene->rotationAngle / 2.0f, Scene::MinAngle);
                std::cout << "Rotation angle: " << scene->rotationAngle << std::endl;
                break;
            case GLFW_KEY_A:
                scene->rotationAngle = std::min(scene->rotationAngle * 2.0f, Scene::MaxAngle);
                std::cout << "Rotation angle: " << scene->rotationAngle << std::endl;
                break;
            case GLFW_KEY_W:
                scene->worldAxes = !scene->worldAxes;
                std::cout << "Rotation axes: " << (scene->worldAxes ? "world" : "local") << std::endl;
                break;
            case GLFW_KEY_R:
                scene->Reset();
                std::cout << "Reset" << std::endl;
                break;
            default: break;
        }
    }
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    Scene* scene = (Scene*) glfwGetWindowUserPointer(window);
    if (!scene) {
        std::cout << "Warning: Scene wasn't set as the Window User Pointer! MouseButtonCallback is skipped" << std::endl;
        return;
    }

    // Start the movement from the point of the click, so the first motion doesn't jump
    if (action == GLFW_PRESS)
    {
        glfwGetCursorPos(window, &scene->camera.m_OldMouseX, &scene->camera.m_OldMouseY);
    }
}

void CursorPosCallback(GLFWwindow* window, double currMouseX, double currMouseY)
{
    Scene* scene = (Scene*) glfwGetWindowUserPointer(window);
    if (!scene) {
        std::cout << "Warning: Scene wasn't set as the Window User Pointer! CursorPosCallback is skipped" << std::endl;
        return;
    }

    // Mouse movement since the last call, in pixels (right and down are positive)
    Camera& camera = scene->camera;
    float deltaX = (float) (currMouseX - camera.m_OldMouseX);
    float deltaY = (float) (currMouseY - camera.m_OldMouseY);
    camera.m_OldMouseX = currMouseX;
    camera.m_OldMouseY = currMouseY;

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        camera.RotateScene(deltaX, deltaY);
    }
    else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        camera.Pan(deltaX, deltaY);
    }
}

void ScrollCallback(GLFWwindow* window, double scrollOffsetX, double scrollOffsetY)
{
    Scene* scene = (Scene*) glfwGetWindowUserPointer(window);
    if (!scene) {
        std::cout << "Warning: Scene wasn't set as the Window User Pointer! ScrollCallback is skipped" << std::endl;
        return;
    }

    scene->camera.Zoom((float) scrollOffsetY * scrollSpeed);
}

void Camera::EnableInputs(GLFWwindow* window)
{
    // Callbacks are passed without casts, so the compiler checks they match the signatures GLFW expects

    // Handle key inputs
    glfwSetKeyCallback(window, KeyCallback);

    // Handle cursor buttons
    glfwSetMouseButtonCallback(window, MouseButtonCallback);

    // Handle cursor position and inputs on motion
    glfwSetCursorPosCallback(window, CursorPosCallback);

    // Handle scroll inputs
    glfwSetScrollCallback(window, ScrollCallback);
}