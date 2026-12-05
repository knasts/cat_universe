#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <utility>
#include "shader.h"
#include "mesh.h"
#include "sphere.h"
#include "camera.h"
#include "paths.h"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const char* WINDOW_TITLE = "Cat Solar System";
const float CLEAR_COLOR[4] = {0.02f, 0.02f, 0.06f, 1.0f};

const glm::vec3 CAMERA_POSITION(0.0f, 1.5f, 7.0f);
const float CAMERA_YAW = -90.0f;
const float CAMERA_PITCH = -12.0f;
const float CAMERA_SPEED = 4.0f;
const float CAMERA_SPRINT_MULTIPLIER = 3.0f;
const float FIELD_OF_VIEW = 45.0f;
const float NEAR_PLANE = 0.1f;
const float FAR_PLANE = 100.0f;

const std::pair<int, CameraMovement> CAMERA_KEYS[] = {
    {GLFW_KEY_W, CameraMovement::Forward},
    {GLFW_KEY_S, CameraMovement::Backward},
    {GLFW_KEY_A, CameraMovement::Left},
    {GLFW_KEY_D, CameraMovement::Right},
    {GLFW_KEY_E, CameraMovement::Up},
    {GLFW_KEY_Q, CameraMovement::Down}};

const glm::vec3 LIGHT_COLOR(1.0f, 0.7f, 0.4f);
const float LIGHT_CONSTANT = 1.0f;
const float LIGHT_LINEAR = 0.09f;
const float LIGHT_QUADRATIC = 0.032f;
const float LIGHT_ORBIT_RADIUS = 4.0f;
const float LIGHT_ORBIT_HEIGHT = 2.0f;
const float LIGHT_ORBIT_SPEED = 0.8f;

const float AMBIENT_STRENGTH = 0.08f;
const float SPECULAR_STRENGTH = 0.5f;
const float SHININESS = 32.0f;

const int SPHERE_STACKS = 32;
const int SPHERE_SECTORS = 64;
const glm::vec3 BIG_SPHERE_COLOR(0.9f, 0.9f, 0.95f);
const glm::vec3 SMALL_SPHERE_COLOR(0.9f, 0.5f, 0.3f);
const glm::vec3 SMALL_SPHERE_POSITION(2.5f, 0.0f, 0.0f);
const float SMALL_SPHERE_SCALE = 0.4f;

int framebufferWidth = WINDOW_WIDTH;
int framebufferHeight = WINDOW_HEIGHT;

Camera camera(CAMERA_POSITION, CAMERA_YAW, CAMERA_PITCH, FIELD_OF_VIEW);
double lastMouseX = 0.0;
double lastMouseY = 0.0;
bool firstMouse = true;
bool mouseCaptured = true;

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    if (width == 0 || height == 0)
    {
        return;
    }
    framebufferWidth = width;
    framebufferHeight = height;
    glViewport(0, 0, width, height);
}

void setMouseCapture(GLFWwindow* window, bool captured)
{
    mouseCaptured = captured;
    firstMouse = true;
    glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

void mouseCallback(GLFWwindow* window, double x, double y)
{
    if (!mouseCaptured)
    {
        return;
    }
    if (firstMouse)
    {
        lastMouseX = x;
        lastMouseY = y;
        firstMouse = false;
    }
    float xOffset = static_cast<float>(x - lastMouseX);
    float yOffset = static_cast<float>(lastMouseY - y);
    lastMouseX = x;
    lastMouseY = y;
    camera.rotate(xOffset, yOffset);
}

void scrollCallback(GLFWwindow* window, double xOffset, double yOffset)
{
    camera.zoom(static_cast<float>(yOffset));
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_TAB && action == GLFW_PRESS)
    {
        setMouseCapture(window, !mouseCaptured);
    }
}

void setupInput(GLFWwindow* window)
{
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);
    setMouseCapture(window, true);
    if (glfwRawMouseMotionSupported())
    {
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
}

bool initGlfw()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return false;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    return true;
}

GLFWwindow* createWindow()
{
    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Failed to create window\n";
        return nullptr;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSwapInterval(1);
    return window;
}

bool initGlew()
{
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cerr << "Failed to initialize GLEW\n";
        return false;
    }
    glGetError();
    return true;
}

void printOpenGLInfo()
{
    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << "\n";
    std::cout << "GLSL version:   " << glGetString(GL_SHADING_LANGUAGE_VERSION) << "\n";
    std::cout << "Renderer:       " << glGetString(GL_RENDERER) << "\n";
    std::cout << "Vendor:         " << glGetString(GL_VENDOR) << "\n";
}

void setupGlState()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
}

void processCameraMovement(GLFWwindow* window, float deltaTime)
{
    float speed = CAMERA_SPEED;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    {
        speed *= CAMERA_SPRINT_MULTIPLIER;
    }
    for (const auto& binding : CAMERA_KEYS)
    {
        if (glfwGetKey(window, binding.first) == GLFW_PRESS)
        {
            camera.move(binding.second, speed * deltaTime);
        }
    }
}

void processInput(GLFWwindow* window, float deltaTime)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    processCameraMovement(window, deltaTime);
}

glm::mat4 createProjectionMatrix()
{
    float aspect = static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
    return camera.getProjectionMatrix(aspect, NEAR_PLANE, FAR_PLANE);
}

glm::mat4 createViewMatrix()
{
    return camera.getViewMatrix();
}

glm::vec3 computeLightPosition(float time)
{
    float angle = time * LIGHT_ORBIT_SPEED;
    return glm::vec3(std::cos(angle) * LIGHT_ORBIT_RADIUS, LIGHT_ORBIT_HEIGHT, std::sin(angle) * LIGHT_ORBIT_RADIUS);
}

void uploadCameraUniforms(const Shader& shader)
{
    shader.setMat4("uProjection", createProjectionMatrix());
    shader.setMat4("uView", createViewMatrix());
    shader.setVec3("uViewPosition", camera.getPosition());
}

void uploadLightUniforms(const Shader& shader, float time)
{
    shader.setVec3("uPointLight.position", computeLightPosition(time));
    shader.setVec3("uPointLight.color", LIGHT_COLOR);
    shader.setFloat("uPointLight.constant", LIGHT_CONSTANT);
    shader.setFloat("uPointLight.linear", LIGHT_LINEAR);
    shader.setFloat("uPointLight.quadratic", LIGHT_QUADRATIC);
}

void uploadMaterialUniforms(const Shader& shader)
{
    shader.setFloat("uAmbientStrength", AMBIENT_STRENGTH);
    shader.setFloat("uSpecularStrength", SPECULAR_STRENGTH);
    shader.setFloat("uShininess", SHININESS);
}

void drawSphere(const Shader& shader, const Mesh& mesh, const glm::mat4& model, const glm::vec3& color)
{
    shader.setMat4("uModel", model);
    shader.setMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
    shader.setVec3("uObjectColor", color);
    mesh.draw();
}

void drawScene(const Shader& shader, const Mesh& sphereMesh)
{
    glm::mat4 bigModel(1.0f);
    drawSphere(shader, sphereMesh, bigModel, BIG_SPHERE_COLOR);
    glm::mat4 smallModel = glm::translate(glm::mat4(1.0f), SMALL_SPHERE_POSITION);
    smallModel = glm::scale(smallModel, glm::vec3(SMALL_SPHERE_SCALE));
    drawSphere(shader, sphereMesh, smallModel, SMALL_SPHERE_COLOR);
}

void render(const Shader& shader, const Mesh& sphereMesh, float time)
{
    glClearColor(CLEAR_COLOR[0], CLEAR_COLOR[1], CLEAR_COLOR[2], CLEAR_COLOR[3]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader.use();
    uploadCameraUniforms(shader);
    uploadLightUniforms(shader, time);
    uploadMaterialUniforms(shader);
    drawScene(shader, sphereMesh);
}

void runMainLoop(GLFWwindow* window, const Shader& shader, const Mesh& sphereMesh)
{
    double lastFrameTime = glfwGetTime();
    while (!glfwWindowShouldClose(window))
    {
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastFrameTime);
        lastFrameTime = currentTime;
        processInput(window, deltaTime);
        render(shader, sphereMesh, static_cast<float>(currentTime));
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}

void shutdown(GLFWwindow* window)
{
    glfwDestroyWindow(window);
    glfwTerminate();
}

int main()
{
    if (!initGlfw())
    {
        return -1;
    }
    GLFWwindow* window = createWindow();
    if (!window)
    {
        glfwTerminate();
        return -1;
    }
    if (!initGlew())
    {
        shutdown(window);
        return -1;
    }
    printOpenGLInfo();
    setupInput(window);
    setupGlState();
    Shader shader(resolveProjectPath("shaders/phong.vert"), resolveProjectPath("shaders/phong.frag"));
    Mesh sphereMesh = createSphereMesh(1.0f, SPHERE_STACKS, SPHERE_SECTORS);
    runMainLoop(window, shader, sphereMesh);
    sphereMesh.destroy();
    shader.destroy();
    shutdown(window);
    return 0;
}
