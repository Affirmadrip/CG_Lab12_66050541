#undef GLFW_DLL
#include <iostream>
#include <vector>
#include <cmath>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Libs/Shader.h"
#include "Libs/Window.h"
#include "Libs/Mesh.h"
#include "Libs/stb_image.h"

const GLint WIDTH = 800, HEIGHT = 600;

Window mainWindow;
std::vector<Mesh*> meshList;
std::vector<Shader> shaderList;

static const char* vShader = "Shaders/shader.vert";
static const char* fShader = "Shaders/shader.frag";

float deltaTime = 0.0f, lastFrame = 0.0f;
float fov = 45.0f;

glm::vec3 camPos   = glm::vec3(1.0f, 0.5f,  2.0f);
glm::vec3 camFront = glm::vec3(0.0f, -0.3f, -1.0f);
glm::vec3 camUp    = glm::vec3(0.0f, 1.0f,  0.0f);

// Lighting
glm::vec3 lightColour = glm::vec3(1.0f, 1.0f, 1.0f);   
glm::vec3 lightPos    = glm::vec3(5.0f, 5.0f, 0.0f);  

float yaw = -90.0f;
float pitch = 0.0f;

bool firstMouse = true;
double lastX = WIDTH / 2.0, lastY = HEIGHT / 2.0;

unsigned int gTexture = 0;

void processInput(GLFWwindow* window) {
    float speed = 3.0f * deltaTime;
    glm::vec3 forward = glm::normalize(glm::vec3(camFront.x, 0.0f, camFront.z));
    glm::vec3 right   = glm::normalize(glm::cross(forward, camUp));

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camPos += forward * speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camPos -= forward * speed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camPos -= right   * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camPos += right   * speed;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)      camPos += camUp * speed;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camPos -= camUp * speed;
}

void mouse_callback(GLFWwindow* /*win*/, double xpos, double ypos) {
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoffset = float(xpos - lastX);
    float yoffset = float(lastY - ypos);
    lastX = xpos; lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw   += xoffset;
    pitch += yoffset;
    if (pitch > 89.0f)  pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    glm::vec3 dir;
    dir.x = cosf(glm::radians(yaw)) * cosf(glm::radians(pitch));
    dir.y = sinf(glm::radians(pitch));
    dir.z = sinf(glm::radians(yaw)) * cosf(glm::radians(pitch));
    camFront = glm::normalize(dir);
}

void scroll_callback(GLFWwindow* /*win*/, double /*xoff*/, double yoff) {
    fov -= (float)yoff;
    if (fov < 1.0f)  fov = 1.0f;
    if (fov > 45.0f) fov = 45.0f;
}

static GLuint LoadTexture(const char* filePath) {
    int texW, texH, texC;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* pixels = stbi_load(filePath, &texW, &texH, &texC, 0);
    if (!pixels) {
        std::cerr << "Failed to load texture: " << filePath << "\n";
        return 0;
    }

    GLenum format = (texC == 1) ? GL_RED : (texC == 3) ? GL_RGB : GL_RGBA;

    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, texW, texH, 0, format, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texId;
}

void CreateObjects() {
    for (int i = 0; i < 10; ++i) {
        Mesh* suz = new Mesh();
        if (!suz->CreateMeshFromOBJ("Models/suzanne.obj")) {
            std::cerr << "Failed to load Models/suzanne.obj\n";
            delete suz;
            continue;
        }
        meshList.push_back(suz);
    }
}

void CreateShaders() {
    Shader* shader1 = new Shader();
    shader1->CreateFromFiles(vShader, fShader);
    shaderList.push_back(*shader1);
}

int main() {
    mainWindow = Window(WIDTH, HEIGHT, 3, 3);
    mainWindow.initialise();

    glfwSetInputMode(mainWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(mainWindow.getWindow(), mouse_callback);
    glfwSetScrollCallback(mainWindow.getWindow(), scroll_callback);

    CreateObjects();
    CreateShaders();

    gTexture = LoadTexture("Textures/uvmap.png");

    shaderList[0].UseShader();
    GLint uniformModel        = shaderList[0].GetUniformLocation("model");
    GLint uniformView         = shaderList[0].GetUniformLocation("view");
    GLint uniformProjection   = shaderList[0].GetUniformLocation("projection");
    GLint uniformLightColour  = shaderList[0].GetUniformLocation("lightColour");
    GLint uniformLightPos     = shaderList[0].GetUniformLocation("lightPos");
    GLint uniformViewPos      = shaderList[0].GetUniformLocation("viewPos");
    GLint uniformTex          = shaderList[0].GetUniformLocation("texture1");
    glUniform1i(uniformTex, 0);

    glm::vec3 objectPositions[10] = {
        { 0.0f,  0.0f,  -2.5f}, { 2.0f,  5.0f, -15.0f}, {-1.5f,  2.2f,  -2.5f},
        {-3.8f, -2.0f, -12.3f}, { 2.4f, -0.4f,  -3.5f}, {-1.7f,  3.0f,  -7.5f},
        { 1.3f, -2.0f,  -2.5f}, { 1.5f,  2.0f,  -2.5f}, { 1.5f,  0.2f,  -1.5f},
        {-1.3f,  1.0f,  -1.5f}
    };

    glEnable(GL_DEPTH_TEST);

    while (!mainWindow.getShouldClose()) {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glfwPollEvents();
        processInput(mainWindow.getWindow());

        glClearColor(0.07f, 0.07f, 0.09f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shaderList[0].UseShader();

        glm::mat4 projection = glm::perspective(glm::radians(fov),
            (GLfloat)mainWindow.getBufferWidth() / (GLfloat)mainWindow.getBufferHeight(),
            0.1f, 100.0f);
        glUniformMatrix4fv(uniformProjection, 1, GL_FALSE, glm::value_ptr(projection));

        glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
        glUniformMatrix4fv(uniformView, 1, GL_FALSE, glm::value_ptr(view));

        glUniform3fv(uniformLightColour, 1, glm::value_ptr(lightColour));
        glUniform3fv(uniformLightPos,    1, glm::value_ptr(lightPos));
        glUniform3fv(uniformViewPos,     1, glm::value_ptr(camPos));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, gTexture);

        for (int i = 0; i < (int)meshList.size(); ++i) {
            glm::mat4 model(1.0f);
            model = glm::translate(model, objectPositions[i]);
            model = glm::rotate(model, glm::radians(20.0f * i), glm::vec3(1.0f, 0.3f, 0.5f));
            model = glm::scale(model, glm::vec3(0.9f));
            glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));

            meshList[i]->RenderMesh();
        }

        glUseProgram(0);
        mainWindow.swapBuffers();
    }

    for (auto* m : meshList) { delete m; }
    return 0;
}
