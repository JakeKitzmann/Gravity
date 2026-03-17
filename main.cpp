#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <sstream>

#include <vector>
#include <cstdlib>
#include <ctime>

std::string readFile(const char* path)
{
    std::ifstream file(path);
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    char infoLog[512];

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if(!success)
    {
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cout << "Shader error:\n" << infoLog << std::endl;
    }

    return shader;
}

struct Body {
    float x, y;
    float vx, vy;
    float mass;
};

int main()
{

    std::srand(std::time(nullptr));

    const int N = 5;
    std::vector<Body> bodies(N);

    for(auto &b : bodies)
    {
        b.x = ((float)rand()/RAND_MAX - 0.5f) * 1.5f;
        b.y = ((float)rand()/RAND_MAX - 0.5f) * 1.5f;

        b.vx = 0;
        b.vy = 0;

        b.mass = 1.0f;
    }

    if (!glfwInit())
        return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "Gravity Sim", nullptr, nullptr);

    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "GLAD failed\n";
        return -1;
    }

    std::string vCode = readFile("vertex.glsl");
    std::string fCode = readFile("fragment.glsl");

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vCode.c_str());
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fCode.c_str());

    GLuint shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    std::vector<float> vertices(2*N);

    GLuint VAO, VBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), nullptr, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);



    while (!glfwWindowShouldClose(window))
    {
        const float G = 0.0005f;
        const float dt = 0.01f;

        for(int i = 0; i < N; i++)
        {
            float ax = 0.0f;
            float ay = 0.0f;

            for(int j = 0; j < N; j++)
            {
                if(i == j) continue;

                float dx = bodies[j].x - bodies[i].x;
                float dy = bodies[j].y - bodies[i].y;

                float dist2 = dx*dx + dy*dy + 0.0001f;
                float invDist = 1.0f / sqrt(dist2);
                float invDist3 = invDist * invDist * invDist;

                float force = G * bodies[j].mass * invDist3;

                ax += dx * force;
                ay += dy * force;
            }

            bodies[i].vx += ax * dt;
            bodies[i].vy += ay * dt;
        }

        for(int i = 0; i < N; i++)
        {
            bodies[i].x += bodies[i].vx * dt;
            bodies[i].y += bodies[i].vy * dt;
        }

        for(int i=0;i<N;i++)
        {
            vertices[2*i] = bodies[i].x;
            vertices[2*i+1] = bodies[i].y;
        }

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size()*sizeof(float), vertices.data());

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glBindVertexArray(VAO);
        glDrawArrays(GL_POINTS, 0, N);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
}