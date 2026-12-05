#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <iostream>
#include <iterator>
#include <random>
#include <utility>
#include <vector>
#include "paths.h"
#include "shader.h"
#include "mesh.h"
#include "sphere.h"
#include "camera.h"
#include "texture.h"
#include "model.h"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const char* WINDOW_TITLE = "Cat Solar System";
const float CLEAR_COLOR[4] = {0.02f, 0.02f, 0.06f, 1.0f};

const glm::vec3 CAMERA_POSITION(0.0f, 14.0f, 40.0f);
const float CAMERA_YAW = -90.0f;
const float CAMERA_PITCH = -19.0f;
const float CAMERA_SPEED = 10.0f;
const float CAMERA_SPRINT_MULTIPLIER = 3.0f;
const float FIELD_OF_VIEW = 45.0f;
const float NEAR_PLANE = 0.1f;
const float FAR_PLANE = 300.0f;

const std::pair<int, CameraMovement> CAMERA_KEYS[] = {
    {GLFW_KEY_W, CameraMovement::Forward},
    {GLFW_KEY_S, CameraMovement::Backward},
    {GLFW_KEY_A, CameraMovement::Left},
    {GLFW_KEY_D, CameraMovement::Right},
    {GLFW_KEY_E, CameraMovement::Up},
    {GLFW_KEY_Q, CameraMovement::Down}};

const glm::vec3 LIGHT_POSITION(0.0f, 0.0f, 0.0f);
const glm::vec3 LIGHT_COLOR(1.4f, 0.95f, 0.55f);
const float LIGHT_CONSTANT = 1.0f;
const float LIGHT_LINEAR = 0.022f;
const float LIGHT_QUADRATIC = 0.0019f;

const float AMBIENT_STRENGTH = 0.08f;
const float SPECULAR_STRENGTH = 0.5f;
const float SHININESS = 32.0f;

const float SIMULATION_SPEED = 1.0f;

const int SPHERE_STACKS = 32;
const int SPHERE_SECTORS = 64;

const char* CAT_MODEL_PATH = "assets/cat.glb";
const char* BAGUETTE_MODEL_PATH = "assets/baguette.glb";
const char* CHEESE_MODEL_PATH = "assets/cheese.glb";
const float CAT_SIZE = 2.2f;
const float CAT_ROTATION_Y = 0.0f;
const float CAT_SPIN_SPEED = 0.15f;
const glm::vec3 CAT_EMISSIVE_COLOR(0.9f, 0.75f, 0.6f);
const float ASTEROID_MODEL_SIZE = 1.0f;

struct Body
{
    int parent;
    float orbitRadius;
    float orbitSpeed;
    float orbitTilt;
    float phase;
    float size;
    float spinSpeed;
    glm::vec3 color;
};

const Body BODIES[] = {
    {-1, 5.0f, 0.50f, 4.0f, 0.0f, 0.60f, 1.2f, glm::vec3(0.90f, 0.30f, 0.45f)},
    {0, 1.1f, 2.20f, 25.0f, 1.0f, 0.18f, 0.5f, glm::vec3(0.95f, 0.90f, 0.80f)},
    {-1, 7.8f, 0.28f, -6.0f, 2.1f, 0.80f, 0.8f, glm::vec3(0.95f, 0.60f, 0.75f)},
    {-1, 10.5f, 0.18f, 8.0f, 4.0f, 0.70f, 0.6f, glm::vec3(0.78f, 0.55f, 0.30f)},
    {3, 1.3f, 1.60f, 15.0f, 0.5f, 0.20f, 0.5f, glm::vec3(0.40f, 0.25f, 0.15f)},
    {3, 1.8f, 1.00f, -20.0f, 3.0f, 0.15f, 0.5f, glm::vec3(0.90f, 0.85f, 0.60f)},
    {-1, 13.5f, 0.12f, -3.0f, 5.2f, 0.90f, 1.5f, glm::vec3(0.80f, 0.95f, 0.20f)}};

const int BAGUETTE_COUNT = 120;
const int CHEESE_COUNT = 80;
const unsigned int BAGUETTE_SEED = 1234;
const unsigned int CHEESE_SEED = 5678;
const float ASTEROID_MIN_RADIUS = 18.0f;
const float ASTEROID_MAX_RADIUS = 22.0f;
const float BAGUETTE_MIN_SCALE = 0.6f;
const float BAGUETTE_MAX_SCALE = 1.1f;
const float CHEESE_MIN_SCALE = 0.35f;
const float CHEESE_MAX_SCALE = 0.7f;
const float ASTEROID_MIN_ELLIPSE_RATIO = 0.92f;
const float ASTEROID_MAX_TILT_DEGREES = 8.0f;
const float ASTEROID_MAX_HEIGHT = 1.5f;
const float ASTEROID_SPEED_FACTOR = 5.6f;
const float ASTEROID_MIN_SPIN = 0.3f;
const float ASTEROID_MAX_SPIN = 1.5f;

struct Asteroid
{
    float semiMajor;
    float semiMinor;
    float angle;
    float speed;
    float orbitRotation;
    float tilt;
    float height;
    glm::vec3 spinAxis;
    float spinSpeed;
    float spinPhase;
    float scale;
    glm::vec3 tint;
};

struct Scene
{
    Mesh sphereMesh;
    Model cat;
    Model baguette;
    Model cheese;
    GLuint whiteTexture;
    std::vector<Asteroid> baguetteAsteroids;
    std::vector<Asteroid> cheeseAsteroids;
    std::vector<InstanceData> bodyInstances;
    std::vector<InstanceData> catInstances;
    std::vector<InstanceData> baguetteInstances;
    std::vector<InstanceData> cheeseInstances;
};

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

float randomFloat(std::mt19937& generator, float minValue, float maxValue)
{
    return std::uniform_real_distribution<float>(minValue, maxValue)(generator);
}

Asteroid generateAsteroid(std::mt19937& generator, float minScale, float maxScale)
{
    Asteroid asteroid;
    asteroid.semiMajor = randomFloat(generator, ASTEROID_MIN_RADIUS, ASTEROID_MAX_RADIUS);
    asteroid.semiMinor = asteroid.semiMajor * randomFloat(generator, ASTEROID_MIN_ELLIPSE_RATIO, 1.0f);
    asteroid.angle = randomFloat(generator, 0.0f, glm::two_pi<float>());
    asteroid.speed = ASTEROID_SPEED_FACTOR * std::pow(asteroid.semiMajor, -1.5f) * randomFloat(generator, 0.9f, 1.1f);
    asteroid.orbitRotation = randomFloat(generator, 0.0f, glm::two_pi<float>());
    asteroid.tilt = glm::radians(randomFloat(generator, -ASTEROID_MAX_TILT_DEGREES, ASTEROID_MAX_TILT_DEGREES));
    asteroid.height = randomFloat(generator, -ASTEROID_MAX_HEIGHT, ASTEROID_MAX_HEIGHT);
    glm::vec3 axis(randomFloat(generator, -1.0f, 1.0f), randomFloat(generator, -1.0f, 1.0f), randomFloat(generator, -1.0f, 1.0f));
    asteroid.spinAxis = glm::length(axis) > 0.001f ? glm::normalize(axis) : glm::vec3(0.0f, 1.0f, 0.0f);
    asteroid.spinSpeed = randomFloat(generator, ASTEROID_MIN_SPIN, ASTEROID_MAX_SPIN);
    asteroid.spinPhase = randomFloat(generator, 0.0f, glm::two_pi<float>());
    asteroid.scale = randomFloat(generator, minScale, maxScale);
    asteroid.tint = glm::vec3(randomFloat(generator, 0.85f, 1.15f));
    return asteroid;
}

std::vector<Asteroid> generateAsteroids(int count, unsigned int seed, float minScale, float maxScale)
{
    std::mt19937 generator(seed);
    std::vector<Asteroid> asteroids;
    asteroids.reserve(count);
    for (int i = 0; i < count; i++)
    {
        asteroids.push_back(generateAsteroid(generator, minScale, maxScale));
    }
    return asteroids;
}

void assignFallbackTexture(Model& model, GLuint fallbackTexture)
{
    if (model.texture == 0)
    {
        model.texture = fallbackTexture;
    }
}

Scene createScene()
{
    Scene scene{
        createSphereMesh(1.0f, SPHERE_STACKS, SPHERE_SECTORS),
        loadModel(resolveProjectPath(CAT_MODEL_PATH), CAT_SIZE),
        loadModel(resolveProjectPath(BAGUETTE_MODEL_PATH), ASTEROID_MODEL_SIZE),
        loadModel(resolveProjectPath(CHEESE_MODEL_PATH), ASTEROID_MODEL_SIZE),
        createWhiteTexture(),
        generateAsteroids(BAGUETTE_COUNT, BAGUETTE_SEED, BAGUETTE_MIN_SCALE, BAGUETTE_MAX_SCALE),
        generateAsteroids(CHEESE_COUNT, CHEESE_SEED, CHEESE_MIN_SCALE, CHEESE_MAX_SCALE),
        {},
        {},
        {},
        {}};
    assignFallbackTexture(scene.cat, scene.whiteTexture);
    assignFallbackTexture(scene.baguette, scene.whiteTexture);
    assignFallbackTexture(scene.cheese, scene.whiteTexture);
    scene.sphereMesh.setupInstancing(std::size(BODIES));
    scene.cat.mesh.setupInstancing(1);
    scene.baguette.mesh.setupInstancing(scene.baguetteAsteroids.size());
    scene.cheese.mesh.setupInstancing(scene.cheeseAsteroids.size());
    return scene;
}

void destroyScene(Scene& scene)
{
    scene.sphereMesh.destroy();
    scene.cat.mesh.destroy();
    scene.baguette.mesh.destroy();
    scene.cheese.mesh.destroy();
    glDeleteTextures(1, &scene.whiteTexture);
    glDeleteTextures(1, &scene.baguette.texture);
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

void uploadCameraUniforms(const Shader& shader)
{
    shader.setMat4("uProjection", createProjectionMatrix());
    shader.setMat4("uView", createViewMatrix());
    shader.setVec3("uViewPosition", camera.getPosition());
}

void uploadLightUniforms(const Shader& shader)
{
    shader.setVec3("uPointLight.position", LIGHT_POSITION);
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
    shader.setInt("uTexture", 0);
}

void updateBodyInstances(std::vector<InstanceData>& instances, float time)
{
    instances.clear();
    std::vector<glm::mat4> orbitMatrices(std::size(BODIES));
    for (size_t i = 0; i < std::size(BODIES); i++)
    {
        const Body& body = BODIES[i];
        glm::mat4 orbit = body.parent < 0 ? glm::mat4(1.0f) : orbitMatrices[body.parent];
        orbit = glm::rotate(orbit, glm::radians(body.orbitTilt), glm::vec3(1.0f, 0.0f, 0.0f));
        orbit = glm::rotate(orbit, body.phase + body.orbitSpeed * time, glm::vec3(0.0f, 1.0f, 0.0f));
        orbit = glm::translate(orbit, glm::vec3(body.orbitRadius, 0.0f, 0.0f));
        orbitMatrices[i] = orbit;
        glm::mat4 model = glm::rotate(orbit, body.spinSpeed * time, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(body.size));
        instances.push_back({model, body.color});
    }
}

void updateCatInstances(std::vector<InstanceData>& instances, float time)
{
    instances.clear();
    glm::mat4 model = glm::rotate(glm::mat4(1.0f), CAT_ROTATION_Y + CAT_SPIN_SPEED * time, glm::vec3(0.0f, 1.0f, 0.0f));
    instances.push_back({model, glm::vec3(1.0f)});
}

glm::mat4 computeAsteroidMatrix(const Asteroid& asteroid, float time)
{
    float angle = asteroid.angle + asteroid.speed * time;
    float focalOffset = std::sqrt(asteroid.semiMajor * asteroid.semiMajor - asteroid.semiMinor * asteroid.semiMinor);
    glm::vec3 position(asteroid.semiMajor * std::cos(angle) - focalOffset, asteroid.height, asteroid.semiMinor * std::sin(angle));
    glm::mat4 orbitPlane = glm::rotate(glm::mat4(1.0f), asteroid.orbitRotation, glm::vec3(0.0f, 1.0f, 0.0f));
    orbitPlane = glm::rotate(orbitPlane, asteroid.tilt, glm::vec3(1.0f, 0.0f, 0.0f));
    glm::mat4 model = glm::translate(orbitPlane, position);
    model = glm::rotate(model, asteroid.spinSpeed * time + asteroid.spinPhase, asteroid.spinAxis);
    return glm::scale(model, glm::vec3(asteroid.scale));
}

void updateAsteroidInstances(std::vector<InstanceData>& instances, const std::vector<Asteroid>& asteroids, float time)
{
    instances.clear();
    for (const Asteroid& asteroid : asteroids)
    {
        instances.push_back({computeAsteroidMatrix(asteroid, time), asteroid.tint});
    }
}

void updateScene(Scene& scene, float time)
{
    updateBodyInstances(scene.bodyInstances, time);
    updateCatInstances(scene.catInstances, time);
    updateAsteroidInstances(scene.baguetteInstances, scene.baguetteAsteroids, time);
    updateAsteroidInstances(scene.cheeseInstances, scene.cheeseAsteroids, time);
}

void drawInstances(const Shader& shader, const Mesh& mesh, GLuint texture, const std::vector<InstanceData>& instances, const glm::vec3& emissiveColor)
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    shader.setVec3("uEmissiveColor", emissiveColor);
    mesh.updateInstances(instances);
    mesh.drawInstanced(instances.size());
}

void drawScene(const Shader& shader, const Scene& scene)
{
    const glm::vec3 noEmission(0.0f);
    drawInstances(shader, scene.sphereMesh, scene.whiteTexture, scene.bodyInstances, noEmission);
    drawInstances(shader, scene.cat.mesh, scene.cat.texture, scene.catInstances, CAT_EMISSIVE_COLOR);
    drawInstances(shader, scene.baguette.mesh, scene.baguette.texture, scene.baguetteInstances, noEmission);
    drawInstances(shader, scene.cheese.mesh, scene.cheese.texture, scene.cheeseInstances, noEmission);
}

void render(const Shader& shader, Scene& scene, float time)
{
    glClearColor(CLEAR_COLOR[0], CLEAR_COLOR[1], CLEAR_COLOR[2], CLEAR_COLOR[3]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader.use();
    uploadCameraUniforms(shader);
    uploadLightUniforms(shader);
    uploadMaterialUniforms(shader);
    updateScene(scene, time * SIMULATION_SPEED);
    drawScene(shader, scene);
}

void runMainLoop(GLFWwindow* window, const Shader& shader, Scene& scene)
{
    double lastFrameTime = glfwGetTime();
    while (!glfwWindowShouldClose(window))
    {
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastFrameTime);
        lastFrameTime = currentTime;
        processInput(window, deltaTime);
        render(shader, scene, static_cast<float>(currentTime));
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
    Scene scene = createScene();
    runMainLoop(window, shader, scene);
    destroyScene(scene);
    shader.destroy();
    shutdown(window);
    return 0;
}
