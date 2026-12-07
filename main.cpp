#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <iterator>
#include <random>
#include <string>
#include <utility>
#include <vector>
#include "paths.h"
#include "shader.h"
#include "mesh.h"
#include "sphere.h"
#include "ring.h"
#include "skybox.h"
#include "camera.h"
#include "texture.h"
#include "model.h"
#include "crumbs.h"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const char* WINDOW_TITLE = "Batoooooon Solar System";
const float CLEAR_COLOR[4] = {0.02f, 0.06f, 0.12f, 1.0f};

const glm::vec3 CAMERA_POSITION(0.0f, 11.0f, 32.0f);
const float CAMERA_YAW = -90.0f;
const float CAMERA_PITCH = -23.0f;
const float CAMERA_SPEED = 14.0f;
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
const float LIGHT_CONSTANT = 1.0f;
const float LIGHT_LINEAR = 0.022f;
const float LIGHT_QUADRATIC = 0.0019f;

const glm::vec3 FILL_LIGHT_DIRECTION(-0.4f, -0.8f, -0.45f);
const glm::vec3 FILL_LIGHT_COLOR(0.10f, 0.17f, 0.38f);

const int MAX_STAR_LIGHTS = 30;
const int STAR_COUNT = 12;
const unsigned int STAR_SEED = 4242;
const float STAR_MIN_RADIUS = 4.0f;
const float STAR_MAX_RADIUS = 10.0f;
const float STAR_MIN_HEIGHT = 3.0f;
const float STAR_MAX_HEIGHT = 8.0f;
const float STAR_MIN_SIZE = 0.2f;
const float STAR_MAX_SIZE = 0.4f;
const float STAR_EMISSION = 1.0f;
const float STAR_LIGHT_INTENSITY = 1.4f;
const float STAR_CONSTANT = 1.0f;
const float STAR_LINEAR = 0.05f;
const float STAR_QUADRATIC = 0.012f;
const glm::vec3 STAR_COLORS[] = {
    glm::vec3(1.0f, 1.0f, 1.0f),
    glm::vec3(0.75f, 0.85f, 1.0f),
    glm::vec3(1.0f, 0.95f, 0.6f),
    glm::vec3(1.0f, 0.75f, 0.85f)};
static_assert(STAR_COUNT <= MAX_STAR_LIGHTS, "STAR_COUNT must not exceed MAX_STAR_LIGHTS");

const float AMBIENT_STRENGTH = 0.10f;
const float SPECULAR_STRENGTH = 0.5f;
const float SHININESS = 32.0f;

const float SIMULATION_SPEED = 1.0f;

const int SPHERE_STACKS = 32;
const int SPHERE_SECTORS = 64;

const char* CAT_MODEL_PATH = "assets/models/catt.glb";
const char* BAGUETTE_MODEL_PATH = "assets/models/baguette.glb";
const char* CHEESE_MODEL_PATH = "assets/models/cheese.glb";
const float CAT_SIZE = 5.0f;
const float CAT_ROTATION_Y = 3.14159f;
const float CAT_SPIN_SPEED = 0.16f;
const glm::vec3 CAT_EMISSIVE_COLOR(0.65f, 0.48f, 0.32f);
const glm::vec3 CAT_TINT_COLOR(1.0f, 0.78f, 0.52f);
const glm::vec3 LIGHT_COLOR(2.0f, 1.375f, 0.812f);
const float CAT_TINT_STRENGTH = 0.85f;
const float ASTEROID_MODEL_SIZE = 1.0f;

const std::vector<std::string> PLANET_TEXTURE_PATHS = {
    "assets/textures/yarn.png",
    "assets/textures/donut.png",
    "assets/textures/cookie.png",
    "assets/textures/tennis_ball.png",
    "assets/textures/marshmallow.png",
    "assets/textures/chocolate.png"};

const float BODY_SIZE_SCALE = 1.3f;

const float SKY_BRIGHTNESS = 1.0f;

const int CRUMB_COUNT = 15;
const float CRUMB_SIZE = 0.11f;
const float CRUMB_SPREAD = 0.35f;
const float CRUMB_ALPHA = 0.9f;
const float CRUMB_TRAIL_TIME = 8.0f;
static_assert(CRUMB_COUNT <= 16, "CRUMB_COUNT must not exceed 16");

const std::vector<std::string> SKYBOX_FACE_PATHS = {
    "assets/skybox/right.png",
    "assets/skybox/left.png",
    "assets/skybox/top.png",
    "assets/skybox/bottom.png",
    "assets/skybox/front.png",
    "assets/skybox/back.png"};

const int ORBIT_SEGMENTS = 256;
const bool DRAW_MOON_ORBITS = false;
const float ORBIT_MIN_GAP = 1.0f;
const glm::vec4 ORBIT_COLOR(1.0f, 0.82f, 0.30f, 0.22f);

struct Body
{
    int parent;
    float orbitRadius;
    float orbitSpeed;
    float orbitTilt;
    float phase;
    float size;
    float spinSpeed;
    int textureLayer;
    glm::vec3 color;
};

const Body BODIES[] = {
    {-1, 6.5f, 0.60f, 0.0f, 0.0f, 0.60f, 1.2f, 0, glm::vec3(1.0f)},
    {0, 1.1f, 2.20f, 25.0f, 1.0f, 0.18f, 0.5f, 4, glm::vec3(1.0f)},
    {-1, 11.0f, 0.27f, 0.0f, 2.1f, 0.80f, 0.8f, 1, glm::vec3(1.0f)},
    {-1, 16.7f, 0.15f, 0.0f, 4.0f, 0.70f, 0.6f, 2, glm::vec3(1.0f)},
    {3, 1.3f, 1.60f, 15.0f, 0.5f, 0.20f, 0.5f, 5, glm::vec3(1.0f)},
    {3, 2.0f, 1.00f, -20.0f, 3.0f, 0.15f, 0.5f, 4, glm::vec3(1.0f, 0.9f, 0.65f)},
    {-1, 22.5f, 0.10f, 0.0f, 5.2f, 0.90f, 1.5f, 3, glm::vec3(1.0f)}};

const int BAGUETTE_COUNT = 60;
const int CHEESE_COUNT = 40;
const unsigned int BAGUETTE_SEED = 1234;
const unsigned int CHEESE_SEED = 5678;
const float ASTEROID_MIN_RADIUS = 18.0f;
const float ASTEROID_MAX_RADIUS = 26.0f;
const float BAGUETTE_MIN_SCALE = 0.6f;
const float BAGUETTE_MAX_SCALE = 1.1f;
const float CHEESE_MIN_SCALE = 0.35f;
const float CHEESE_MAX_SCALE = 0.7f;
const float ASTEROID_MIN_ELLIPSE_RATIO = 0.85f;
const float ASTEROID_MAX_TILT_DEGREES = 12.0f;
const float ASTEROID_MAX_HEIGHT = 3.0f;
const float ASTEROID_SPEED_FACTOR = 2.0f;
const float ASTEROID_MIN_SPIN = 0.05f;
const float ASTEROID_MAX_SPIN = 0.3f;
const float ASTEROID_DRIFT_AMPLITUDE = 0.8f;
const float ASTEROID_MIN_DRIFT_FREQUENCY = 0.1f;
const float ASTEROID_MAX_DRIFT_FREQUENCY = 0.4f;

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
    glm::vec3 driftFrequency;
    glm::vec3 driftPhase;
    float scale;
    glm::vec3 tint;
};

struct Star
{
    float radius;
    float height;
    float angle;
    float size;
    glm::vec3 color;
};

struct Material
{
    GLuint texture;
    glm::vec3 emissiveColor;
    glm::vec3 tintColor;
    float tintStrength;
};

struct Scene
{
    Mesh sphereMesh;
    Model cat;
    Model baguette;
    Model cheese;
    Mesh ringMesh;
    GLuint whiteTexture;
    GLuint planetTextures;
    std::vector<Asteroid> baguetteAsteroids;
    std::vector<Asteroid> cheeseAsteroids;
    std::vector<Star> stars;
    std::vector<InstanceData> bodyInstances;
    std::vector<InstanceData> catInstances;
    std::vector<InstanceData> baguetteInstances;
    std::vector<InstanceData> cheeseInstances;
    std::vector<InstanceData> orbitInstances;
    Mesh skyboxMesh;
    GLuint skyboxTexture;
    Shader skyboxShader;
    CrumbTrails crumbTrails;
    Shader crumbShader;
    std::vector<CrumbPoint> crumbPoints;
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

glm::vec3 randomVec3(std::mt19937& generator, float minValue, float maxValue)
{
    return glm::vec3(randomFloat(generator, minValue, maxValue), randomFloat(generator, minValue, maxValue), randomFloat(generator, minValue, maxValue));
}

Asteroid generateAsteroid(std::mt19937& generator, float minScale, float maxScale)
{
    Asteroid asteroid;
    asteroid.semiMajor = randomFloat(generator, ASTEROID_MIN_RADIUS, ASTEROID_MAX_RADIUS);
    asteroid.semiMinor = asteroid.semiMajor * randomFloat(generator, ASTEROID_MIN_ELLIPSE_RATIO, 1.0f);
    asteroid.angle = randomFloat(generator, 0.0f, glm::two_pi<float>());
    float direction = randomFloat(generator, 0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f;
    asteroid.speed = direction * ASTEROID_SPEED_FACTOR * std::pow(asteroid.semiMajor, -1.5f) * randomFloat(generator, 0.9f, 1.1f);
    asteroid.orbitRotation = randomFloat(generator, 0.0f, glm::two_pi<float>());
    asteroid.tilt = glm::radians(randomFloat(generator, -ASTEROID_MAX_TILT_DEGREES, ASTEROID_MAX_TILT_DEGREES));
    asteroid.height = randomFloat(generator, -ASTEROID_MAX_HEIGHT, ASTEROID_MAX_HEIGHT);
    glm::vec3 axis = randomVec3(generator, -1.0f, 1.0f);
    asteroid.spinAxis = glm::length(axis) > 0.001f ? glm::normalize(axis) : glm::vec3(0.0f, 1.0f, 0.0f);
    asteroid.spinSpeed = randomFloat(generator, ASTEROID_MIN_SPIN, ASTEROID_MAX_SPIN);
    asteroid.spinPhase = randomFloat(generator, 0.0f, glm::two_pi<float>());
    asteroid.driftFrequency = randomVec3(generator, ASTEROID_MIN_DRIFT_FREQUENCY, ASTEROID_MAX_DRIFT_FREQUENCY);
    asteroid.driftPhase = randomVec3(generator, 0.0f, glm::two_pi<float>());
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

std::vector<Star> generateStars(int count, unsigned int seed)
{
    std::mt19937 generator(seed);
    std::vector<Star> stars;
    stars.reserve(count);
    for (int i = 0; i < count; i++)
    {
        Star star;
        star.radius = randomFloat(generator, STAR_MIN_RADIUS, STAR_MAX_RADIUS);
        float height = randomFloat(generator, -STAR_MAX_HEIGHT, STAR_MAX_HEIGHT);
        star.height = height < 0.0f ? height - STAR_MIN_HEIGHT : height + STAR_MIN_HEIGHT;
        star.angle = randomFloat(generator, 0.0f, glm::two_pi<float>());
        star.size = randomFloat(generator, STAR_MIN_SIZE, STAR_MAX_SIZE);
        star.color = STAR_COLORS[i % std::size(STAR_COLORS)];
        stars.push_back(star);
    }
    return stars;
}

std::vector<std::string> resolveProjectPaths(const std::vector<std::string>& relativePaths)
{
    std::vector<std::string> resolved;
    for (const std::string& relativePath : relativePaths)
    {
        resolved.push_back(resolveProjectPath(relativePath));
    }
    return resolved;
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
        createRingMesh(ORBIT_SEGMENTS),
        createWhiteTexture(),
        loadTextureArray(resolveProjectPaths(PLANET_TEXTURE_PATHS)),
        generateAsteroids(BAGUETTE_COUNT, BAGUETTE_SEED, BAGUETTE_MIN_SCALE, BAGUETTE_MAX_SCALE),
        generateAsteroids(CHEESE_COUNT, CHEESE_SEED, CHEESE_MIN_SCALE, CHEESE_MAX_SCALE),
        generateStars(STAR_COUNT, STAR_SEED),
        {},
        {},
        {},
        {},
        {},
        createCubeMesh(),
        loadCubemap(resolveProjectPaths(SKYBOX_FACE_PATHS)),
        Shader(resolveProjectPath("shaders/skybox.vert"), resolveProjectPath("shaders/skybox.frag")),
        CrumbTrails(BAGUETTE_COUNT),
        Shader(resolveProjectPath("shaders/crumb.vert"), resolveProjectPath("shaders/crumb.frag"), resolveProjectPath("shaders/crumb.geom")),
        {}};
    assignFallbackTexture(scene.cat, scene.whiteTexture);
    assignFallbackTexture(scene.baguette, scene.whiteTexture);
    assignFallbackTexture(scene.cheese, scene.whiteTexture);
    scene.sphereMesh.setupInstancing(std::size(BODIES) + scene.stars.size());
    scene.cat.mesh.setupInstancing(1);
    scene.baguette.mesh.setupInstancing(scene.baguetteAsteroids.size());
    scene.cheese.mesh.setupInstancing(scene.cheeseAsteroids.size());
    scene.ringMesh.setupInstancing(std::size(BODIES));
    return scene;
}

void destroyScene(Scene& scene)
{
    scene.sphereMesh.destroy();
    scene.cat.mesh.destroy();
    scene.baguette.mesh.destroy();
    scene.cheese.mesh.destroy();
    scene.ringMesh.destroy();
    scene.skyboxMesh.destroy();
    scene.skyboxShader.destroy();
    scene.crumbTrails.destroy();
    scene.crumbShader.destroy();
    glDeleteTextures(1, &scene.skyboxTexture);
    glDeleteTextures(1, &scene.whiteTexture);
    glDeleteTextures(1, &scene.planetTextures);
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

glm::vec3 computeStarPosition(const Star& star)
{
    return glm::vec3(star.radius * std::cos(star.angle), star.height, star.radius * std::sin(star.angle));
}

void uploadCameraUniforms(const Shader& shader)
{
    shader.setMat4("uProjection", createProjectionMatrix());
    shader.setMat4("uView", createViewMatrix());
    shader.setVec3("uViewPosition", camera.getPosition());
}

void uploadPointLightUniforms(const Shader& shader)
{
    shader.setVec3("uPointLight.position", LIGHT_POSITION);
    shader.setVec3("uPointLight.color", LIGHT_COLOR);
    shader.setFloat("uPointLight.constant", LIGHT_CONSTANT);
    shader.setFloat("uPointLight.linear", LIGHT_LINEAR);
    shader.setFloat("uPointLight.quadratic", LIGHT_QUADRATIC);
}

void uploadDirectionalLightUniforms(const Shader& shader)
{
    shader.setVec3("uDirectionalLight.direction", FILL_LIGHT_DIRECTION);
    shader.setVec3("uDirectionalLight.color", FILL_LIGHT_COLOR);
}

void uploadStarLightUniforms(const Shader& shader, const std::vector<Star>& stars)
{
    shader.setInt("uStarCount", static_cast<int>(stars.size()));
    shader.setFloat("uStarConstant", STAR_CONSTANT);
    shader.setFloat("uStarLinear", STAR_LINEAR);
    shader.setFloat("uStarQuadratic", STAR_QUADRATIC);
    for (size_t i = 0; i < stars.size(); i++)
    {
        std::string prefix = "uStarLights[" + std::to_string(i) + "].";
        shader.setVec3(prefix + "position", computeStarPosition(stars[i]));
        shader.setVec3(prefix + "color", stars[i].color * STAR_LIGHT_INTENSITY);
    }
}

void uploadMaterialUniforms(const Shader& shader)
{
    shader.setFloat("uAmbientStrength", AMBIENT_STRENGTH);
    shader.setFloat("uSpecularStrength", SPECULAR_STRENGTH);
    shader.setFloat("uShininess", SHININESS);
    shader.setInt("uTexture", 0);
    shader.setInt("uPlanetTextures", 1);
}

float computeOrbitRadius(const Body& body)
{
    return body.parent < 0 ? body.orbitRadius : body.orbitRadius * BODY_SIZE_SCALE;
}

glm::mat4 computeOrbitPlane(const Body& body, const std::vector<glm::mat4>& orbitMatrices)
{
    glm::mat4 parentOrbit = body.parent < 0 ? glm::mat4(1.0f) : orbitMatrices[body.parent];
    return glm::rotate(parentOrbit, glm::radians(body.orbitTilt), glm::vec3(1.0f, 0.0f, 0.0f));
}

std::vector<glm::mat4> computeOrbitMatrices(float time)
{
    std::vector<glm::mat4> orbitMatrices(std::size(BODIES));
    for (size_t i = 0; i < std::size(BODIES); i++)
    {
        const Body& body = BODIES[i];
        glm::mat4 orbit = computeOrbitPlane(body, orbitMatrices);
        orbit = glm::rotate(orbit, body.phase + body.orbitSpeed * time, glm::vec3(0.0f, 1.0f, 0.0f));
        orbitMatrices[i] = glm::translate(orbit, glm::vec3(computeOrbitRadius(body), 0.0f, 0.0f));
    }
    return orbitMatrices;
}

float computeSystemExtent(size_t planetIndex)
{
    float extent = BODIES[planetIndex].size * BODY_SIZE_SCALE;
    for (const Body& body : BODIES)
    {
        if (body.parent == static_cast<int>(planetIndex))
        {
            extent = std::max(extent, (body.orbitRadius + body.size) * BODY_SIZE_SCALE);
        }
    }
    return extent;
}

void warnOrbitLayout(const std::string& message)
{
    std::cerr << "Orbit layout warning: " << message << "\n";
}

bool checkPlanetOrbits(float& outermostEdge)
{
    bool valid = true;
    for (size_t i = 0; i < std::size(BODIES); i++)
    {
        if (BODIES[i].parent >= 0)
        {
            continue;
        }
        float innerEdge = BODIES[i].orbitRadius - computeSystemExtent(i);
        float outerEdge = BODIES[i].orbitRadius + computeSystemExtent(i);
        outermostEdge = std::max(outermostEdge, outerEdge);
        if (innerEdge < CAT_SIZE * 0.65f + ORBIT_MIN_GAP)
        {
            warnOrbitLayout("body " + std::to_string(i) + " is too close to the cat");
            valid = false;
        }
        for (size_t j = i + 1; j < std::size(BODIES); j++)
        {
            if (BODIES[j].parent >= 0)
            {
                continue;
            }
            float otherInner = BODIES[j].orbitRadius - computeSystemExtent(j);
            float otherOuter = BODIES[j].orbitRadius + computeSystemExtent(j);
            if (otherInner < outerEdge + ORBIT_MIN_GAP && innerEdge < otherOuter + ORBIT_MIN_GAP)
            {
                warnOrbitLayout("bodies " + std::to_string(i) + " and " + std::to_string(j) + " overlap (planets and their moons)");
                valid = false;
            }
        }
    }
    return valid;
}


void checkOrbitLayout()
{
    float outermostEdge = 0.0f;
    bool planetsValid = checkPlanetOrbits(outermostEdge);
    if (planetsValid)
    {
        std::cout << "Orbit layout OK: planet systems do not overlap\n";
    }
}

void updateBodyInstances(std::vector<InstanceData>& instances, const std::vector<glm::mat4>& orbitMatrices, float time)
{
    instances.clear();
    for (size_t i = 0; i < std::size(BODIES); i++)
    {
        const Body& body = BODIES[i];
        glm::mat4 model = glm::rotate(orbitMatrices[i], body.spinSpeed * time, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(body.size * BODY_SIZE_SCALE));
        instances.push_back({model, body.color, static_cast<float>(body.textureLayer), 0.0f});
    }
}

void updateOrbitPathInstances(std::vector<InstanceData>& instances, const std::vector<glm::mat4>& orbitMatrices)
{
    instances.clear();
    for (const Body& body : BODIES)
    {
        if (body.parent >= 0 && !DRAW_MOON_ORBITS)
        {
            continue;
        }
        glm::mat4 model = glm::scale(computeOrbitPlane(body, orbitMatrices), glm::vec3(computeOrbitRadius(body)));
        instances.push_back({model, glm::vec3(1.0f)});
    }
}

void appendStarInstances(std::vector<InstanceData>& instances, const std::vector<Star>& stars)
{
    for (const Star& star : stars)
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), computeStarPosition(star));
        model = glm::scale(model, glm::vec3(star.size));
        instances.push_back({model, star.color, -1.0f, STAR_EMISSION});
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
    glm::vec3 drift(
        std::sin(asteroid.driftFrequency.x * time + asteroid.driftPhase.x),
        std::sin(asteroid.driftFrequency.y * time + asteroid.driftPhase.y),
        std::sin(asteroid.driftFrequency.z * time + asteroid.driftPhase.z));
    glm::mat4 orbitPlane = glm::rotate(glm::mat4(1.0f), asteroid.orbitRotation, glm::vec3(0.0f, 1.0f, 0.0f));
    orbitPlane = glm::rotate(orbitPlane, asteroid.tilt, glm::vec3(1.0f, 0.0f, 0.0f));
    glm::mat4 model = glm::translate(orbitPlane, position + drift * ASTEROID_DRIFT_AMPLITUDE);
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

void updateCrumbPoints(std::vector<CrumbPoint>& points, const std::vector<InstanceData>& instances, const std::vector<Asteroid>& asteroids, float time)
{
    points.clear();
    for (size_t i = 0; i < asteroids.size(); i++)
    {
        glm::vec3 position(instances[i].model[3]);
        glm::vec3 pastPosition(computeAsteroidMatrix(asteroids[i], time - CRUMB_TRAIL_TIME)[3]);
        points.push_back({position, pastPosition - position});
    }
}

void updateScene(Scene& scene, float time)
{
    std::vector<glm::mat4> orbitMatrices = computeOrbitMatrices(time);
    updateBodyInstances(scene.bodyInstances, orbitMatrices, time);
    appendStarInstances(scene.bodyInstances, scene.stars);
    updateOrbitPathInstances(scene.orbitInstances, orbitMatrices);
    updateCatInstances(scene.catInstances, time);
    updateAsteroidInstances(scene.baguetteInstances, scene.baguetteAsteroids, time);
    updateAsteroidInstances(scene.cheeseInstances, scene.cheeseAsteroids, time);
    updateCrumbPoints(scene.crumbPoints, scene.baguetteInstances, scene.baguetteAsteroids, time);
}

void drawInstances(const Shader& shader, const Mesh& mesh, const std::vector<InstanceData>& instances, const Material& material)
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, material.texture);
    shader.setVec3("uEmissiveColor", material.emissiveColor);
    shader.setVec3("uTintColor", material.tintColor);
    shader.setFloat("uTintStrength", material.tintStrength);
    mesh.updateInstances(instances);
    mesh.drawInstanced(instances.size());
}

void drawScene(const Shader& shader, const Scene& scene)
{
    const glm::vec3 black(0.0f);
    const glm::vec3 white(1.0f);
    Material planetMaterial{scene.whiteTexture, black, white, 0.0f};
    Material catMaterial{scene.cat.texture, CAT_EMISSIVE_COLOR, CAT_TINT_COLOR, CAT_TINT_STRENGTH};
    Material baguetteMaterial{scene.baguette.texture, black, white, 0.0f};
    Material cheeseMaterial{scene.cheese.texture, black, white, 0.0f};
    drawInstances(shader, scene.sphereMesh, scene.bodyInstances, planetMaterial);
    drawInstances(shader, scene.cat.mesh, scene.catInstances, catMaterial);
    drawInstances(shader, scene.baguette.mesh, scene.baguetteInstances, baguetteMaterial);
    drawInstances(shader, scene.cheese.mesh, scene.cheeseInstances, cheeseMaterial);
}

void drawSkybox(const Scene& scene)
{
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    scene.skyboxShader.use();
    scene.skyboxShader.setMat4("uView", createViewMatrix());
    scene.skyboxShader.setMat4("uProjection", createProjectionMatrix());
    scene.skyboxShader.setInt("uSkybox", 0);
    scene.skyboxShader.setFloat("uSkyBrightness", SKY_BRIGHTNESS);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, scene.skyboxTexture);
    scene.skyboxMesh.draw();
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void drawOrbitPaths(const Shader& orbitShader, const Scene& scene)
{
    if (scene.orbitInstances.empty())
    {
        return;
    }
    orbitShader.use();
    orbitShader.setMat4("uProjection", createProjectionMatrix());
    orbitShader.setMat4("uView", createViewMatrix());
    orbitShader.setVec4("uOrbitColor", ORBIT_COLOR);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    scene.ringMesh.updateInstances(scene.orbitInstances);
    scene.ringMesh.drawInstanced(scene.orbitInstances.size(), GL_LINE_LOOP);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void drawCrumbTrails(const Scene& scene)
{
    if (scene.crumbPoints.empty())
    {
        return;
    }
    scene.crumbShader.use();
    scene.crumbShader.setMat4("uView", createViewMatrix());
    scene.crumbShader.setMat4("uProjection", createProjectionMatrix());
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    scene.crumbTrails.update(scene.crumbPoints);
    scene.crumbTrails.draw(scene.crumbPoints.size());
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void uploadStaticUniforms(const Shader& shader, const Scene& scene)
{
    shader.use();
    uploadPointLightUniforms(shader);
    uploadDirectionalLightUniforms(shader);
    uploadStarLightUniforms(shader, scene.stars);
    uploadMaterialUniforms(shader);
    scene.crumbShader.use();
    scene.crumbShader.setInt("uCrumbCount", CRUMB_COUNT);
    scene.crumbShader.setFloat("uCrumbSize", CRUMB_SIZE);
    scene.crumbShader.setFloat("uCrumbSpread", CRUMB_SPREAD);
    scene.crumbShader.setFloat("uCrumbAlpha", CRUMB_ALPHA);
}

void render(const Shader& shader, const Shader& orbitShader, Scene& scene, float time)
{
    float simulationTime = time * SIMULATION_SPEED;
    glClearColor(CLEAR_COLOR[0], CLEAR_COLOR[1], CLEAR_COLOR[2], CLEAR_COLOR[3]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader.use();
    uploadCameraUniforms(shader);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D_ARRAY, scene.planetTextures);
    updateScene(scene, simulationTime);
    drawScene(shader, scene);
    drawSkybox(scene);
    drawOrbitPaths(orbitShader, scene);
    drawCrumbTrails(scene);
}

void runMainLoop(GLFWwindow* window, const Shader& shader, const Shader& orbitShader, Scene& scene)
{
    double lastFrameTime = glfwGetTime();
    while (!glfwWindowShouldClose(window))
    {
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastFrameTime);
        lastFrameTime = currentTime;
        processInput(window, deltaTime);
        render(shader, orbitShader, scene, static_cast<float>(currentTime));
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
    checkOrbitLayout();
    setupInput(window);
    setupGlState();
    Shader shader(resolveProjectPath("shaders/phong.vert"), resolveProjectPath("shaders/phong.frag"));
    Shader orbitShader(resolveProjectPath("shaders/orbit.vert"), resolveProjectPath("shaders/orbit.frag"));
    Scene scene = createScene();
    uploadStaticUniforms(shader, scene);
    runMainLoop(window, shader, orbitShader, scene);
    destroyScene(scene);
    orbitShader.destroy();
    shader.destroy();
    shutdown(window);
    return 0;
}