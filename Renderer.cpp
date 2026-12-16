#include "Renderer.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>

// Шейдер для отрисовки вершин
const char* vertexShader = R"(
    #version 330 core

    layout(location = 0) in vec3 position;
    layout(location = 1) in float depth;

    uniform mat4 MVP;

    out float vDepth;

    void main() {
        gl_Position = MVP * vec4(position, 1.0);
        vDepth = depth;
    }
)";
// Шейдер для отрисовки точек внутри полигонов
const char* fragmentShader = R"(
    #version 330 core

    in float vDepth;
    out vec4 FragColor;

    void main() {
        vec3 blue = vec3(0.05, 0.2, 0.9);
        vec3 purple = vec3(0.8, 0.1, 0.9);
        vec3 red = vec3(1.0, 0.2, 0.1);

        vec3 color = vDepth < 0.5 ? mix(blue, purple, vDepth * 2.0) : mix(purple, red, (vDepth - 0.5) * 2.0);

        FragColor = vec4(color, 1.0);
    }
)";
// Функция для компиляции кода шейдера
static GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    // Обраотка ошибок
    if (!success) {
        char log[1024];

        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);

        throw std::runtime_error(
            std::string("Ошибка шейдера: ") + log
        );
    }
    return shader;
}
// Сборка программы из шейдеров
static GLuint createProgram() {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShader);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentShader);

    GLuint program = glCreateProgram();

    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    // Удаление шейдеров
    glDeleteShader(vs);
    glDeleteShader(fs);

    // Обработка ошибок
    if (!success) {
        char log[1024];

        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        glDeleteProgram(program);

        throw std::runtime_error(
            std::string("Ошибка программы OpenGL: ") + log
        );
    }
    return program;
}

void showMesh(const Mesh& mesh) {
    if (!glfwInit())
        throw std::runtime_error("Ошибка инициализации GLFW.");

    GLFWwindow* window = nullptr;
    GLuint program = 0;
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;

    try {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        
        // Создание окна
        window = glfwCreateWindow(1000, 750,"Depth Map", nullptr, nullptr);

        if (!window)
            throw std::runtime_error("Не удалось создать окно.");

        glfwMakeContextCurrent(window);

        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
            throw std::runtime_error("Ошибка загрузки GLAD.");

        // Включение теста глубины и вертикальной синхронизации
        glEnable(GL_DEPTH_TEST);
        glfwSwapInterval(1);

        program = createProgram();

        // Создание буферов вершин и индексов треугольников
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        // Загрузка массива вершин  и индексов треугольников в память
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(
            GL_ARRAY_BUFFER,
            mesh.vertices.size() * sizeof(Vertex),
            mesh.vertices.data(),
            GL_STATIC_DRAW
        );

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            mesh.triangles.size() * sizeof(Triangle),
            mesh.triangles.data(),
            GL_STATIC_DRAW
        );
        // Координаты вершины
        glVertexAttribPointer(
            0, 3, GL_FLOAT, GL_FALSE,
            sizeof(Vertex), (void*)0
        );
        glEnableVertexAttribArray(0);
        // Глубина для раскрашивания цветом
        glVertexAttribPointer(
            1, 1, GL_FLOAT, GL_FALSE,
            sizeof(Vertex),
            (void*)(3 * sizeof(float))
        );
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);

        // Найстройка матрицы проекции, полжения камеры
        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            static_cast<float>(1000) / 750, 
            0.1f, 100.0f
        );
        glm::mat4 view = glm::lookAt(
            glm::vec3(0.0f, -0.3f, 1.3f),
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );
        glm::mat4 MVP = projection * view * glm::mat4(1.0f);

        glUseProgram(program);
        GLint location = glGetUniformLocation(program, "MVP");
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(MVP));

        // Главный цикл рендеринга
        while (!glfwWindowShouldClose(window)) {
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            glViewport(0, 0, width, height);

            // Очистка буферов цвета и глубины перед отрисовкой нового кадра
            glClearColor(0.08f, 0.09f, 0.13f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            // Отрисовка полигональной сетки
            glBindVertexArray(VAO);
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.triangles.size() * 3), GL_UNSIGNED_INT, nullptr);
            glBindVertexArray(0);

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }
    // Обработка исключений (освобождение ресурсов)
    catch (...) {
        if (EBO) glDeleteBuffers(1, &EBO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (program) glDeleteProgram(program);

        if (window)
            glfwDestroyWindow(window);

        glfwTerminate();
        throw;
    }
    // Освобождение ресурсов при закрытии окна
    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
    glDeleteProgram(program);

    glfwDestroyWindow(window);
    glfwTerminate();
}