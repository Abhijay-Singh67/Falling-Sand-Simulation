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
#include "hud.h"
#include <sstream>
#include <iomanip>

enum QualityPreset{
    SD,
    HD,
    UHD
};
std::vector<std::pair<int,int>> Resolution = {{600,800},{720,1280},{1080,1920}};

QualityPreset preset = QualityPreset::HD;

int WINDOW_HEIGHT = 900;
int WINDOW_WIDTH = 640;
float SAND_COLOR_CHANGE_DURATION = 1.0f; //in seconds

bool takeScreenshot = false;
bool pKeyWasPressed = false;
bool wireframe = false;
bool zKeyWasPressed = false;

float BRUSH_RADIUS = 5.0f;

double prevX = -1.0f, prevY = -1.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window, std::vector<unsigned int>& mask);
void saveScreenshot(GLFWwindow* window);

int randomInteger(int min, int max){
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(min, max);
    return dist(gen);
}

void updateState(std::vector<unsigned int>& state, int width, int height){
    std::vector<unsigned int> state_copy(width*height,0);
    for(int h=0; h<height; h++){
        for(int w=0; w<width; w++){
            int curr = width*h+w;
            if(state[curr]==1){
                if(curr-width<0){ //Bottom of the texture, stay
                    state_copy[curr]=1;
                }else if(state[curr-width]==0){ //Air below move there
                    state_copy[curr-width]=1;
                }else{ //Check to the bottom sides
                    int dir1 = randomInteger(0,1)==0?-1:1;
                    int dir2 = -dir1;
                    if((curr%width)+dir1<width && (curr%width)+dir1>=0 && state[curr-width+dir1]==0){ //Move to bottm left/right
                        state_copy[curr-width+dir1]=1;
                    }else if((curr%width)+dir2<width && (curr%width)+dir2>=0 && state[curr-width+dir2]==0){ //Move to bottom left/right
                        state_copy[curr-width+dir2]=1;
                    }else{
                        state_copy[curr]=1; //Stay there
                    }
                }
            }else{
                continue;
            }
        }
    }
    state = state_copy;
}

void makeConcrete(double x, double y, std::vector<unsigned int>& mask){
    int i = (int)x, j = (int)y;
    int rad = (int)std::ceil(BRUSH_RADIUS);
    int minx = std::max(i-rad,0), maxx = std::min(i+rad,WINDOW_WIDTH-1);
    int miny = std::max(j-rad,0), maxy = std::min(j+rad,WINDOW_HEIGHT-1);
    for(int k=miny; k<=maxy; k++){
        for(int t=minx; t<=maxx; t++){
            if((t-i)*(t-i)+(k-j)*(k-j) <=BRUSH_RADIUS*BRUSH_RADIUS){
                mask[WINDOW_WIDTH*(WINDOW_HEIGHT-1-k)+t] = 2;
            }
        }
    }
}

void removeStuff(double x, double y, std::vector<unsigned int>& mask){
    int i = (int)x, j = (int)y;
    int rad = (int)std::ceil(BRUSH_RADIUS);
    int minx = std::max(i-rad,0), maxx = std::min(i+rad,WINDOW_WIDTH-1);
    int miny = std::max(j-rad,0), maxy = std::min(j+rad,WINDOW_HEIGHT-1);
    for(int k=miny; k<=maxy; k++){
        for(int t=minx; t<=maxx; t++){
            if((t-i)*(t-i)+(k-j)*(k-j) <=BRUSH_RADIUS*BRUSH_RADIUS){
                mask[WINDOW_WIDTH*(WINDOW_HEIGHT-1-k)+t] = 3;
            }
        }
    }
}

void setDefaultMask(std::vector<unsigned int>& mask){
    int xmin = (int)(WINDOW_WIDTH/2)-5, xmax = (int)(WINDOW_WIDTH/2)+5;
    for(int w = xmin; w<=xmax; w++){
        mask[WINDOW_WIDTH*(WINDOW_HEIGHT-1)+w]=1;
    } 
}

void resetMask(std::vector<unsigned int>& mask){
    for(int h=0; h<WINDOW_HEIGHT; h++){
        for(int w=0; w<WINDOW_WIDTH; w++){
            if(mask[WINDOW_WIDTH*h+w]==3) mask[WINDOW_WIDTH*h+w]=0; 
        }
    }
}

int main() {
    if (!glfwInit()) {
        std::cout << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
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

    //Inintialize the state array
    std::vector<unsigned int> state(WINDOW_WIDTH*WINDOW_HEIGHT,0);
    //Initialize the mask array
    std::vector<unsigned int> mask(WINDOW_HEIGHT*WINDOW_WIDTH,0);
    setDefaultMask(mask);
    // for(int h=599; h>499; h--){
    //     for(int w=0; w<WINDOW_WIDTH; w++){
    //         state[WINDOW_WIDTH*h+w]=1;
    //     }
    // }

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
    unsigned int tex[2];
    glGenTextures(2, tex);

    for (int i = 0; i < 2; i++) {
        glBindTexture(GL_TEXTURE_2D, tex[i]);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8UI,
                    WINDOW_WIDTH, WINDOW_HEIGHT, 0,
                    GL_RED_INTEGER, GL_UNSIGNED_INT,
                    state.data());

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }

    //mask texture
    unsigned int msk;
    glGenTextures(1, &msk);
    glBindTexture(GL_TEXTURE_2D, msk);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, WINDOW_WIDTH, WINDOW_HEIGHT, 0, GL_RED_INTEGER, GL_UNSIGNED_INT, mask.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    //Using Compute Shaders now
    std::vector<unsigned int> claim(WINDOW_WIDTH*WINDOW_HEIGHT,0);
    unsigned int ssbo;
    glGenBuffers(1, &ssbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, claim.size()*sizeof(unsigned int),claim.data(),GL_DYNAMIC_COPY);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo);
    Shader computeSand = Shader::Compute("src\\shader.comp");
    Shader computeTex = Shader::Compute("src\\shader1.comp");

    Shader shader("src/shader.vs", "src/shader.fs", false);
    Shader simulationShader("src/simulation.vs","src/simulation.fs",false);

    //HUD Display
    HudRenderer hud;
    hud.init();

    float lastFrame = glfwGetTime();
    int currTex = 0;
    double resetTime=glfwGetTime();
    unsigned int sandColor = 6u;
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glfwPollEvents();
        processInput(window, mask);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
        //Make render calls
        glBindVertexArray(vao);
        
        //Dispatch the compute Shader
        computeSand.use();
        glBindImageTexture(0,tex[1-currTex],0,GL_FALSE,0,GL_READ_ONLY,GL_R8UI);
        computeSand.dispatch((WINDOW_WIDTH+15)/16,(WINDOW_HEIGHT+15)/16,1);
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
        computeTex.use();
        glBindImageTexture(0,tex[currTex],0,GL_FALSE,0,GL_WRITE_ONLY,GL_R8UI);
        glBindTexture(GL_TEXTURE_2D,msk);
        setDefaultMask(mask);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,WINDOW_WIDTH,WINDOW_HEIGHT,GL_RED_INTEGER,GL_UNSIGNED_INT,mask.data());
        resetMask(mask);
        glBindImageTexture(1,msk,0,GL_FALSE,0,GL_READ_ONLY,GL_R8UI);
        if(glfwGetTime() - resetTime>1){
            sandColor = (sandColor+1)%5+3;
            resetTime = glfwGetTime();
        }
        computeTex.setUInt("sandColor",sandColor);
        computeTex.dispatch((WINDOW_WIDTH+15)/16,(WINDOW_HEIGHT+15)/16,1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT |GL_TEXTURE_FETCH_BARRIER_BIT);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER,ssbo);
        glClearBufferData(GL_SHADER_STORAGE_BUFFER,GL_R32UI,GL_RED_INTEGER,GL_UNSIGNED_INT,(void*)0);

        shader.use();
        shader.setInt("state",0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,tex[currTex]);
        glDrawElements(GL_TRIANGLES,indices.size(),GL_UNSIGNED_INT,(void*)0);

        glDisable(GL_DEPTH_TEST);
        std::ostringstream fps;
        fps << "FPS: " << std::fixed << std::setprecision(1)<< 1.0 / deltaTime;
        hud.drawText(fps.str(), 10, 10, 2.0f,glm::vec4(1.0f), WINDOW_WIDTH, WINDOW_HEIGHT);
        if (takeScreenshot) saveScreenshot(window);
        takeScreenshot = false;
        currTex = 1 - currTex;
        glfwSwapBuffers(window);
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ibo);
    glDeleteTextures(2, tex);
    hud.cleanup();
    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window, std::vector<unsigned int>& mask) {

    if(glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS){
        double x, y;
        glfwGetCursorPos(window,&x,&y);
        if(prevX != -1.0f){
            double dx = x - prevX;
            double dy = y - prevY;

            double distance = std::sqrt(dx*dx + dy*dy);
            int steps = std::max(1,(int)std::ceil(distance/std::max(0.5,BRUSH_RADIUS*0.5)));

            for(int i=0; i<=steps; i++){
                double t = (double)i/steps;
                makeConcrete(prevX+dx*t,prevY+dy*t,mask);
            }
        }else{
            makeConcrete(x,y,mask);   
        }
        prevX = x;
        prevY = y;
    }

    if(glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS){
        double x, y;
        glfwGetCursorPos(window,&x,&y);
        if(prevX != -1.0f){
            double dx = x - prevX;
            double dy = y - prevY;

            double distance = std::sqrt(dx*dx + dy*dy);
            int steps = std::max(1,(int)std::ceil(distance/std::max(0.5,BRUSH_RADIUS*0.5)));

            for(int i=0; i<=steps; i++){
                double t = (double)i/steps;
                removeStuff(prevX+dx*t,prevY+dy*t,mask);
            }
        }else{
            removeStuff(x,y,mask);   
        }
        prevX = x;
        prevY = y;
    }

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE) {
        prevX = -1.0f;
        prevY = -1.0f;
    }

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