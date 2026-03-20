#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>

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

// ======== Particle struct ========
struct Body {
    float x, y;
    float vx, vy;
    float mass;
};

struct AppState {
    std::vector<Body>* bodies;
    std::vector<float>* vertices;
    GLuint VBO;
    bool mousePressed = false;
    double mouseX = 0, mouseY = 0;

    // trail toggle
    bool trails = true;
};

// ======= Add key callback =======
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if(action == GLFW_PRESS)
    {
        AppState* state = (AppState*)glfwGetWindowUserPointer(window);
        if(key == GLFW_KEY_T)
            state->trails = !state->trails;
    }
}

// ======== Mouse callbacks ========
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    AppState* state = (AppState*)glfwGetWindowUserPointer(window);
    if(button == GLFW_MOUSE_BUTTON_LEFT)
        state->mousePressed = (action == GLFW_PRESS || action == GLFW_REPEAT);
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    AppState* state = (AppState*)glfwGetWindowUserPointer(window);
    state->mouseX = xpos;
    state->mouseY = ypos;
}

// ======== Spawn particles ========
void spawnParticle(AppState& state, GLFWwindow* window)
{
    if(!state.mousePressed) return;

    int width, height;
    glfwGetWindowSize(window, &width, &height);

    float nx = (state.mouseX / width) * 2.0f - 1.0f;
    float ny = 1.0f - (state.mouseY / height) * 2.0f; // flip Y

    Body b;
    b.x = nx;
    b.y = ny;
    b.vx = 0;
    b.vy = 0;
    b.mass = 1.0f;

    state.bodies->push_back(b);
    state.vertices->resize(state.bodies->size() * 3);
}

int main()
{
    std::srand(std::time(nullptr));

    const int N = 20;
    std::vector<Body> bodies(N);

    for(auto &b : bodies)
    {
        b.x = ((float)rand()/RAND_MAX - 0.5f) * 1.5f;
        b.y = ((float)rand()/RAND_MAX - 0.5f) * 1.5f;
        b.vx = 0;
        b.vy = 0;
        b.mass = 1.0f;
    }

    if(!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "2D Gravity Sim", nullptr, nullptr);
    if(!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cout << "GLAD failed\n"; return -1; }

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

    std::vector<float> vertices(3*N);
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), nullptr, GL_DYNAMIC_DRAW);

    // position
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 3*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // speed
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 3*sizeof(float), (void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    AppState state;
    state.bodies = &bodies;
    state.vertices = &vertices;
    state.VBO = VBO;

    glfwSetWindowUserPointer(window, &state);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);

    const float G = 0.005f;
    const float dt = 0.001f;
    const float maxSpeed = 1.0f;

    while(!glfwWindowShouldClose(window))
    {
        spawnParticle(state, window);

        // Physics
        for(size_t i=0;i<state.bodies->size();i++)
        {
            float ax=0, ay=0;
            for(size_t j=0;j<state.bodies->size();j++)
            {
                if(i==j) continue;
                float dx = (*state.bodies)[j].x - (*state.bodies)[i].x;
                float dy = (*state.bodies)[j].y - (*state.bodies)[i].y;
                float dist2 = dx*dx + dy*dy + 0.001f;
                float invDist = 1.0f / sqrt(dist2);
                float invDist3 = invDist * invDist * invDist;
                float force = G * (*state.bodies)[j].mass * invDist3;
                ax += dx * force; ay += dy * force;
            }

            (*state.bodies)[i].vx += ax*dt;
            (*state.bodies)[i].vy += ay*dt;

            // damping
            (*state.bodies)[i].vx *= 0.999f;
            (*state.bodies)[i].vy *= 0.999f;

            // clamp speed
            float speed = sqrt((*state.bodies)[i].vx*(*state.bodies)[i].vx +
                               (*state.bodies)[i].vy*(*state.bodies)[i].vy);
            if(speed > maxSpeed)
            {
                float scale = maxSpeed/speed;
                (*state.bodies)[i].vx *= scale;
                (*state.bodies)[i].vy *= scale;
            }

            (*state.bodies)[i].x += (*state.bodies)[i].vx*dt;
            (*state.bodies)[i].y += (*state.bodies)[i].vy*dt;
        }

        // Update vertices
        for(size_t i=0;i<state.bodies->size();i++)
        {
            Body& b = (*state.bodies)[i];
            float speed = sqrt(b.vx*b.vx + b.vy*b.vy);
            (*state.vertices)[3*i]   = b.x;
            (*state.vertices)[3*i+1] = b.y;
            (*state.vertices)[3*i+2] = speed;
        }

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, state.vertices->size()*sizeof(float), state.vertices->data(), GL_DYNAMIC_DRAW);

        glClearColor(0.1f,0.1f,0.15f,1.0f);
        // smooth fading trails
        if(state.trails)
        {
            // draw a semi-transparent rectangle to fade old frames
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

            glBegin(GL_QUADS);
            glColor4f(0.1f, 0.1f, 0.15f, 0.05f); // alpha controls fade speed
            glVertex2f(-1.0f, -1.0f);
            glVertex2f( 1.0f, -1.0f);
            glVertex2f( 1.0f,  1.0f);
            glVertex2f(-1.0f,  1.0f);
            glEnd();
        }
        else
        {
            glClear(GL_COLOR_BUFFER_BIT); // completely clear if trails off
        }
        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);
        glDrawArrays(GL_POINTS,0,state.bodies->size());

        glfwSwapBuffers(window);
        glfwPollEvents();
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glfwSetKeyCallback(window, key_callback);
    }

    glfwTerminate();
}