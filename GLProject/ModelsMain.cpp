#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <iostream>
#include <cmath>


#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const unsigned int SCR_WIDTH = 1200;
const unsigned int SCR_HEIGHT = 800;

glm::vec3 cameraPos = glm::vec3(0.0f, 20.0f, 35.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, 0.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

float deltaTime = 0.0f;
float lastFrame = 0.0f;

float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
float yaw = -90.0f;
float pitch = -15.0f;
float fov = 45.0f;
bool firstMouse = true;

float earthAngle = 0.0f;
float moonAngle = 0.0f;
float earthRotation = 0.0f;
float speedMultiplier = 1.0f;
bool isPaused = false;
bool waitForSolarEclipse = false;
bool waitForLunarEclipse = false;

// Orbit drawing variables
unsigned int earthOrbitVAO = 0;
unsigned int moonOrbitVAO = 0;
int earthOrbitPoints = 0;
int moonOrbitPoints = 0;
int fixedColorLoc = 0;
int isOrbitLoc = 0;
int brightnessLoc = 0;


float earthBrightness = 1.0f;
float moonBrightness = 1.0f;


const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aNormal;\n"
"layout (location = 2) in vec2 aTexCoords;\n"
"out vec3 FragPos;\n"
"out vec3 Normal;\n"
"out vec2 TexCoords;\n"
"uniform mat4 model;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"   FragPos = vec3(model * vec4(aPos, 1.0));\n"
"   Normal = mat3(transpose(inverse(model))) * aNormal;\n"
"   TexCoords = aTexCoords;\n"
"   gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
"}\0";

const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec3 Normal;\n"
"in vec3 FragPos;\n"
"in vec2 TexCoords;\n"
"uniform sampler2D textureSampler;\n"
"uniform vec3 lightPos;\n"
"uniform bool useLighting;\n"
"uniform vec4 fixedColor;\n"
"uniform bool isOrbit;\n"
"uniform float brightness;\n"
"void main()\n"
"{\n"
"   if (isOrbit) {\n"
"       FragColor = fixedColor;\n"
"       return;\n"
"   }\n"
"   vec4 texColor = texture(textureSampler, TexCoords);\n"
"   if(!useLighting) {\n"
"       vec3 col = texColor.rgb * brightness;\n"
"       FragColor = vec4(col, texColor.a);\n"
"   } else {\n"
"       vec3 lightColor = vec3(1.0, 0.95, 0.8);\n"
"       float ambientStrength = 0.1;\n"
"       vec3 ambient = ambientStrength * lightColor;\n"
"       vec3 norm = normalize(Normal);\n"
"       vec3 lightDir = normalize(lightPos - FragPos);\n"
"       float diff = max(dot(norm, lightDir), 0.0);\n"
"       vec3 diffuse = diff * lightColor;\n"
"       vec3 result = (ambient + diffuse) * vec3(texColor);\n"
"       result *= brightness;\n"
"       FragColor = vec4(result, texColor.a);\n"
"   }\n"
"}\n\0";



void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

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

    const float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float cameraSpeed = 15.0f * deltaTime;


    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS) {
        waitForSolarEclipse = true; waitForLunarEclipse = false; isPaused = false;
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS) {
        waitForLunarEclipse = true; waitForSolarEclipse = false; isPaused = false;
    }
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) {
        isPaused = false; waitForSolarEclipse = false; waitForLunarEclipse = false; speedMultiplier = 1.0f;
    }
}

// --- UTILITIES ---

unsigned int loadTexture(const char* path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }
    return textureID;
}

unsigned int sphereVAO = 0;
int indexCount = 0;

void renderSphere() {
    if (sphereVAO == 0) {
        glGenVertexArrays(1, &sphereVAO);

        unsigned int vbo, ebo;
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        std::vector<glm::vec3> positions;
        std::vector<glm::vec3> normals;
        std::vector<glm::vec2> uv;
        std::vector<unsigned int> indices;

        const unsigned int X_SEGMENTS = 64;
        const unsigned int Y_SEGMENTS = 64;
        const float PI = 3.14159265359f;

        for (unsigned int x = 0; x <= X_SEGMENTS; ++x) {
            for (unsigned int y = 0; y <= Y_SEGMENTS; ++y) {
                float xSegment = (float)x / (float)X_SEGMENTS;
                float ySegment = (float)y / (float)Y_SEGMENTS;
                float xPos = std::cos(xSegment * 2.0f * PI) * std::sin(ySegment * PI);
                float yPos = std::cos(ySegment * PI);
                float zPos = std::sin(xSegment * 2.0f * PI) * std::sin(ySegment * PI);

                positions.push_back(glm::vec3(xPos, yPos, zPos));
                normals.push_back(glm::vec3(xPos, yPos, zPos));
                uv.push_back(glm::vec2(xSegment, ySegment));
            }
        }

        bool oddRow = false;
        for (unsigned int y = 0; y < Y_SEGMENTS; ++y) {
            if (!oddRow) {
                for (unsigned int x = 0; x <= X_SEGMENTS; ++x) {
                    indices.push_back(y * (X_SEGMENTS + 1) + x);
                    indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
                }
            }
            else {
                for (int x = static_cast<int>(X_SEGMENTS); x >= 0; --x) {
                    indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
                    indices.push_back(y * (X_SEGMENTS + 1) + x);
                }
            }
            oddRow = !oddRow;
        }

        indexCount = static_cast<int>(indices.size());


        std::vector<float> data;
        for (size_t i = 0; i < positions.size(); ++i) {
            data.push_back(positions[i].x);
            data.push_back(positions[i].y);
            data.push_back(positions[i].z);
            data.push_back(normals[i].x);
            data.push_back(normals[i].y);
            data.push_back(normals[i].z);
            data.push_back(uv[i].x);
            data.push_back(uv[i].y);
        }

        glBindVertexArray(sphereVAO);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)data.size() * sizeof(float), &data[0], GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

        float stride = (3 + 3 + 2) * sizeof(float);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(stride), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(stride), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(stride), (void*)(6 * sizeof(float)));
    }

    glBindVertexArray(sphereVAO);
    glDrawElements(GL_TRIANGLE_STRIP, indexCount, GL_UNSIGNED_INT, 0);
}

void checkAlignment() {
    float e = std::fmod(earthAngle, 360.0f);
    float m = std::fmod(moonAngle, 360.0f);
    if (e < 0) e += 360.0f;
    if (m < 0) m += 360.0f;

    float tolerance = 2.0f;


    earthBrightness = 1.0f;
    moonBrightness = 1.0f;


    if (std::fabs(e - m) < tolerance || std::fabs(e - m) > 360.0f - tolerance) {
        moonBrightness = 0.2f;
    }


    float ang = std::fmod(std::fabs(m - e), 360.0f);
    if (std::fabs(ang - 180.0f) < tolerance) {
        earthBrightness = 0.2f;
    }


    if (waitForSolarEclipse) {
        if (std::fabs(e - m) < tolerance || std::fabs(e - m) > 360.0f - tolerance) {
            isPaused = true; waitForSolarEclipse = false; speedMultiplier = 1.0f;
        }
        else speedMultiplier = 5.0f;
    }

    if (waitForLunarEclipse) {
        float ang2 = std::fmod(m - e, 360.0f);
        if (ang2 < 0) ang2 += 360.0f;
        float sep = std::fabs(ang2);
        if (std::fabs(sep - 180.0f) < tolerance) {
            isPaused = true; waitForLunarEclipse = false; speedMultiplier = 1.0f;
        }
        else speedMultiplier = 5.0f;
    }
}

void setupOrbits() {
    const int segments = 100;
    const float PI = 3.14159265359f;


    float a = 12.0f;
    float b = 9.0f;
    std::vector<float> earthVertices;
    for (int i = 0; i <= segments; ++i) {
        float angle = (float)i / (float)segments * 360.0f;
        earthVertices.push_back(a * cos(glm::radians(angle)));
        earthVertices.push_back(0.0f);
        earthVertices.push_back(b * sin(glm::radians(angle)));
    }
    earthOrbitPoints = segments + 1;

    unsigned int VBO;
    glGenVertexArrays(1, &earthOrbitVAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(earthOrbitVAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)earthVertices.size() * sizeof(float), &earthVertices[0], GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);


    float r = 2.5f;
    std::vector<float> moonVertices;
    for (int i = 0; i <= segments; ++i) {
        float angle = (float)i / (float)segments * 360.0f;
        moonVertices.push_back(r * cos(glm::radians(angle)));
        moonVertices.push_back(0.0f);
        moonVertices.push_back(r * sin(glm::radians(angle)));
    }
    moonOrbitPoints = segments + 1;


    unsigned int moonVBO;
    glGenVertexArrays(1, &moonOrbitVAO);
    glGenBuffers(1, &moonVBO);
    glBindVertexArray(moonOrbitVAO);
    glBindBuffer(GL_ARRAY_BUFFER, moonVBO);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)moonVertices.size() * sizeof(float), &moonVertices[0], GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);

    glBindVertexArray(0);
}


void checkCompileErrors(unsigned int shader, std::string type) {
    int success;
    char infoLog[1024];
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
    else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Solar System HW2 - Texture & Free Cam & Orbits", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    checkCompileErrors(vertexShader, "VERTEX");

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    checkCompileErrors(fragmentShader, "FRAGMENT");

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    checkCompileErrors(shaderProgram, "PROGRAM");

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    fixedColorLoc = glGetUniformLocation(shaderProgram, "fixedColor");
    isOrbitLoc = glGetUniformLocation(shaderProgram, "isOrbit");
    brightnessLoc = glGetUniformLocation(shaderProgram, "brightness");

    setupOrbits();


    unsigned int sunTexture = loadTexture("./textures/sun.jpg");
    unsigned int earthTexture = loadTexture("./textures/earth.jpg");
    unsigned int moonTexture = loadTexture("./textures/moon.jpg");

    glUseProgram(shaderProgram);
    glUniform1i(glGetUniformLocation(shaderProgram, "textureSampler"), 0);
    glUniform1f(brightnessLoc, 1.0f);

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        if (!isPaused) {
            earthAngle += 20.0f * deltaTime * speedMultiplier;
            moonAngle += 40.0f * deltaTime * speedMultiplier;
            earthRotation += 50.0f * deltaTime * speedMultiplier;
            checkAlignment();
        }
        else {

            checkAlignment();
        }


        glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3f(glGetUniformLocation(shaderProgram, "lightPos"), 0.0f, 0.0f, 0.0f);


        float a = 12.0f; float b = 9.0f;
        float earthX = a * cos(glm::radians(earthAngle));
        float earthZ = b * sin(glm::radians(earthAngle));
        glm::vec3 earthPosV = glm::vec3(earthX, 0.0f, earthZ);

        glUniform1i(isOrbitLoc, true);
        glUniform1i(glGetUniformLocation(shaderProgram, "useLighting"), false);
        glLineWidth(2.0f);

        glm::mat4 orbitModel = glm::mat4(1.0f);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(orbitModel));
        glUniform4f(fixedColorLoc, 0.2f, 0.2f, 0.8f, 1.0f);
        glBindVertexArray(earthOrbitVAO);
        glDrawArrays(GL_LINE_LOOP, 0, earthOrbitPoints);

        glm::mat4 earthTranslation = glm::mat4(1.0f);
        earthTranslation = glm::translate(earthTranslation, earthPosV);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(earthTranslation));
        glUniform4f(fixedColorLoc, 0.5f, 0.5f, 0.5f, 1.0f);
        glBindVertexArray(moonOrbitVAO);
        glDrawArrays(GL_LINE_LOOP, 0, moonOrbitPoints);

        glUniform1i(isOrbitLoc, false);




        glm::mat4 model = glm::mat4(1.0f);
        model = glm::scale(model, glm::vec3(3.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(glGetUniformLocation(shaderProgram, "useLighting"), false);

        glUniform1f(brightnessLoc, 1.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sunTexture);
        renderSphere();


        model = glm::mat4(1.0f);
        model = glm::translate(model, earthPosV);
        model = glm::rotate(model, glm::radians(earthRotation), glm::vec3(0.0f, 1.0f, 0.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(glGetUniformLocation(shaderProgram, "useLighting"), true);

        glUniform1f(brightnessLoc, earthBrightness);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, earthTexture);
        renderSphere();


        model = glm::mat4(1.0f);
        model = glm::translate(model, earthPosV);
        float moonDist = 2.5f;
        model = glm::translate(model, glm::vec3(moonDist * cos(glm::radians(moonAngle)), 0.0f, moonDist * sin(glm::radians(moonAngle))));
        model = glm::scale(model, glm::vec3(0.4f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(glGetUniformLocation(shaderProgram, "useLighting"), true);

        glUniform1f(brightnessLoc, moonBrightness);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, moonTexture);
        renderSphere();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}