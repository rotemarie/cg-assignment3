#include <Camera.h>
#include <Scene.h>

#include <algorithm>

void Camera::SetOrthographic(float nearPlane, float farPlane)
{
    m_Near = nearPlane;
    m_Far = farPlane;

    // Rest Projection and View matrices
    m_Projection = glm::ortho(m_Left, m_Right, m_Bottom, m_Top, nearPlane, farPlane);
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
}

void Camera::SetPerspective(float FOVdegree, float nearPlane, float farPlane)
{
    m_FOVdegree = FOVdegree;
    m_Near = nearPlane;
    m_Far = farPlane;

    // Reset Projection and View matrices (glm::perspective expects the angle in radians)
    float aspectRatio = (float) m_Width / (float) m_Height;
    m_Projection = glm::perspective(glm::radians(m_FOVdegree), aspectRatio, m_Near, m_Far);
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
}

void Camera::SetPosition(const glm::vec3& position)
{
    m_Position = position;
    m_View = glm::lookAt(m_Position, m_Position + m_Orientation, m_Up);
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
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        std::cout << "MOUSE LEFT Click" << std::endl;
    }
    else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        std::cout << "MOUSE RIGHT Click" << std::endl;
    }
}

void CursorPosCallback(GLFWwindow* window, double currMouseX, double currMouseY)
{
    Scene* scene = (Scene*) glfwGetWindowUserPointer(window);
    if (!scene) {
        std::cout << "Warning: Scene wasn't set as the Window User Pointer! CursorPosCallback is skipped" << std::endl;
        return;
    }

    Camera* camera = &scene->camera;
    camera->m_NewMouseX = camera->m_OldMouseX - currMouseX;
    camera->m_NewMouseY = camera->m_OldMouseY - currMouseY;
    camera->m_OldMouseX = currMouseX;
    camera->m_OldMouseY = currMouseY;

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        std::cout << "MOUSE LEFT Motion" << std::endl;
    }
    else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        std::cout << "MOUSE RIGHT Motion" << std::endl;
    }
}

void ScrollCallback(GLFWwindow* window, double scrollOffsetX, double scrollOffsetY)
{
    Scene* scene = (Scene*) glfwGetWindowUserPointer(window);
    if (!scene) {
        std::cout << "Warning: Scene wasn't set as the Window User Pointer! ScrollCallback is skipped" << std::endl;
        return;
    }

    std::cout << "SCROLL Motion" << std::endl;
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