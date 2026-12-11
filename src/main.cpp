#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>
#include <ctime>
#include "shader.h"
#include "stb_image_write.h"
#include <random>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

bool takeScreenshot = false;
bool pKeyWasPressed = false;
bool wireframe = false;
bool zKeyWasPressed = false;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void saveScreenshot(GLFWwindow* window);

int randomInteger(int min, int max){
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(min, max);
    return dist(gen);
}

int main() {
    if (!glfwInit()) {
        std::cout << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Falling Sand Simulator", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }

    //Draw the QUAD for rendering
    std::vector<glm::vec2> vertices = {
        glm::vec2( 1.0f,  1.0f), // 0: top right
        glm::vec2(-1.0f,  1.0f), // 1: top left
        glm::vec2( 1.0f, -1.0f), // 2: bottom right
        glm::vec2(-1.0f, -1.0f)  // 3: bottom left
    };

    std::vector<unsigned int> indices = {
        0, 1, 3, // first triangle
        0, 3, 2  // second triangle
    };

    std::vector<unsigned int> state;
    for(int h=0; h<WINDOW_HEIGHT; h++){
        for(int w=0; w<WINDOW_WIDTH; w++){
            state.push_back(randomInteger(0,1)); //0 ->AIR STATE
        }
    }

    unsigned int vao, vbo, ibo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ibo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec2), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    //Send the state texture to the GPU
    unsigned int tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32UI, WINDOW_WIDTH, WINDOW_HEIGHT, 0, GL_RED_INTEGER, GL_UNSIGNED_INT, state.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    Shader shader("src/shader.vs", "src/shader.fs", false);

    glEnable(GL_DEPTH_TEST);

    while (!glfwWindowShouldClose(window)) {

        glfwPollEvents();
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);

        //Make render calls
        shader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,tex);
        shader.setInt("state",0);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES,indices.size(),GL_UNSIGNED_INT,(void*)0);

        if (takeScreenshot) saveScreenshot(window);
        takeScreenshot = false;
        glfwSwapBuffers(window);
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ibo);
    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window) {
    bool zKeyIsPressed = (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS);
    if (zKeyIsPressed && !zKeyWasPressed) wireframe = !wireframe;
    zKeyWasPressed = zKeyIsPressed;

    bool pKeyIsPressed = (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS);
    if (pKeyIsPressed && !pKeyWasPressed) takeScreenshot = true;
    pKeyWasPressed = pKeyIsPressed;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void saveScreenshot(GLFWwindow* window) {
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    std::vector<unsigned char> pixels(w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    char name[64];
    std::time_t t = std::time(nullptr);
    std::strftime(name, sizeof(name), "screenshot_%Y%m%d_%H%M%S.png", std::localtime(&t));

    stbi_flip_vertically_on_write(1);
    if (stbi_write_png(name, w, h, 3, pixels.data(), w * 3))
        std::cout << "Saved " << name << std::endl;
    else
        std::cout << "Failed to save screenshot" << std::endl;
}