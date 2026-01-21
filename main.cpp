//
//  main.cpp
//  OpenGL Project - Forest Scene
//  Organized for: Computer Graphics Exam
//

// ------------------------------------------------------------------------------------------------
// --- SECȚIUNEA 1: INCLUDES & DEFINES ---
// ------------------------------------------------------------------------------------------------
#if defined (__APPLE__)
#define GLFW_INCLUDE_GLCOREARB
#define GL_SILENCE_DEPRECATION
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

// Clasele noastre personalizate
#include "Shader.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"
#include "SkyBox.hpp"

#include <iostream>
#include <vector>
#include <cstdlib> // Pentru rand()

// ------------------------------------------------------------------------------------------------
// --- SECȚIUNEA 2: VARIABILE GLOBALE ---
// ------------------------------------------------------------------------------------------------

// --- 2.1 Setări Fereastră & OpenGL ---
int glWindowWidth = 800;
int glWindowHeight = 600;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

// --- 2.2 Camera & Navigare (Cerința: Vizualizare & Mișcare) ---
gps::Camera myCamera(
    glm::vec3(76.87f, 20.34f, 469.94f),   // Poziția inițială
    glm::vec3(0.0f, 0.0f, 0.0f),          // Target
    glm::vec3(0.0f, 1.0f, 0.0f));         // UP vector
float cameraSpeed = 1.0f;                 // Viteza de deplasare
bool pressedKeys[1024];
float angleY = 0.0f;
bool firstMouse = true;
float lastX = 400, lastY = 300;
float yaw = -90.0f;
float pitch = 0.0f;

// --- 2.3 Matrici de Transformare (Model, View, Projection) ---
glm::mat4 model;
GLuint modelLoc;
glm::mat4 view;
GLuint viewLoc;
glm::mat4 projection;
GLuint projectionLoc;
glm::mat3 normalMatrix;
GLuint normalMatrixLoc;

// --- 2.4 Iluminare (Cerința: Surse de lumină - Direcțională, Punctiformă, Spot) ---
// A. Lumină Direcțională (Soarele)
glm::vec3 lightDir;
GLuint lightDirLoc;
glm::vec3 lightColor;
GLuint lightColorLoc;
glm::mat4 lightRotation;
GLfloat lightAngle;

// B. Lumină Punctiformă (Becul Roșu)
glm::vec3 pointLightPos = glm::vec3(2.0f, 2.0f, 2.0f);
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.0f, 0.0f);
GLuint pointLightPosLoc;
GLuint pointLightColorLoc;

// C. Lumină Spot (Lanterna)
bool startSpotLight = false;
GLint spotLightInitLoc;

// --- 2.5 Umbre (Cerința: Generarea Umbrelor) ---
const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
GLuint shadowMapFBO;
GLuint depthMapTexture;
gps::Shader depthMapShader;
bool showDepthMap = false; // Pentru debug (tasta M)

// --- 2.6 Obiecte 3D & Scene (Cerința: Modele 3D) ---
gps::Model3D myForestScene; // Scena principală
gps::Model3D lightCube;     // Cubul care arată unde e lumina
gps::Model3D screenQuad;    // Pentru afișarea debug a umbrelor

// --- 2.7 Shaders ---
gps::Shader myCustomShader;   // Shaderul principal (Phong + Shadows)
gps::Shader lightShader;      // Shader simplu pentru sursa de lumină
gps::Shader screenQuadShader; // Shader pentru debug umbre
gps::Shader skyboxShader;     // Shader pentru cer
gps::Shader rainShader;       // Shader pentru ploaie

// --- 2.8 Funcționalități Avansate / Fotorealism ---

// A. Skybox (Cerul)
gps::SkyBox mySkyBox;

// B. Ceață
bool startFog = false;
GLint fogInitLoc;

// C. Animație Automată (Turul Camerei)
bool startTour = false;
float tourAngle = 0.0f;

// D. Ploaie (Sistem de Particule)
struct RainDrop {
    glm::vec3 position;
    float speed;
};
std::vector<RainDrop> rainDrops;
const int NR_RAINDROPS = 50000;
GLuint rainVAO, rainVBO;
float rainBoxLength = 1300.0f;
float rainBoxWidth = 1300.0f;
float rainStartHeight = 160.0f;
bool startRain = false;

// ------------------------------------------------------------------------------------------------
// --- SECȚIUNEA 3: FUNCȚII AJUTĂTOARE & DEBUG ---
// ------------------------------------------------------------------------------------------------
GLenum glCheckError_(const char* file, int line) {
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
        case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
        case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
        case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
        case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
        case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// ------------------------------------------------------------------------------------------------
// --- SECȚIUNEA 4: INPUT & CONTROL (Mouse, Tastatură) ---
// ------------------------------------------------------------------------------------------------
void windowResizeCallback(GLFWwindow* window, int width, int height) {
    fprintf(stdout, "window resized to width: %d , and height: %d\n", width, height);
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);

    // --- Control Debugging ---
    if (key == GLFW_KEY_M && action == GLFW_PRESS) showDepthMap = !showDepthMap;

    // --- Moduri de Vizualizare (Wireframe, Points, Solid) ---
    if (key == GLFW_KEY_1 && action == GLFW_PRESS) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    if (key == GLFW_KEY_2 && action == GLFW_PRESS) glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
    if (key == GLFW_KEY_3 && action == GLFW_PRESS) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // --- Control Funcționalități Scenă ---
    if (key == GLFW_KEY_4 && action == GLFW_PRESS) startRain = !startRain;
    if (key == GLFW_KEY_5 && action == GLFW_PRESS) startFog = !startFog;
    if (key == GLFW_KEY_6 && action == GLFW_PRESS) startTour = !startTour;
    if (key == GLFW_KEY_F && action == GLFW_PRESS) startSpotLight = !startSpotLight; // Lanterna

    // --- Gestionare Taste Apăsate (pentru mișcare continuă) ---
    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS)
            pressedKeys[key] = true;
        else if (action == GLFW_RELEASE)
            pressedKeys[key] = false;
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    myCamera.rotate(pitch, yaw);
}

void processMovement() {
    // Control lumina (rotire soare)
    if (pressedKeys[GLFW_KEY_J]) lightAngle -= 1.0f;
    if (pressedKeys[GLFW_KEY_L]) lightAngle += 1.0f;

    // Mișcare cameră
    if (pressedKeys[GLFW_KEY_W]) myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
    if (pressedKeys[GLFW_KEY_S]) myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
    if (pressedKeys[GLFW_KEY_A]) myCamera.move(gps::MOVE_LEFT, cameraSpeed);
    if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
}

// ------------------------------------------------------------------------------------------------
// --- SECȚIUNEA 5: INIȚIALIZARE (Resurse, Shadere, FBO) ---
// ------------------------------------------------------------------------------------------------
bool initOpenGLWindow() {
    if (!glfwInit()) {
        fprintf(stderr, "ERROR: could not start GLFW3\n");
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    glWindow = glfwCreateWindow(glWindowWidth, glWindowHeight, "Forest Scene - Proiect OpenGL", NULL, NULL);
    if (!glWindow) {
        fprintf(stderr, "ERROR: could not open window with GLFW3\n");
        glfwTerminate();
        return false;
    }

    glfwSetWindowSizeCallback(glWindow, windowResizeCallback);
    glfwSetKeyCallback(glWindow, keyboardCallback);
    glfwSetCursorPosCallback(glWindow, mouseCallback);
    glfwSetInputMode(glWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glfwMakeContextCurrent(glWindow);
    glfwSwapInterval(1);

#if not defined (__APPLE__)
    glewExperimental = GL_TRUE;
    glewInit();
#endif

    const GLubyte* renderer = glGetString(GL_RENDERER);
    const GLubyte* version = glGetString(GL_VERSION);
    printf("Renderer: %s\n", renderer);
    printf("OpenGL version supported %s\n", version);

    glfwGetFramebufferSize(glWindow, &retina_width, &retina_height);

    return true;
}

void initOpenGLState() {
    glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
    glViewport(0, 0, retina_width, retina_height);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glEnable(GL_FRAMEBUFFER_SRGB);
}

void initObjects() {
    // Încărcăm modelele 3D
    myForestScene.LoadModel("objects/scena/scena_padure.obj");
    lightCube.LoadModel("objects/cube/cube.obj");
    screenQuad.LoadModel("objects/quad/quad.obj");
}

void initShaders() {
    myCustomShader.loadShader("shaders/shaderStart.vert", "shaders/shaderStart.frag");
    lightShader.loadShader("shaders/lightCube.vert", "shaders/lightCube.frag");
    screenQuadShader.loadShader("shaders/screenQuad.vert", "shaders/screenQuad.frag");
    depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
    skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
}

void initUniforms() {
    myCustomShader.useShaderProgram();

    // Matrici principale
    model = glm::mat4(1.0f);
    modelLoc = glGetUniformLocation(myCustomShader.shaderProgram, "model");
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

    view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myCustomShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    normalMatrixLoc = glGetUniformLocation(myCustomShader.shaderProgram, "normalMatrix");
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));

    projection = glm::perspective(glm::radians(45.0f), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);
    projectionLoc = glGetUniformLocation(myCustomShader.shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    // Uniforme pentru Funcționalități (Ceață, Lanternă)
    fogInitLoc = glGetUniformLocation(myCustomShader.shaderProgram, "fogInit");
    glUniform1i(fogInitLoc, startFog ? 1 : 0);

    spotLightInitLoc = glGetUniformLocation(myCustomShader.shaderProgram, "spotLightInit");
    glUniform1i(spotLightInitLoc, startSpotLight ? 1 : 0);

    // Lumina Direcțională
    lightDir = glm::vec3(120.53f, 160.35f, -500.16f);
    lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    lightDirLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightDir");
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

    lightColor = glm::vec3(1.0f, 1.0f, 1.0f);
    lightColorLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightColor");
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    // Lumina Punctiformă
    pointLightPosLoc = glGetUniformLocation(myCustomShader.shaderProgram, "pointLightPos");
    pointLightColorLoc = glGetUniformLocation(myCustomShader.shaderProgram, "pointLightColor");
    glUniform3fv(pointLightColorLoc, 1, glm::value_ptr(pointLightColor));

    lightShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
}

void initFBO() {
    // Configurăm Shadow Mapping (Framebuffer + Textură Adâncime)
    glGenFramebuffers(1, &shadowMapFBO);
    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void initSkybox() {
    std::vector<const GLchar*> faces;
    faces.push_back("objects/skybox/right.tga");
    faces.push_back("objects/skybox/left.tga");
    faces.push_back("objects/skybox/top.tga");
    faces.push_back("objects/skybox/bottom.tga");
    faces.push_back("objects/skybox/back.tga");
    faces.push_back("objects/skybox/front.tga");
    mySkyBox.Load(faces);
}

void initRain() {
    rainShader.loadShader("shaders/rain.vert", "shaders/rain.frag");
    for (int i = 0; i < NR_RAINDROPS; i++) {
        RainDrop drop;
        float x = ((float(rand()) / RAND_MAX) * rainBoxLength) - (rainBoxLength / 2.0f);
        float z = ((float(rand()) / RAND_MAX) * rainBoxWidth) - (rainBoxWidth / 2.0f);
        float y = ((float(rand()) / RAND_MAX) * 15.0f) + 5.0f;
        drop.position = glm::vec3(x, y, z);
        drop.speed = 0.3f + ((float(rand()) / RAND_MAX) * 0.2f);
        rainDrops.push_back(drop);
    }
    glGenVertexArrays(1, &rainVAO);
    glGenBuffers(1, &rainVBO);
    glBindVertexArray(rainVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
    glBufferData(GL_ARRAY_BUFFER, NR_RAINDROPS * 2 * sizeof(glm::vec3), NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glBindVertexArray(0);
}

// ------------------------------------------------------------------------------------------------
// --- SECȚIUNEA 6: LOGICĂ RANDARE (Shadows, Scene, Rain) ---
// ------------------------------------------------------------------------------------------------
glm::mat4 computeLightSpaceTrMatrix() {
    // Calculăm matricea pentru Shadow Mapping (proiecție ortografică din punctul de vedere al luminii)
    const float shadowBoxSize = 1500.0f;
    glm::mat4 lightProjection = glm::ortho(-shadowBoxSize, shadowBoxSize, -shadowBoxSize, shadowBoxSize, 1.0f, 1000.0f);
    glm::mat4 lightRotationMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::vec3 rotatedLightDir = glm::vec3(lightRotationMatrix * glm::vec4(lightDir, 0.0f));
    glm::vec3 lightDirNormalized = glm::normalize(rotatedLightDir);
    glm::vec3 lightPos = lightDirNormalized * 250.0f;
    glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    return lightProjection * lightView;
}

void renderRain() {
    rainShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    std::vector<glm::vec3> vertices;
    float windSpeed = 0.05f;

    for (int i = 0; i < rainDrops.size(); i++) {
        rainDrops[i].position.y -= rainDrops[i].speed;
        rainDrops[i].position.x += windSpeed;

        if (rainDrops[i].position.y < -5.0f) {
            rainDrops[i].position.y = rainStartHeight;
            rainDrops[i].position.x = ((float(rand()) / RAND_MAX) * rainBoxLength) - (rainBoxLength / 2.0f);
            rainDrops[i].position.z = ((float(rand()) / RAND_MAX) * rainBoxWidth) - (rainBoxWidth / 2.0f);
        }

        vertices.push_back(rainDrops[i].position);
        glm::vec3 rainDir = glm::normalize(glm::vec3(windSpeed, -rainDrops[i].speed, 0.0f));
        vertices.push_back(rainDrops[i].position - rainDir * 0.8f);
    }

    glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(glm::vec3), vertices.data());

    glBindVertexArray(rainVAO);
    glLineWidth(3.0f);
    glDrawArrays(GL_LINES, 0, vertices.size());
    glLineWidth(1.0f);
    glBindVertexArray(0);
}

void drawObjects(gps::Shader shader, bool depthPass) {
    shader.useShaderProgram();

    // Inițializare matrice model
    model = glm::mat4(1.0f);

    // Translație și Scalare scenă
    // AICI ERA EROAREA TA! Am corectat translate să primească 2 parametri.
    model = glm::translate(model, glm::vec3(0.0f, -1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(1.0f));

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

    if (!depthPass) {
        normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
    }

    myForestScene.Draw(shader);
}

void renderScene() {
    // --- STEP 0: Animație Automată (Tur Cinematic pe Margini) ---
    if (startTour) {
        // 1. Viteza: O facem mai mică, deoarece distanța e uriașă
        tourAngle += 0.1f;

        // 2. Dimensiunile Elipsei (Raze mari)
        // Am pus 400.0f ca să fim puțin în interiorul barierelor (-480 / 510)
        // Astfel nu intrăm prin copacii de la margine
        float radiusX = 400.0f;
        float radiusZ = 450.0f;

        // 3. Calculăm poziția pe cerc/elipsă
        float camX = sin(glm::radians(tourAngle)) * radiusX;
        float camZ = cos(glm::radians(tourAngle)) * radiusZ;

        // 4. Înălțimea
        // O ridicăm la 50-60m ca să vedem peste copaci/casă (ca o dronă)
        float camY = 60.0f;

        // 5. Ținta (Unde ne uităm)
        // Ne uităm spre centrul aproximativ al hărții (0, 20, 0)
        // Y=20 ca să nu ne uităm chiar în pământ, ci puțin ridicat
        glm::vec3 centerTarget = glm::vec3(0.0f, 20.0f, 0.0f);

        // 6. Setăm camera
        myCamera.setPosition(glm::vec3(camX, camY, camZ), centerTarget);
    }

    // -----------------------------------------
    // PASUL 1: SHADOW MAPPING (Depth Map)
    // -----------------------------------------
    depthMapShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(computeLightSpaceTrMatrix()));

    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);

    drawObjects(depthMapShader, true); // Desenăm scena doar pentru adâncime
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // -----------------------------------------
    // PASUL 2: FINAL RENDER (Lumină + Umbre)
    // -----------------------------------------
    if (showDepthMap) {
        // Debug: Arată doar textura de adâncime
        glViewport(0, 0, retina_width, retina_height);
        glClear(GL_COLOR_BUFFER_BIT);
        screenQuadShader.useShaderProgram();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, depthMapTexture);
        glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);
        glDisable(GL_DEPTH_TEST);
        screenQuad.Draw(screenQuadShader);
        glEnable(GL_DEPTH_TEST);
    }
    else {
        // Render normal
        if (startFog) glClearColor(0.5f, 0.5f, 0.5f, 1.0f); // Gri dacă e ceață
        else glClearColor(0.3f, 0.3f, 0.3f, 1.0f);

        glViewport(0, 0, retina_width, retina_height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        myCustomShader.useShaderProgram();

        // Actualizare Uniforme
        glUniform1i(fogInitLoc, startFog ? 1 : 0);
        glUniform1i(spotLightInitLoc, startSpotLight ? 1 : 0);

        view = myCamera.getViewMatrix();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

        // Update Lumină Direcțională
        lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
        glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

        // Update Lumină Punctiformă
        glm::vec4 lightPosEye = view * glm::vec4(pointLightPos, 1.0f);
        glUniform3fv(pointLightPosLoc, 1, glm::value_ptr(glm::vec3(lightPosEye)));

        // Bind Textura de Umbre
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, depthMapTexture);
        glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "shadowMap"), 3);

        glUniformMatrix4fv(glGetUniformLocation(myCustomShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(computeLightSpaceTrMatrix()));

        // Desenăm Obiectele
        drawObjects(myCustomShader, false);

        // Desenăm Ploaia
        if (startRain) renderRain();

        // Desenăm Cerul (Skybox) - ULTIMUL pentru eficiență
        mySkyBox.Draw(skyboxShader, view, projection);
    }
}

void cleanup() {
    glDeleteTextures(1, &depthMapTexture);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &shadowMapFBO);
    glfwDestroyWindow(glWindow);
    glfwTerminate();
}

// ------------------------------------------------------------------------------------------------
// --- SECȚIUNEA 7: MAIN LOOP ---
// ------------------------------------------------------------------------------------------------
int main(int argc, const char* argv[]) {

    if (!initOpenGLWindow()) {
        glfwTerminate();
        return 1;
    }

    initOpenGLState();
    initObjects();
    initShaders();
    initUniforms();
    initFBO(); // Framebuffer Objects pentru Umbre
    initRain();
    initSkybox();

    glCheckError();

    while (!glfwWindowShouldClose(glWindow)) {
        processMovement();
        renderScene();

        // DEBUG: Afișare coordonate cameră
        if (pressedKeys[GLFW_KEY_Z]) {
            glm::vec3 pos = myCamera.cameraPosition;
            printf("Pozitia mea: x=%.2f, y=%.2f, z=%.2f\n", pos.x, pos.y, pos.z);
        }

        glfwPollEvents();
        glfwSwapBuffers(glWindow);
    }

    cleanup();
    return 0;
}