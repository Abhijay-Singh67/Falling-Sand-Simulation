#ifndef SHADER_H
#define SHADER_H

#include <glad/glad.h>

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <filesystem>
#include <set>
namespace fs = std::filesystem;

class Shader{
    public:
        unsigned int ID = 0; //the program ID

        //constructor reads and builds a vertex + fragment program
        Shader(const char* vertexPath, const char* fragmentPath, bool debug) {
            // 1. retrieve and preprocess the vertex/fragment source code
            std::string vertexCode   = preprocess(vertexPath);
            std::string fragmentCode = preprocess(fragmentPath);
            if (debug) printSource("FRAGMENT", fragmentCode);
            if (vertexCode.empty() || fragmentCode.empty()) {
                std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ" << std::endl;
                return;
            }

            // 2. compile and link
            unsigned int vertex   = compileStage(GL_VERTEX_SHADER, vertexCode, "VERTEX", vertexPath);
            unsigned int fragment = compileStage(GL_FRAGMENT_SHADER, fragmentCode, "FRAGMENT", fragmentPath);
            linkProgram({vertex, fragment});
        }

        //builds a compute program (requires OpenGL 4.3+)
        static Shader Compute(const char* computePath, bool debug = false) {
            Shader shader;
            std::string computeCode = preprocess(computePath);
            if (debug) printSource("COMPUTE", computeCode);
            if (computeCode.empty()) {
                std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ" << std::endl;
                return shader;
            }

            unsigned int compute = shader.compileStage(GL_COMPUTE_SHADER, computeCode, "COMPUTE", computePath);
            shader.linkProgram({compute});
            return shader;
        }

        //use/activate the shader
        void use() const {
            glUseProgram(ID);
        }

        //run a compute shader; arguments are numbers of work groups, not invocations
        void dispatch(unsigned int groupsX, unsigned int groupsY = 1, unsigned int groupsZ = 1) const {
            glUseProgram(ID);
            glDispatchCompute(groupsX, groupsY, groupsZ);
        }

        //utility uniform functions
        void setBool(const std::string &name, bool value) const{
            glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value);
        } 
        void setInt(const std::string &name, int value) const {
            glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value);
        }   
        void setFloat(const std::string &name, float value) const {
            glUniform1f(glGetUniformLocation(ID, name.c_str()), (float)value);
        }
        void setVec3(const std::string &name,const glm::vec3& value) const {
            glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, &value[0]);
        }
        void setVec3(const std::string &name, double x, double y, double z) const {
            glUniform3f(glGetUniformLocation(ID, name.c_str()), x, y, z);
        }
        void setMat4(const std::string &name, const glm::mat4& value) const {
            glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(value));
        }
        void setUInt(const std::string& name, unsigned int value) const {
            glUniform1ui(glGetUniformLocation(ID, name.c_str()), value);
        }

    private:
        Shader() = default; // used by Compute()

        static unsigned int compileStage(GLenum type, const std::string& code,
                                         const char* stageName, const char* path) {
            const char* source = code.c_str();
            unsigned int shader = glCreateShader(type);
            glShaderSource(shader, 1, &source, NULL);
            glCompileShader(shader);

            int success;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (!success) {
                char infolog[1024];
                glGetShaderInfoLog(shader, sizeof(infolog), NULL, infolog);
                std::cout << "ERROR::SHADER::" << stageName << "::" << path
                          << "::COMPILATION_FAILED\n" << infolog << std::endl;
            }
            return shader;
        }

        // links the stages into ID, then deletes the stage objects
        void linkProgram(std::initializer_list<unsigned int> stages) {
            ID = glCreateProgram();
            for (unsigned int stage : stages) glAttachShader(ID, stage);
            glLinkProgram(ID);

            int success;
            glGetProgramiv(ID, GL_LINK_STATUS, &success);
            if (!success) {
                char infolog[1024];
                glGetProgramInfoLog(ID, sizeof(infolog), NULL, infolog);
                std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infolog << std::endl;
            }

            for (unsigned int stage : stages) glDeleteShader(stage);
        }

        static void printSource(const char* stageName, const std::string& code) {
            std::cout << "===== " << stageName << " SHADER =====\n";
            std::istringstream iss(code);
            std::string l;
            int line = 1;
            while (std::getline(iss, l)) {
                std::cout << line++ << ": " << l << "\n";
            }
            std::cout << "===========================\n";
        }

        // Public entry — sets up the "seen" set for include-guard tracking
        static std::string preprocess(const std::string& path) {
            std::set<std::string> seen;
            return preprocessImpl(path, seen);
        }

        static std::string preprocessImpl(const std::string& path, std::set<std::string>& seen) {
            // include-guard: skip if already pulled in
            std::string absPath;
            try {
                absPath = fs::absolute(path).string();
            } catch (...) {
                std::cout << "ERROR::SHADER::INVALID_PATH: " << path << std::endl;
                return "";
            }
            if (seen.count(absPath)) return "";
            seen.insert(absPath);

            std::ifstream f(path);
            if (!f) {
                std::cout << "ERROR::SHADER::FILE_NOT_FOUND: " << path << std::endl;
                return "";
            }

            std::stringstream out;
            std::string line;
            fs::path dir = fs::path(path).parent_path();

            while (std::getline(f, line)) {
                if (line.rfind("#include", 0) == 0) {
                    size_t start = line.find('"');
                    size_t end   = line.rfind('"');
                    if (start == std::string::npos || end == std::string::npos || end <= start) {
                        std::cout << "ERROR::SHADER::BAD_INCLUDE_LINE: " << line << std::endl;
                        continue;
                    }
                    std::string included = line.substr(start + 1, end - start - 1);
                    out << preprocessImpl((dir / included).string(), seen) << "\n";
                } else {
                    out << line << "\n";
                }
            }

            return out.str();
        }
};
#endif