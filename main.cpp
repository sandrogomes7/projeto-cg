#include <iostream>
#include <string>
#include <cmath>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "church_floorplan.h"

// ---------- Janela ----------
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;

// ---------- Câmera ----------
glm::vec3 cameraPos = glm::vec3(0.0f, 0.8f, -6.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, 1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

float deltaTime = 0.0f;
float lastFrame = 0.0f;

// mouse
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
float yaw = 90.0f;
float pitch = 0.0f;
bool firstMouse = true;

// control pause
bool paused = false;

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xposIn, double yposIn);
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods);
void processInput(GLFWwindow *window);
unsigned int compileShader(const char *src, GLenum type);
unsigned int createProgram(const char *vsSrc, const char *fsSrc);

// simple shaders (position + color, with MVP)
const char *vertexShaderSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 vColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    vColor = aColor;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char *fragmentShaderSrc = R"(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(vColor, 1.0f);
}
)";

// Novo shader para desenhar a forma da igreja com uma cor sólida
const char *vertexShaderSolidSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char *fragmentShaderSolidSrc = R"(
#version 330 core
uniform vec3 solidColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(solidColor, 1.0f);
}
)";

const char *vertexShader2DSrc = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

const char *fragmentShader2DSrc = R"(
#version 330 core
out vec4 FragColor;
void main() {
    FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f); // Mira branca
}
)";

// Função utilitária para criar VAO/VBO 2D
void createVAO2D(float *vertices, size_t vertSize, unsigned int &VAO, unsigned int &VBO)
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertSize, vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glBindVertexArray(0);
}

// Função utilitária para criar VAO/VBO 3D com cor
void createVAO3D(float *vertices, size_t vertSize, unsigned int &VAO, unsigned int &VBO)
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertSize, vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
    glBindVertexArray(0);
}

int main()
{
    // GLFW init
    if (!glfwInit())
    {
        std::cerr << "Falha ao inicializar GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Projeto OpenGL", NULL, NULL);
    if (!window)
    {
        std::cerr << "Falha ao criar janela GLFW\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    // Inicializa GLEW (depois do contexto)
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cerr << "Falha ao inicializar GLEW\n";
        return -1;
    }

    // callbacks
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    // capture cursor initially
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // OpenGL options
    glEnable(GL_DEPTH_TEST);

    // build shader program
    unsigned int shaderProgram = createProgram(vertexShaderSrc, fragmentShaderSrc);
    unsigned int solidProgram = createProgram(vertexShaderSolidSrc, fragmentShaderSolidSrc);
    unsigned int crosshairProgram = createProgram(vertexShader2DSrc, fragmentShader2DSrc);
    unsigned int roofVAO, roofVBO;

    // --- Ground (plane) ---
    float planeSize = 50.0f;
    float planeVertices[] = {
        // positions                  // colors (light greenish)
        -planeSize, 0.0f, -planeSize, 0.6f, 0.8f, 0.6f,
        planeSize, 0.0f, -planeSize, 0.6f, 0.8f, 0.6f,
        planeSize, 0.0f, planeSize, 0.6f, 0.8f, 0.6f,

        -planeSize, 0.0f, -planeSize, 0.6f, 0.8f, 0.6f,
        planeSize, 0.0f, planeSize, 0.6f, 0.8f, 0.6f,
        -planeSize, 0.0f, planeSize, 0.6f, 0.8f, 0.6f};
    unsigned int planeVAO, planeVBO;
    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);
    glBindVertexArray(planeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(planeVertices), planeVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
    glBindVertexArray(0);

    // --- Cube (reference object) ---
    float cubeVertices[] = {
        // pos              // color
        -0.5f, -0.5f, -0.5f, 0.8f, 0.3f, 0.3f, 0.5f, -0.5f, -0.5f, 0.8f, 0.3f, 0.3f, 0.5f, 0.5f, -0.5f, 0.8f, 0.3f, 0.3f, 0.5f, 0.5f, -0.5f, 0.8f, 0.3f, 0.3f, -0.5f, 0.5f, -0.5f, 0.8f, 0.3f, 0.3f, -0.5f, -0.5f, -0.5f, 0.8f, 0.3f, 0.3f,

        -0.5f, -0.5f, 0.5f, 0.3f, 0.3f, 0.8f, 0.5f, -0.5f, 0.5f, 0.3f, 0.3f, 0.8f, 0.5f, 0.5f, 0.5f, 0.3f, 0.3f, 0.8f, 0.5f, 0.5f, 0.5f, 0.3f, 0.3f, 0.8f, -0.5f, 0.5f, 0.5f, 0.3f, 0.3f, 0.8f, -0.5f, -0.5f, 0.5f, 0.3f, 0.3f, 0.8f,

        -0.5f, 0.5f, 0.5f, 0.3f, 0.8f, 0.3f, -0.5f, 0.5f, -0.5f, 0.3f, 0.8f, 0.3f, -0.5f, -0.5f, -0.5f, 0.3f, 0.8f, 0.3f, -0.5f, -0.5f, -0.5f, 0.3f, 0.8f, 0.3f, -0.5f, -0.5f, 0.5f, 0.3f, 0.8f, 0.3f, -0.5f, 0.5f, 0.5f, 0.3f, 0.8f, 0.3f,

        0.5f, 0.5f, 0.5f, 0.8f, 0.8f, 0.3f, 0.5f, 0.5f, -0.5f, 0.8f, 0.8f, 0.3f, 0.5f, -0.5f, -0.5f, 0.8f, 0.8f, 0.3f, 0.5f, -0.5f, -0.5f, 0.8f, 0.8f, 0.3f, 0.5f, -0.5f, 0.5f, 0.8f, 0.8f, 0.3f, 0.5f, 0.5f, 0.5f, 0.8f, 0.8f, 0.3f,

        -0.5f, -0.5f, -0.5f, 0.4f, 0.4f, 0.4f, 0.5f, -0.5f, -0.5f, 0.4f, 0.4f, 0.4f, 0.5f, -0.5f, 0.5f, 0.4f, 0.4f, 0.4f, 0.5f, -0.5f, 0.5f, 0.4f, 0.4f, 0.4f, -0.5f, -0.5f, 0.5f, 0.4f, 0.4f, 0.4f, -0.5f, -0.5f, -0.5f, 0.4f, 0.4f, 0.4f,

        -0.5f, 0.5f, -0.5f, 0.9f, 0.6f, 0.2f, 0.5f, 0.5f, -0.5f, 0.9f, 0.6f, 0.2f, 0.5f, 0.5f, 0.5f, 0.9f, 0.6f, 0.2f, 0.5f, 0.5f, 0.5f, 0.9f, 0.6f, 0.2f, -0.5f, 0.5f, 0.5f, 0.9f, 0.6f, 0.2f, -0.5f, 0.5f, -0.5f, 0.9f, 0.6f, 0.2f};
    unsigned int cubeVAO, cubeVBO;
    createVAO3D(cubeVertices, sizeof(cubeVertices), cubeVAO, cubeVBO);

    // --- Mira (Crosshair) ---
    float crosshairVertices[] = {
        // Posição no plano 2D (-1 a 1)
        -0.025f, 0.0f,
        0.025f, 0.0f,
        0.0f, -0.025f,
        0.0f, 0.025f};

    unsigned int crosshairVAO, crosshairVBO;
    createVAO2D(crosshairVertices, sizeof(crosshairVertices), crosshairVAO, crosshairVBO);

    // --- Botão de Retorno (quadrado) ---
    float buttonVertices[] = {
        // Coordenadas do botão (ajuste para a posição e tamanho que desejar)
        // Posicionamento no centro da tela, com largura e altura
        // x       y
        -0.25f, -0.10f, // inferior esquerdo
        0.25f, -0.10f,  // inferior direito
        0.25f, 0.10f,   // superior direito
        -0.25f, 0.10f   // superior esquerdo
    };
    unsigned int buttonVAO, buttonVBO;
    createVAO2D(buttonVertices, sizeof(buttonVertices), buttonVAO, buttonVBO);

    // --- Geometria da Igreja (Chão) ---
    // Certo: A função createChurchFloor não aceita argumentos.
    std::vector<glm::vec3> churchFloorVertices = createChurchFloor();
    unsigned int churchVAO, churchVBO;
    glGenVertexArrays(1, &churchVAO);
    glGenBuffers(1, &churchVBO);
    glBindVertexArray(churchVAO);
    glBindBuffer(GL_ARRAY_BUFFER, churchVBO);
    glBufferData(GL_ARRAY_BUFFER, churchFloorVertices.size() * sizeof(glm::vec3), churchFloorVertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
    glBindVertexArray(0);

    // --- Paredes com porta ---
    float wallHeight = 3.0f;  // altura da parede
    float doorWidth = 2.0f;   // largura do vão da porta (ajuste)
    float doorHeight = 2.2f;  // altura do vão da porta (ajuste)
    float doorCenterX = 0.0f; // centro da porta na X (0 = centro)

    // Certo: a função correta para paredes com porta é `createChurchWallsWithDoor`.
    std::vector<glm::vec3> churchWallVertices = createChurchWallsWithDoor(wallHeight, doorWidth, doorHeight, doorCenterX);
    unsigned int wallVAO, wallVBO;
    glGenVertexArrays(1, &wallVAO);
    glGenBuffers(1, &wallVBO);
    glBindVertexArray(wallVAO);
    glBindBuffer(GL_ARRAY_BUFFER, wallVBO);
    glBufferData(GL_ARRAY_BUFFER, churchWallVertices.size() * sizeof(glm::vec3), churchWallVertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
    glBindVertexArray(0);

    // --- Telhado ---
    // --- Telhado (Teto) ---
    // A melhor abordagem é usar o mesmo polígono do chão, mas elevado.
    // --- Telhado ---
 
    std::vector<glm::vec3> churchRoofVertices = createChurchRoof(wallHeight);

    glGenVertexArrays(1, &roofVAO);
    glGenBuffers(1, &roofVBO);
    glBindVertexArray(roofVAO);
    glBindBuffer(GL_ARRAY_BUFFER, roofVBO);
    glBufferData(GL_ARRAY_BUFFER, churchRoofVertices.size() * sizeof(glm::vec3), churchRoofVertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
    glBindVertexArray(0);

    // render loop
    while (!glfwWindowShouldClose(window))
    {
        // time
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        processInput(window);

        // render
        glClearColor(0.52f, 0.7f, 0.92f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // view / projection
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glm::mat4 projection = glm::perspective(glm::radians(60.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 200.0f);

        // --- Desenhar o chão (plane) ---
        glUseProgram(shaderProgram);
        unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
        unsigned int viewLoc = glGetUniformLocation(shaderProgram, "view");
        unsigned int projLoc = glGetUniformLocation(shaderProgram, "projection");
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

        glm::mat4 model = glm::mat4(1.0f);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glBindVertexArray(planeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        // --- Desenhar a planta da igreja ---
        glUseProgram(solidProgram);
        modelLoc = glGetUniformLocation(solidProgram, "model");
        viewLoc = glGetUniformLocation(solidProgram, "view");
        projLoc = glGetUniformLocation(solidProgram, "projection");
        unsigned int solidColorLoc = glGetUniformLocation(solidProgram, "solidColor");

        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

        glm::mat4 modelChurch = glm::mat4(1.0f);
        modelChurch = glm::translate(modelChurch, glm::vec3(0.0f, 0.01f, 4.0f));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelChurch));
        glUniform3f(solidColorLoc, 0.8f, 0.8f, 0.8f); // Cor cinza para o chão da igreja

        glBindVertexArray(churchVAO);
        glDrawArrays(GL_TRIANGLES, 0, churchFloorVertices.size());
        glBindVertexArray(0);

        // --- Desenhar as paredes da igreja ---
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelChurch)); // Usa a mesma transformação do chão
        glUniform3f(solidColorLoc, 0.9f, 0.85f, 0.8f);                          // Cor das paredes (quase branca)

        glBindVertexArray(wallVAO);
        glDrawArrays(GL_TRIANGLES, 0, churchWallVertices.size());
        glBindVertexArray(0);

        // --- Desenhar cubos de referência (REMOVIDOS ou AFASTADOS) ---
        glUseProgram(shaderProgram);
        modelLoc = glGetUniformLocation(shaderProgram, "model");

        glBindVertexArray(cubeVAO);
        glm::vec3 cubePositions[] = {
            glm::vec3(100.0f, 0.5f, 100.0f), // Mova para muito longe
            glm::vec3(102.0f, 0.5f, 98.0f),  // Mova para muito longe
            glm::vec3(98.0f, 0.5f, 98.5f)};  // Mova para muito longe
        for (unsigned int i = 0; i < 3; ++i)
        {
            model = glm::mat4(1.0f);
            model = glm::translate(model, cubePositions[i]);
            model = glm::scale(model, glm::vec3(1.0f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
        glBindVertexArray(0);

        // --- COMEÇO DO DESENHO 2D (MIRA) ---
        glDisable(GL_DEPTH_TEST);
        glUseProgram(crosshairProgram);
        glBindVertexArray(crosshairVAO);
        glDrawArrays(GL_LINES, 0, 4);
        glBindVertexArray(0);
        glEnable(GL_DEPTH_TEST);

        // --- DESENHO DA PAUSA ---
        if (paused)
        {
            glDisable(GL_DEPTH_TEST);
            glUseProgram(crosshairProgram);
            glBindVertexArray(buttonVAO);
            glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
            glEnable(GL_DEPTH_TEST);
        }

        // --- Desenhar o telhado da igreja ---
       // --- Desenhar o telhado da igreja ---
    glm::mat4 modelRoof = glm::mat4(1.0f);
    
    // Desloca o telhado para o lado para que você possa vê-lo separadamente
    modelRoof = glm::translate(modelRoof, glm::vec3(10.0f, 0.01f, 4.0f)); 
    
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelRoof));
    glUniform3f(solidColorLoc, 0.5f, 0.2f, 0.1f);

    glBindVertexArray(roofVAO);
    glDrawArrays(GL_TRIANGLES, 0, churchRoofVertices.size());
    glBindVertexArray(0);

        // Troca os buffers e processa eventos
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // cleanup
    glDeleteVertexArrays(1, &planeVAO);
    glDeleteBuffers(1, &planeVBO);
    glDeleteVertexArrays(1, &cubeVAO);
    glDeleteBuffers(1, &cubeVBO);
    glDeleteVertexArrays(1, &churchVAO);
    glDeleteBuffers(1, &churchVBO);
    glDeleteProgram(shaderProgram);
    glDeleteProgram(solidProgram);
    glDeleteProgram(crosshairProgram);
    glDeleteVertexArrays(1, &roofVAO);
    glDeleteBuffers(1, &roofVBO);

    glfwTerminate();
    return 0;
}

// ---------- Funções auxiliares ----------
void framebuffer_size_callback(GLFWwindow * /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
    if (paused && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        float x = (2.0f * xpos) / SCR_WIDTH - 1.0f;
        float y = 1.0f - (2.0f * ypos) / SCR_HEIGHT;

        // Coordenadas do botão
        float buttonLeft = -0.25f;
        float buttonRight = 0.25f;
        float buttonTop = 0.10f;
        float buttonBottom = -0.10f;

        if (x >= buttonLeft && x <= buttonRight && y >= buttonBottom && y <= buttonTop)
        {
            paused = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            firstMouse = true;
        }
    }
}

void mouse_callback(GLFWwindow * /*window*/, double xposIn, double yposIn)
{
    if (paused)
        return;
    float xpos = (float)xposIn;
    float ypos = (float)yposIn;

    if (firstMouse)
    {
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

    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

void processInput(GLFWwindow *window)
{
    static bool pWasPressed = false;
    int pState = glfwGetKey(window, GLFW_KEY_P);
    if (pState == GLFW_PRESS && !pWasPressed)
    {
        paused = !paused;
        if (paused)
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        else
        {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            firstMouse = true;
        }
    }
    pWasPressed = (pState == GLFW_PRESS);

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (paused)
        return;

    float cameraSpeed = 5.0f * deltaTime;
    glm::vec3 horizontalFront = glm::normalize(glm::vec3(cameraFront.x, 0.0f, cameraFront.z));

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * horizontalFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * horizontalFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(horizontalFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(horizontalFront, cameraUp)) * cameraSpeed;

    cameraPos.y = 0.8f;
}

unsigned int compileShader(const char *src, GLenum type)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Erro compilando shader: " << infoLog << std::endl;
    }
    return shader;
}

unsigned int createProgram(const char *vsSrc, const char *fsSrc)
{
    unsigned int vs = compileShader(vsSrc, GL_VERTEX_SHADER);
    unsigned int fs = compileShader(fsSrc, GL_FRAGMENT_SHADER);
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    int success;
    glGetProgramiv(prog, GL_LINK_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetProgramInfoLog(prog, 512, nullptr, infoLog);
        std::cerr << "Erro linkando programa: " << infoLog << std::endl;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}