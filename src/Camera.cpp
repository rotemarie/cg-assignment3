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

// In Orthographic mode the camera can move until the near plane (0.1) or the far plane (100) slices AL through his center.
// It stops there, because AL's size doesn't change in this mode: farther than that he would just disappear without a warning
static const float orthographicMinZ = 0.0f;
static const float orthographicMaxZ = 100.0f;

void Camera::SetOrthographic(float nearPlane, float farPlane)
{
    m_Perspective = false;
    m_Near = nearPlane;
    m_Far = farPlane;

    // Reset Projection and View matrices
    UpdateProjection();
    UpdateView();
}

void Camera::SetPerspective(float FOVdegree, float nearPlane, float farPlane)
{
    m_Perspective = true;
    m_FOVdegree = FOVdegree;
    m_Near = nearPlane;
    m_Far = farPlane;

    // Reset Projection and View matrices
    // (the camera may be at a position that only the Orthographic mode allows, so limit it again)
    UpdateProjection();
    Zoom(0.0f);
}

void Camera::UpdateProjection()
{
    float aspectRatio = (float) m_Width / (float) m_Height;
    if (m_Perspective)
    {
        // glm::perspective expects the angle in radians
        m_Projection = glm::perspective(glm::radians(m_FOVdegree), aspectRatio, m_Near, m_Far);
    }
    else
    {
        float top = m_OrthographicDistance * std::tan(glm::radians(m_FOVdegree) / 2.0f);
        float right = top * aspectRatio;
        m_Projection = glm::ortho(-right, right, -top, top, m_Near, m_Far);
    }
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

void Camera::SetSize(int width, int height)
{
    m_Width = width;
    m_Height = height;
    UpdateProjection();
}

float Camera::DepthToDistance(float depth) const
{
    if (!m_Perspective)
    {
        return m_Near + depth * (m_Far - m_Near);  // The Orthographic projection is linear in z
    }

    // The inverse of what the perspective projection does to z: depth 0 is the near plane and depth 1 is the far plane
    return m_Near * m_Far / (m_Far - depth * (m_Far - m_Near));
}

float Camera::GetUnitsPerPixel(float distance) const
{
    if (!m_Perspective)
    {
        distance = m_OrthographicDistance;  // The size on the screen doesn't depend on the distance
    }

    // The window height covers 2 * distance * tan(FOV / 2) units
    return 2.0f * distance * std::tan(glm::radians(m_FOVdegree) / 2.0f) / (float) m_Height;
}

glm::vec3 Camera::GetMouseTranslation(float deltaX, float deltaY, float distance) const
{
    // Move parallel to the screen (the mouse Y axis points down), and convert from camera space to world space.
    // The View matrix only rotates and translates, so the inverse of its rotation is the transpose
    float unitsPerPixel = GetUnitsPerPixel(distance);
    return glm::transpose(glm::mat3(m_View)) * glm::vec3(deltaX * unitsPerPixel, -deltaY * unitsPerPixel, 0.0f);
}

// Rotation by the mouse in camera space: left-right around Y, up-down around X
static glm::mat4 MouseRotation(float deltaX, float deltaY)
{
    glm::mat4 rotationY = glm::rotate(glm::mat4(1.0f), glm::radians(deltaX * rotationSpeed), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 rotationX = glm::rotate(glm::mat4(1.0f), glm::radians(deltaY * rotationSpeed), glm::vec3(1.0f, 0.0f, 0.0f));

    return rotationX * rotationY;
}

glm::mat4 Camera::GetMouseRotation(float deltaX, float deltaY) const
{
    // Change of coordinate systems: the rotation around the camera's axes, expressed in world space
    glm::mat4 viewRotation = glm::mat4(glm::mat3(m_View));
    return glm::transpose(viewRotation) * MouseRotation(deltaX, deltaY) * viewRotation;
}

void Camera::RotateScene(float deltaX, float deltaY)
{
    // The new step is multiplied on the left, so it is around the global axes and not around the axes that were already rotated.
    // Float errors add up over many steps, so normalize to keep it a pure rotation
    glm::mat4 rotation = MouseRotation(deltaX, deltaY) * m_SceneRotation;
    m_SceneRotation = glm::mat4_cast(glm::normalize(glm::quat_cast(rotation)));
    UpdateView();
}

void Camera::Pan(float deltaX, float deltaY)
{
    // At the distance of the scene's center (the plane z = 0)
    float unitsPerPixel = GetUnitsPerPixel(m_Position.z);

    // The camera moves opposite to the mouse, so the scene follows the mouse (the mouse Y axis points down)
    m_Position.x -= deltaX * unitsPerPixel;
    m_Position.y += deltaY * unitsPerPixel;
    UpdateView();
}

void Camera::Zoom(float amount)
{
    float minZ = m_Perspective ? minDistance : orthographicMinZ;
    float maxZ = m_Perspective ? maxDistance : orthographicMaxZ;
    m_Position.z = glm::clamp(m_Position.z - amount, minZ, maxZ);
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

    if (!scene.al.RotateJoint(*scene.selectedJoint, axis, direction * scene.rotationAngle, scene.worldAxes, scene.limitsOn))
    {
        std::cout << "Rotation ignored: it passes the limit of " << scene.selectedJoint->GetName() << std::endl;
    }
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
            case GLFW_KEY_V:
                scene->ToggleProjection();
                std::cout << "Projection: " << (scene->camera.IsPerspective() ? "perspective" : "orthographic") << std::endl;
                break;
            case GLFW_KEY_L:
                scene->limitsOn = !scene->limitsOn;
                std::cout << "Rotation limits: " << (scene->limitsOn ? "on" : "off") << std::endl;
                break;
            case GLFW_KEY_P:
                scene->pickingMode = !scene->pickingMode;
                if (!scene->pickingMode)
                {
                    scene->ResetPicking();
                }
                std::cout << "Picking mode: " << (scene->pickingMode ? "on" : "off") << std::endl;
                break;
            case GLFW_KEY_R:
                scene->Reset();
                std::cout << "Reset" << std::endl;
                break;
            default: break;
        }
    }
}

// Find the part under the mouse: draw all the parts with their ID colors to the back buffer (which isn't shown,
// the next frame draws over it) and read the color and the depth of the pixel under the mouse
static void PickPart(GLFWwindow* window, Scene& scene, double mouseX, double mouseY)
{
    scene.pickedPart = nullptr;

    // On some screens (e.g. Retina) the framebuffer has more pixels than the window, and the mouse is given in window units
    int windowWidth, windowHeight, bufferWidth, bufferHeight;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    glfwGetFramebufferSize(window, &bufferWidth, &bufferHeight);
    if (mouseX < 0.0 || mouseY < 0.0 || mouseX >= windowWidth || mouseY >= windowHeight)
    {
        return;
    }
    int pixelX = (int) (mouseX * bufferWidth / windowWidth);
    int pixelY = bufferHeight - 1 - (int) (mouseY * bufferHeight / windowHeight);  // OpenGL counts the rows from the bottom

    // Black isn't the ID of any part
    GLCall(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));
    GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
    scene.shader.Bind();
    scene.al.DrawIDs(scene.shader, scene.camera.GetProjectionMatrix() * scene.camera.GetViewMatrix());

    unsigned char color[4] = { 0, 0, 0, 0 };
    GLCall(glReadPixels(pixelX, pixelY, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, color));
    GLCall(glReadPixels(pixelX, pixelY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &scene.pickedDepth));

    scene.pickedPart = scene.al.FindPartByID(color);
    std::cout << "Picked: " << (scene.pickedPart ? scene.pickedPart->GetName() : "background") << std::endl;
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

    bool leftHeld = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    bool rightHeld = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;

    if (!leftHeld && !rightHeld)
    {
        scene->pickedPart = nullptr;
    }
    else if (scene->pickingMode && action == GLFW_PRESS && leftHeld != rightHeld)
    {
        // Pressing a second button during a movement keeps the same part
        PickPart(window, *scene, scene->camera.m_OldMouseX, scene->camera.m_OldMouseY);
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
        if (scene->pickedPart)
        {
            scene->al.RotatePicked(*scene->pickedPart, camera.GetMouseRotation(deltaX, deltaY));
        }
        else
        {
            camera.RotateScene(deltaX, deltaY);
        }
    }
    else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        if (scene->pickedPart)
        {
            float distance = camera.DepthToDistance(scene->pickedDepth);
            scene->al.TranslatePicked(*scene->pickedPart, camera.GetMouseTranslation(deltaX, deltaY, distance));
        }
        else
        {
            camera.Pan(deltaX, deltaY);
        }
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

void FramebufferSizeCallback(GLFWwindow* window, int bufferWidth, int bufferHeight)
{
    Scene* scene = (Scene*) glfwGetWindowUserPointer(window);
    if (!scene || bufferWidth == 0 || bufferHeight == 0)
    {
        return;  // The size is 0 when the window is minimized
    }

    GLCall(glViewport(0, 0, bufferWidth, bufferHeight));

    int windowWidth, windowHeight;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    scene->camera.SetSize(windowWidth, windowHeight);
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

    // Handle changes of the window size
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
}