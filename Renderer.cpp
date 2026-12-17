#include "Renderer.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>
#include <iostream>
#include <vector>
#include <fstream>

// Шейдер для отрисовки вершин
const char* vertexShader = R"(
    #version 330 core

    layout(location = 0) in vec3 position;
    layout(location = 1) in vec3 normal;   // нормаль вершины
    layout(location = 2) in float depth;   // глубина для режима отладки

    uniform mat4 MVP;
    uniform mat4 Model;

    out vec3 FragPos;
    out vec3 Normal;
    out float vDepth;

    void main() {
        // Преобразование позиции в мировое пространство для расчета освещения
        FragPos = vec3(Model * vec4(position, 1.0));
        // Преобразование нормали с учетом масштабирования модели
        Normal = mat3(transpose(inverse(Model))) * normal;
        vDepth = depth;
        gl_Position = MVP * vec4(position, 1.0);
    }
)";

// Шейдер для расчета освещения и раскраски полигонов 
const char* fragmentShader = R"(
    #version 330 core

    in vec3 FragPos;
    in vec3 Normal;
    in float vDepth;

    out vec4 FragColor;

    // Параметры освещения и камеры 
    uniform vec3 lightDir;
    uniform vec3 lightColor;
    uniform vec3 viewPos;
    uniform int modelType;     
    const float ROUGHNESS = 0.35;
    const float SHININESS = 48.0;

    void main() {
        vec3 norm = normalize(Normal);
        vec3 L = normalize(-lightDir); // Направление НА источник света
        vec3 V = normalize(viewPos - FragPos);
        
        float diff = max(dot(norm, L), 0.0);
        vec3 ambient = 0.15 * lightColor; // Фоновое освещение
        vec3 finalColor = ambient;

        if (modelType == 0) { // Только глубина 
            vec3 blue = vec3(0.05, 0.2, 0.9);
            vec3 purple = vec3(0.8, 0.1, 0.9);
            vec3 red = vec3(1.0, 0.2, 0.1);
            finalColor = vDepth < 0.5 ? mix(blue, purple, vDepth * 2.0) : mix(purple, red, (vDepth - 0.5) * 2.0);
        } 
        else if (modelType == 1) { // Модель Ламберта
            finalColor += diff * lightColor;
        } 
        else if (modelType == 2) { // Модель Фонга-Блинна 
            vec3 H = normalize(L + V);
            float spec = pow(max(dot(norm, H), 0.0), SHININESS);
            finalColor += diff * lightColor + spec * lightColor;
        }
       else if (modelType == 3) { // Модель Торренса-Сперроу 
            vec3 F0 = vec3(0.04); // Базовое отражение Френеля для диэлектриков
            vec3 H = normalize(L + V); // Вектор полуугла
            
            // Функция распределения микрограней (GGX)
            float a  = ROUGHNESS * ROUGHNESS;
            float a2 = a * a;
            float NdotH = max(dot(norm, H), 0.0);
            float NdotH2 = NdotH * NdotH;
            float num = a2;
            float denom = (NdotH2 * (a2 - 1.0) + 1.0);
            denom = 3.14159265359 * denom * denom;
            float NDF = num / max(denom, 0.001);
            
            // Геометрическое затухание 
            float r = ROUGHNESS + 1.0;
            float k = (r * r) / 8.0;
            float NdotV = max(dot(norm, V), 0.0);
            float NdotL = max(dot(norm, L), 0.0);
            float ggx1 = NdotV / (NdotV * (1.0 - k) + k);
            float ggx2 = NdotL / (NdotL * (1.0 - k) + k);
            float G = ggx1 * ggx2;
            
            // Эффект Френеля 
            float cosTheta = max(dot(H, V), 0.0);
            vec3 F = F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
            
            // Сборка уравнения Кука-Торренса
            vec3 numerator = NDF * G * F;
            float denominator = 4.0 * NdotV * NdotL + 0.001;
            vec3 specular = numerator / denominator;
            
            // Диффузная составляющая с учетом сохранения энергии
            vec3 kD = vec3(1.0) - F;
            finalColor += (kD * diff + specular) * lightColor;
        }

        FragColor = vec4(finalColor, 1.0);
    }
)";

// Функция для компиляции кода шейдера
static GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    // Обработка ошибок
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

    // Удаление шейдеров (они уже слинкованы в программу)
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

// Функция сохранения в bmp
static void saveToBMP(const std::string& filename, int width, int height) {
    std::vector<unsigned char> pixels(width * height * 3);
    // Чтение пикселей из буфера кадра 
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "Не удалось сохранить BMP файл." << std::endl;
        return;
    }

    uint32_t fileSize = 54 + width * height * 3;
    uint32_t dataOffset = 54;
    uint32_t dibHeaderSize = 40;
    uint16_t planes = 1, bpp = 24;
    uint32_t compression = 0, imageSize = width * height * 3;
    uint32_t zeros = 0;

    // Заголовок файла BMP
    file << "BM";
    file.write(reinterpret_cast<char*>(&fileSize), 4);
    file.write(reinterpret_cast<char*>(&zeros), 4);
    file.write(reinterpret_cast<char*>(&dataOffset), 4);

    // Заголовок информации об изображении (DIB)
    file.write(reinterpret_cast<char*>(&dibHeaderSize), 4);
    file.write(reinterpret_cast<char*>(&width), 4);
    file.write(reinterpret_cast<char*>(&height), 4);
    file.write(reinterpret_cast<char*>(&planes), 2);
    file.write(reinterpret_cast<char*>(&bpp), 2);
    file.write(reinterpret_cast<char*>(&compression), 4);
    file.write(reinterpret_cast<char*>(&imageSize), 4);
    file.write(reinterpret_cast<char*>(&zeros), 16);

    // Данные пикселей 
    int rowSize = (width * 3 + 3) & ~3; 
    int padding = rowSize - (width * 3);

    for (int y = 0; y < height; ++y) {
        file.write(reinterpret_cast<char*>(pixels.data() + y * width * 3), width * 3);
        if (padding > 0) {
            char pad[3] = { 0, 0, 0 };
            file.write(pad, padding);
        }
    }
    std::cout << "Изображение сохранено в: " << filename << std::endl;
}

// Основная функция отрисовки
void showMesh(const Mesh& mesh, const Config& cfg) {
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
        window = glfwCreateWindow(1200, 1000, "Depth Map", nullptr, nullptr);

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

        // Загрузка массива вершин и индексов треугольников в память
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

        // Координаты вершины (location = 0)
        glVertexAttribPointer(
            0, 3, GL_FLOAT, GL_FALSE,
            sizeof(Vertex), (void*)0
        );
        glEnableVertexAttribArray(0);

        // Нормаль вершины для освещения (location = 1)
        glVertexAttribPointer(
            1, 3, GL_FLOAT, GL_FALSE,
            sizeof(Vertex),
            (void*)(3 * sizeof(float))
        );
        glEnableVertexAttribArray(1);

        // Глубина для раскрашивания цветом в режиме отладки (location = 2)
        glVertexAttribPointer(
            2, 1, GL_FLOAT, GL_FALSE,
            sizeof(Vertex),
            (void*)(6 * sizeof(float))
        );
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);

        // Настройка матрицы проекции, положения камеры (значения из cfg)
        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            static_cast<float>(1200) / 1000,
            0.1f, 100.0f
        );
        glm::vec3 camPos(cfg.cameraPos[0], cfg.cameraPos[1], cfg.cameraPos[2]);
        glm::vec3 camTarget(cfg.cameraTarget[0], cfg.cameraTarget[1], cfg.cameraTarget[2]);

        glm::mat4 view = glm::lookAt(
            camPos,
            camTarget,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );
        glm::mat4 model = glm::mat4(1.0f);
        glm::mat4 MVP = projection * view * model;

        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program, "MVP"), 1, GL_FALSE, glm::value_ptr(MVP));
        glUniformMatrix4fv(glGetUniformLocation(program, "Model"), 1, GL_FALSE, glm::value_ptr(model));

        // Передача параметров освещения из конфигурации 
        glUniform3f(glGetUniformLocation(program, "lightDir"), cfg.lightDir[0], cfg.lightDir[1], cfg.lightDir[2]);
        glUniform3f(glGetUniformLocation(program, "lightColor"), cfg.lightColor[0], cfg.lightColor[1], cfg.lightColor[2]);
        glUniform3f(glGetUniformLocation(program, "viewPos"), camPos.x, camPos.y, camPos.z);

        // Определение типа модели отражения 
        int modelType = 0;
        if (cfg.reflectionModel == "lambert") {
            modelType = 1;
        } else if (cfg.reflectionModel == "blinn-phong") {
            modelType = 2;
        } else if (cfg.reflectionModel == "torrance-sparrow" || cfg.reflectionModel == "cook-torrance") {
            modelType = 3;
        }

        glUniform1i(glGetUniformLocation(program, "modelType"), modelType);

        bool bmpSaved = false;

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

            // Сохранение в BMP по нажатию клавиши 'S' или автоматически при закрытии
            if (cfg.saveBmp && !bmpSaved) {
                saveToBMP("output.bmp", width, height);
                bmpSaved = true;
            }

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }
    catch (...) {
        // Обработка исключений (освобождение ресурсов)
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