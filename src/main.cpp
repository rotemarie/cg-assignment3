#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <Debugger.h>
#include <Shader.h>
#include <Texture.h>
#include <Camera.h>
#include <Mesh.h>

#include <iostream>
#include <memory>
#include <string>
#include <vector>

/* Window size */
const unsigned int width = 800;
const unsigned int height = 800;
const float FOVdegree = 45.0f;  // Field Of View Angle
// Named nearPlane/farPlane because <windows.h> defines "near" and "far" as macros
const float nearPlane = 0.1f;
const float farPlane = 100.0f;

/* Initial camera position: AL is about 6 units tall, so from here all of him is visible (looking towards -Z) */
const glm::vec3 cameraPosition = glm::vec3(0.0f, -0.35f, 10.0f);

/* Path to the folder that contains the mesh files (.ply) to load.
   The default path is relative to the "bin" folder: place the mesh files in "src/res/meshes/parts",
   and they are copied to "bin/res/meshes/parts" when compiling.
   A full path works as well, for example: "C:/Users/me/Downloads/parts" (use "/" and not "\" in the path) */
const std::string meshesFolder = "res/meshes/parts";

/* Draw the edges of the meshes' triangles in black on top of the meshes (wireframe), to make their shapes visible */
const bool meshesWireframe = true;

int main(int argc, char* argv[])
{
    GLFWwindow* window;

    /* Initialize the library */
    if (!glfwInit())
    {
        return -1;
    }
    
    /* Set OpenGL to Version 3.3.0 */
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    /* Create a windowed mode window and its OpenGL context */
    window = glfwCreateWindow(width, height, "OpenGL", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    /* Load GLAD so it configures OpenGL */
    if (!gladLoadGL())
    {
        std::cout << "Error: failed to load OpenGL functions with GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }

    /* Control frame rate */
    glfwSwapInterval(1);

    /* Print OpenGL version after completing initialization */
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;

    /* Set scope so that on widow close the destructors will be called automatically */
    {
        /* Blend to fix images with transperancy */
        GLCall(glEnable(GL_BLEND));
        GLCall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));

        /* Load all the meshes from the meshes folder (each mesh has its own VAO, VBO and EBO) */
        std::vector<std::unique_ptr<Mesh>> meshes = Mesh::LoadFolder(meshesFolder);

        /* Create texture */
        Texture texture("res/textures/white.png");
        texture.Bind();
         
        /* Create shaders */
        Shader shader("res/shaders/basic.shader");
        shader.Bind();

        /* Unbind all to prevent accidentally modifying them */
        shader.Unbind();

        /* Enables the Depth Buffer */
    	GLCall(glEnable(GL_DEPTH_TEST));

        /* Create camera */
        Camera camera(width, height);
        camera.SetPosition(cameraPosition);
        camera.SetPerspective(FOVdegree, nearPlane, farPlane);
        camera.EnableInputs(window);

        /* Loop until the user closes the window */
        while (!glfwWindowShouldClose(window))
        {
            /* Set white background color */
            GLCall(glClearColor(1.0f, 1.0f, 1.0f, 1.0f));

            /* Render here */
            GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

            /* The parts are already modeled in their correct positions, so the Model matrix is the identity */
            glm::mat4 model = glm::mat4(1.0f);
            glm::mat4 mvp = camera.GetProjectionMatrix() * camera.GetViewMatrix() * model;

            /* u_Color is multiplied by the mesh colors: white keeps them as they are, black fits the wireframe of all the meshes */
            glm::vec4 color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
            glm::vec4 wireframeColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

            shader.Bind();
            shader.SetUniform1i("u_Texture", 0);
            shader.SetUniformMat4f("u_MVP", mvp);

            for (const std::unique_ptr<Mesh>& mesh : meshes)
            {
                /* Draw the mesh with its own colors */
                shader.SetUniform4f("u_Color", color);
                mesh->Draw();

                /* Draw the wireframe of the mesh on top of it (uses the same u_MVP, so it stays on the mesh) */
                if (meshesWireframe)
                {
                    shader.SetUniform4f("u_Color", wireframeColor);
                    mesh->DrawWireframe();
                }
            }

            /* Swap front and back buffers */
            glfwSwapBuffers(window);

            /* Poll for and process events */
            glfwPollEvents();
        }
    }

    glfwTerminate();
    return 0;
}