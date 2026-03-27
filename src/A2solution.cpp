#include <iostream>
#include <cmath>
#include <limits>
#include <iomanip>

#define GLEW_STATIC 1

#include <GL/glew.h>    
#include <GLFW/glfw3.h> 
#include <glm/glm.hpp> 
#include <glm/gtc/type_ptr.hpp>

#include "A2solution.h"
#include "parser.h"

using namespace std;

enum renderMode { PHONG, FLAT, CIRCLE, VORONOI, NUM_MODES};

struct FlatMesh {
    std::vector<float> vertices;
    std::vector<float> normals;
};

const char* getBaseVertexShaderSource()
{
    return
    "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;"
    "layout (location = 1) in vec3 aNormal;"
    "uniform mat4 modelview;"
    "uniform mat4 modelviewProjection;"
    "out vec3 FragPos;"
    "out vec3 Normal;"
    ""
    "void main()"
    "{"
    "   gl_Position = modelviewProjection * vec4(aPos, 1.0);"
    "   FragPos = vec3(modelview * vec4(aPos, 1.0));"
    "   Normal = mat3(modelview) * aNormal;"
    "}";
}

const char* getPhongFlatFragmentShaderSource()
{
    return
    "#version 330 core\n"
    "in vec3 FragPos;"
    "in vec3 Normal;"
    "out vec3 FragColor;"
    "uniform vec3 lightColor;"
    "uniform vec3 defaultAmbient;"
    "uniform vec3 defaultDiffuse;"
    "uniform vec3 defaultSpecular;"
    "uniform float shininess;"
    ""
    "void main()"
    "{"
    "   vec3 ambient = defaultAmbient * lightColor;"
    "   vec3 norm = normalize(Normal);"
    "   vec3 lightDir = normalize(-FragPos);"
    "   float diff = max(dot(norm, lightDir), 0.0);"
    "   vec3 diffuse = defaultDiffuse * diff * lightColor;"
    "   vec3 viewDir = normalize(-FragPos);"
    "   vec3 reflectDir = reflect(-lightDir, norm);"
    "   float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);"
    "   vec3 specular = defaultSpecular * spec * lightColor;"
    "   FragColor = clamp(ambient + diffuse + specular, 0.0, 1.0);"
    "}";
}

const char* getCircleFragmentShaderSource()
{
    return
    "#version 330 core\n"
    "in vec3 FragPos;"
    "in vec3 Normal;"
    "out vec3 FragColor;"
    "uniform mat4 modelview;"
    "uniform vec3 lightColor;"
    "uniform vec3 defaultAmbient;"
    "uniform vec3 defaultDiffuse;"
    "uniform vec3 defaultSpecular;"
    "uniform float shininess;"
    "uniform vec3 circleAmbient;"
    "uniform vec3 circleDiffuse;"
    "uniform samplerBuffer triangleBuffer;"
    ""
    "void main()"
    "{"
    "   int i = gl_PrimitiveID * 3;"
    "   vec3 v1 = texelFetch(triangleBuffer, i).rgb;"
    "   vec3 v2 = texelFetch(triangleBuffer, i + 1).rgb;"
    "   vec3 v3 = texelFetch(triangleBuffer, i + 2).rgb;"
    "   vec3 v1View = vec3(modelview * vec4(v1, 1.0));"
    "   vec3 v2View = vec3(modelview * vec4(v2, 1.0));"
    "   vec3 v3View = vec3(modelview * vec4(v3, 1.0));"
    "   float s1 = length(v2View - v3View);"
    "   float s2 = length(v3View - v1View);"
    "   float s3 = length(v1View - v2View);"
    "   vec3 center = (s1 * v1View + s2 * v2View + s3 * v3View) / (s1 + s2 + s3);"
    "   float area = 0.5 * length(cross(v2View - v1View, v3View - v1View));"
    "   float s = (s1 + s2 + s3) / 2;"
    "   float radius = (2.0 * area) / (s1 + s2 + s3);"
    "   float dist = distance(FragPos, center);"
    "   bool inside = dist <= radius;"
    ""
    "   vec3 norm = normalize(Normal);"
    "   vec3 lightDir = normalize(-FragPos);"
    "   float diff = max(dot(norm, lightDir), 0.0);"
    ""
    "   if (inside) {"
    "       vec3 ambient = defaultAmbient * lightColor;"
    "       vec3 diffuse = defaultDiffuse * diff * lightColor;"
    "       vec3 viewDir = normalize(-FragPos);"
    "       vec3 reflectDir = reflect(-lightDir, norm);"
    "       float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);"
    "       vec3 specular = defaultSpecular * spec * lightColor;"
    "       FragColor = clamp(ambient + diffuse + specular, 0.0, 1.0);"
    "   } else {"
    "       vec3 ambient = circleAmbient * lightColor;"
    "       vec3 diffuse = circleDiffuse * diff * lightColor;"
    "       FragColor = clamp(ambient + diffuse, 0.0, 1.0);"
    "   }"
    "}";
}

const char* getVoronoiFragmentShaderSource()
{
    return
    "#version 330 core\n"
    "in vec3 FragPos;"
    "in vec3 Normal;"
    "out vec3 FragColor;"
    "uniform mat4 modelview;"
    "uniform vec3 lightColor;"
    "uniform vec3 defaultAmbient;"
    "uniform vec3 voronoiDiffuse1;"
    "uniform vec3 voronoiDiffuse2;"
    "uniform vec3 voronoiDiffuse3;"
    "uniform vec3 defaultSpecular;"
    "uniform float shininess;"
    "uniform samplerBuffer triangleBuffer;"
    ""
    "void main()"
    "{"
    "   vec3 diffuseColor;"
    "   int i = gl_PrimitiveID * 3;"
    "   vec3 v1 = texelFetch(triangleBuffer, i).rgb;"
    "   vec3 v2 = texelFetch(triangleBuffer, i + 1).rgb;"
    "   vec3 v3 = texelFetch(triangleBuffer, i + 2).rgb;"
    "   vec3 v1View = vec3(modelview * vec4(v1, 1.0));"
    "   vec3 v2View = vec3(modelview * vec4(v2, 1.0));"
    "   vec3 v3View = vec3(modelview * vec4(v3, 1.0));"
    ""
    "    if (distance(FragPos, v1View) <= distance(FragPos, v2View)"
    "        && distance(FragPos, v1View) <= distance(FragPos, v3View)) {"
    "        diffuseColor = voronoiDiffuse1;"
    "    } else if (distance(FragPos, v2View) <= distance(FragPos, v1View)"
    "        && distance(FragPos, v2View) <= distance(FragPos, v3View)) {"
    "        diffuseColor = voronoiDiffuse2;"
    "    } else {"
    "        diffuseColor = voronoiDiffuse3;"
    "    }"
    ""
    "   vec3 ambient = defaultAmbient * lightColor;"
    "   vec3 norm = normalize(Normal);"
    "   vec3 lightDir = normalize(-FragPos);"
    "   float diff = max(dot(norm, lightDir), 0.0);"
    "   vec3 diffuse = diffuseColor * diff * lightColor;"
    "   vec3 viewDir = normalize(-FragPos);"
    "   vec3 reflectDir = reflect(-lightDir, norm);"
    "   float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);"
    "   vec3 specular = defaultSpecular * spec * lightColor;"
    "   FragColor = clamp(ambient + diffuse + specular, 0.0, 1.0);"
    "}";
}

// Calculates normals for each vertex based on the triangles it is part of
std::vector<float> calculateNormals(const std::vector<float>& vertices, const std::vector<unsigned int>& indices)
{
    std::vector<float> normals(vertices.size(), 0.0f);

    // calculate normals based on each triangle
    for (int i = 0; i < indices.size(); i += 3) {
        int i1 = indices[i]; int i2 = indices[i+1]; int i3 = indices[i+2];
        glm::vec3 v1 = glm::vec3(vertices[i1*3], vertices[i1*3+1], vertices[i1*3+2]);
        glm::vec3 v2 = glm::vec3(vertices[i2*3], vertices[i2*3+1], vertices[i2*3+2]);
        glm::vec3 v3 = glm::vec3(vertices[i3*3], vertices[i3*3+1], vertices[i3*3+2]);
        glm::vec3 normal = glm::normalize(glm::cross(v2 - v1, v3 - v1));

        normals[i1*3] += normal.x;
        normals[i1*3+1] += normal.y;
        normals[i1*3+2] += normal.z;
        normals[i2*3] += normal.x;
        normals[i2*3+1] += normal.y;
        normals[i2*3+2] += normal.z;
        normals[i3*3] += normal.x;
        normals[i3*3+1] += normal.y;
        normals[i3*3+2] += normal.z;
    }

    int nb_vertices = vertices.size() / 3;
    for (int i = 0; i < nb_vertices; i++) {
        glm::vec3 normal = glm::vec3(normals[i*3], normals[i*3+1], normals[i*3+2]);
        normal = glm::normalize(normal);
        normals[i*3] = normal.x;
        normals[i*3+1] = normal.y;
        normals[i*3+2] = normal.z;
    }

    return normals;
}

// Creates a flat mesh so that we can get normals per triangle for the flat shader
FlatMesh createFlatMesh(const std::vector<float>& vertices, const std::vector<unsigned int>& indices) {
    FlatMesh mesh;
    mesh.vertices.reserve(indices.size() * 3);
    mesh.normals.reserve(indices.size() * 3);

    for (int i = 0; i < indices.size(); i += 3) {
        int i1 = indices[i]; int i2 = indices[i+1]; int i3 = indices[i+2];
        glm::vec3 v1 = glm::vec3(vertices[i1*3], vertices[i1*3+1], vertices[i1*3+2]);
        glm::vec3 v2 = glm::vec3(vertices[i2*3], vertices[i2*3+1], vertices[i2*3+2]);
        glm::vec3 v3 = glm::vec3(vertices[i3*3], vertices[i3*3+1], vertices[i3*3+2]);
        glm::vec3 normal = glm::normalize(glm::cross(v2 - v1, v3 - v1));
        
        for (const glm::vec3& v : {v1, v2, v3}) {
            mesh.vertices.push_back(v.x);
            mesh.vertices.push_back(v.y);
            mesh.vertices.push_back(v.z);
            mesh.normals.push_back(normal.x);
            mesh.normals.push_back(normal.y);
            mesh.normals.push_back(normal.z);
        }
    }

    return mesh;
}

// Gets vertices of triangle to be used in a texture buffer for the circle shader and voronoi shader
std::vector<float> getTriangleVertices(const std::vector<float>& vertices, const std::vector<unsigned int>& indices) {
    int nb_triangles = indices.size() / 3;
    std::vector<float> buffer(nb_triangles * 3 * 4);

    for (int i = 0; i < nb_triangles; i++) {
        int i1 = indices[i*3], i2 = indices[i*3+1], i3 = indices[i*3+2];
        glm::vec3 v1 = glm::vec3(vertices[i1*3], vertices[i1*3+1], vertices[i1*3+2]);
        glm::vec3 v2 = glm::vec3(vertices[i2*3], vertices[i2*3+1], vertices[i2*3+2]);
        glm::vec3 v3 = glm::vec3(vertices[i3*3], vertices[i3*3+1], vertices[i3*3+2]);
        
        int j = i * 3 * 4;
        buffer[j] = v1.x;
        buffer[j+1] = v1.y;
        buffer[j+2] = v1.z;
        buffer[j+3] = 0.0f;
        buffer[j+4] = v2.x;
        buffer[j+5] = v2.y;
        buffer[j+6] = v2.z;
        buffer[j+7] = 0.0f;
        buffer[j+8] = v3.x;
        buffer[j+9] = v3.y;
        buffer[j+10] = v3.z;
        buffer[j+11] = 0.0f;
    }
    return buffer;
}

int compileAndLinkShaders(const char* vertexShaderSource, const char* fragmentShaderSource)
{
    // compile and link shader program
    // vertex shader
    int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    // check for shader compile errors
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    // fragment shader
    int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // check for shader compile errors
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    // link shaders
    int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    // check for linking errors
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    return shaderProgram;
}

void createRenderingData(Parser::ParsedScene& scene, unsigned int& VAO, unsigned int& VBO, unsigned int& NBO, unsigned int& EBO, unsigned int& flatVAO, unsigned int& flatVBO, unsigned int& flatNBO, unsigned int& TBO)
{
    // create the vertex array
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    // create the vertex buffer
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, 3 * scene.nb_vertices * sizeof(float), scene.vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // create the normal buffer
    std::vector<float> normals = calculateNormals(scene.vertices, scene.indices);
    glGenBuffers(1, &NBO);
    glBindBuffer(GL_ARRAY_BUFFER, NBO);
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(float), normals.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);

    // create the element buffer
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, scene.indices.size()*sizeof(unsigned int), scene.indices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // create the flat vertex array
    glGenVertexArrays(1, &flatVAO);
    glBindVertexArray(flatVAO);

    // create the flat vertex buffer
    FlatMesh flatMesh = createFlatMesh(scene.vertices, scene.indices);
    glGenBuffers(1, &flatVBO);
    glBindBuffer(GL_ARRAY_BUFFER, flatVBO);
    glBufferData(GL_ARRAY_BUFFER, flatMesh.vertices.size() * sizeof(float), flatMesh.vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // create the flat normal buffer
    glGenBuffers(1, &flatNBO);
    glBindBuffer(GL_ARRAY_BUFFER, flatNBO);
    glBufferData(GL_ARRAY_BUFFER, flatMesh.normals.size() * sizeof(float), flatMesh.normals.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);

    // create the triangle vertices buffer
    std::vector<float> triangleVertices = getTriangleVertices(scene.vertices, scene.indices);
    glGenBuffers(1, &TBO);
    glBindBuffer(GL_TEXTURE_BUFFER, TBO);
    glBufferData(GL_TEXTURE_BUFFER, triangleVertices.size() * sizeof(float), triangleVertices.data(), GL_STATIC_DRAW);

}

static const Parser::ParsedScene* pickScene = nullptr;
static glm::mat4 pickMvp(1.0f);

// picks triangle index, barycentric coordinates, and euclidian coordinates
void pickMousePosition(double mouseX, double mouseY)
{
    if (!pickScene) {
        return;
    }

    const int width = pickScene->width;
    const int height = pickScene->height;

    // check if width and height are valid
    if (width <= 0 || height <= 0) {
        return;
    }

    // convert mouse position to floats and to have 0,0 at the bottom left
    const float mx = static_cast<float>(mouseX);
    const float my = static_cast<float>(height - 1) - static_cast<float>(mouseY);

    int closestTri = -1;
    float closestZNdc = std::numeric_limits<float>::infinity();
    glm::vec3 closestBary(0.0f);
    glm::vec3 closestPos(0.0f);

    const float eps = 0.00001f;
    const glm::vec2 p(mx, my);

    // loop through all triangles
    for (int t = 0; t < pickScene->nb_triangles; t++) {
        // get indices of triangle
        const unsigned i0 = pickScene->indices[static_cast<size_t>(t) * 3];
        const unsigned i1 = pickScene->indices[static_cast<size_t>(t) * 3 + 1];
        const unsigned i2 = pickScene->indices[static_cast<size_t>(t) * 3 + 2];

        // get vertices of triangle
        const glm::vec3 p0(pickScene->vertices[i0 * 3], pickScene->vertices[i0 * 3 + 1], pickScene->vertices[i0 * 3 + 2]);
        const glm::vec3 p1(pickScene->vertices[i1 * 3], pickScene->vertices[i1 * 3 + 1], pickScene->vertices[i1 * 3 + 2]);
        const glm::vec3 p2(pickScene->vertices[i2 * 3], pickScene->vertices[i2 * 3 + 1], pickScene->vertices[i2 * 3 + 2]);

        // apply modelview projection matrix to get clip space coordinates
        const glm::vec4 c0 = pickMvp * glm::vec4(p0, 1.0f);
        const glm::vec4 c1 = pickMvp * glm::vec4(p1, 1.0f);
        const glm::vec4 c2 = pickMvp * glm::vec4(p2, 1.0f);

        // reject if triangle is out of view
        if (c0.w <= 0.0f || c1.w <= 0.0f || c2.w <= 0.0f) {
            continue;
        }

        // transform clip space coordinates to normalized device coordinates
        const glm::vec3 ndc0(c0.x / c0.w, c0.y / c0.w, c0.z / c0.w);
        const glm::vec3 ndc1(c1.x / c1.w, c1.y / c1.w, c1.z / c1.w);
        const glm::vec3 ndc2(c2.x / c2.w, c2.y / c2.w, c2.z / c2.w);

        // transform normalized device coordinates to screen space coordinates ([-1, 1] to [0, width] and [0, height])
        const glm::vec2 a((ndc0.x * 0.5f + 0.5f) * static_cast<float>(width),
                          (ndc0.y * 0.5f + 0.5f) * static_cast<float>(height));
        const glm::vec2 b((ndc1.x * 0.5f + 0.5f) * static_cast<float>(width),
                          (ndc1.y * 0.5f + 0.5f) * static_cast<float>(height));
        const glm::vec2 c((ndc2.x * 0.5f + 0.5f) * static_cast<float>(width),
                          (ndc2.y * 0.5f + 0.5f) * static_cast<float>(height));

        // get denominator of barycentric coordinates
        const float denom = glm::cross(glm::vec3(a - c, 0.0f), glm::vec3(b - c, 0.0f)).z;
        // reject if denominator is too small
        if (std::fabs(denom) < 1e-12f) {
            continue;
        }

        // calculate barycentric coordinates
        const float lam0 = glm::cross(glm::vec3(p - c, 0.0f), glm::vec3(b - c, 0.0f)).z / denom;
        const float lam1 = glm::cross(glm::vec3(a - c, 0.0f), glm::vec3(p - c, 0.0f)).z / denom;
        const float lam2 = 1.0f - lam0 - lam1;

        // reject if barycentric coordinates are negative (represents outside triangle)
        if (lam0 < -eps || lam1 < -eps || lam2 < -eps) {
            continue;
        }

        // calculate z hit
        const float zHit = lam0 * ndc0.z + lam1 * ndc1.z + lam2 * ndc2.z;

        // update closest triangle if z hit is closer
        if (zHit < closestZNdc) {
            closestZNdc = zHit;
            closestTri = t;
            closestBary = glm::vec3(lam0, lam1, lam2);
            closestPos = lam0 * p0 + lam1 * p1 + lam2 * p2;
        }
    }

    // reject if no triangle was found
    if (closestTri < 0) {
        return;
    }

    // print closest triangle index, barycentric coordinates, and euclidean coordinates
    std::cout << std::fixed << std::setprecision(6)
              << closestTri << ' '
              << closestBary.x << ' ' << closestBary.y << ' ' << closestBary.z << ' '
              << closestPos.x << ' ' << closestPos.y << ' ' << closestPos.z << std::endl;
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    (void)mods;
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        pickMousePosition(xpos, ypos);
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS) {
        return;
    }
    pickMousePosition(xpos, ypos);
}

void A2solution::run(const char* filename)
{
    // Initialize GLFW and OpenGL version
    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    // Parse scene from file
    Parser parser;
    Parser::ParsedScene scene = parser.parse(filename);

    // Check if parsed scene is valid
    if (scene.vertices.empty() || scene.nb_vertices == 0) {
        std::cerr << "Parsed file configured incorrectly or parse failed. Terminating program." << std::endl;
        return;
    }

    // Create Window and rendering context using GLFW, resolution is defined by parsed scene
    GLFWwindow* window = glfwCreateWindow(scene.width, scene.height, "Comp371 - Lab 01", NULL, NULL);

    if (window == NULL)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return;
    }
    glfwMakeContextCurrent(window);

    // Initialize GLEW
    glewExperimental = true; // Needed for core profile
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to create GLEW" << std::endl;
        glfwTerminate();
        return;
    }

    // Black background
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);


    // Compile and link shaders here ...
    int phongFlatProgram = compileAndLinkShaders(getBaseVertexShaderSource(), getPhongFlatFragmentShaderSource());
    int circleProgram = compileAndLinkShaders(getBaseVertexShaderSource(), getCircleFragmentShaderSource());
    int voronoiProgram = compileAndLinkShaders(getBaseVertexShaderSource(), getVoronoiFragmentShaderSource());

    int shaderPrograms[NUM_MODES] = {phongFlatProgram, phongFlatProgram, circleProgram, voronoiProgram};
    renderMode currentMode = PHONG;

    unsigned int VAO, VBO, NBO, EBO, flatVAO, flatVBO, flatNBO, TBO;
    
    createRenderingData(scene, VAO, VBO, NBO, EBO, flatVAO, flatVBO, flatNBO, TBO);

    // Create texture buffer used by circle and voronoi shaders
    GLuint texBuffer;
    glGenTextures(1, &texBuffer);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_BUFFER, texBuffer);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, TBO);

    glViewport(0, 0, scene.width, scene.height);

    glm::mat4 modelview = glm::make_mat4(scene.modelview);
    glm::mat4 projection = glm::make_mat4(scene.projection);
    glm::mat4 modelviewProjection = projection * modelview;

    pickScene = &scene;
    pickMvp = modelviewProjection;
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);

    // defaultlighting colors
    glm::vec3 lightColor = glm::vec3(1.0f, 1.0f, 1.0f);

    glm::vec3 defaultAmbient = glm::vec3(0.1f, 0.05f, 0.05f);
    glm::vec3 defaultDiffuse = glm::vec3(1.0f, 0.5f, 0.5f);
    glm::vec3 defaultSpecular = glm::vec3(0.3f, 0.3f, 0.3f);

    // circle shader colors
    glm::vec3 circleAmbient = glm::vec3(0.05f, 0.05f, 0.1f);
    glm::vec3 circleDiffuse = glm::vec3(0.5f, 0.5f, 1.0f);

    // voronoi shader colors
    glm::vec3 voronoiDiffuse1 = glm::vec3(1.0f, 0.5f, 0.5f);
    glm::vec3 voronoiDiffuse2 = glm::vec3(0.5f, 1.0f, 0.5f);
    glm::vec3 voronoiDiffuse3 = glm::vec3(0.5f, 0.5f, 1.0f);
    
    float shininess = 5.0f;

    // Get and set uniform locations for phong flat program
    GLuint phongFlatModelviewLocation = glGetUniformLocation(phongFlatProgram, "modelview");
    GLuint phongFlatModelviewProjectionLocation = glGetUniformLocation(phongFlatProgram, "modelviewProjection");
    GLuint phongFlatLightColorLocation = glGetUniformLocation(phongFlatProgram, "lightColor");
    GLuint phongFlatDefaultAmbientLocation = glGetUniformLocation(phongFlatProgram, "defaultAmbient");
    GLuint phongFlatDefaultDiffuseLocation = glGetUniformLocation(phongFlatProgram, "defaultDiffuse");
    GLuint phongFlatDefaultSpecularLocation = glGetUniformLocation(phongFlatProgram, "defaultSpecular");
    GLuint phongFlatDefaultShininessLocation = glGetUniformLocation(phongFlatProgram, "shininess");

    glUseProgram(phongFlatProgram);
    glUniformMatrix4fv(phongFlatModelviewLocation, 1, GL_FALSE, glm::value_ptr(modelview));
    glUniformMatrix4fv(phongFlatModelviewProjectionLocation, 1, GL_FALSE, glm::value_ptr(modelviewProjection));
    glUniform3fv(phongFlatLightColorLocation, 1, glm::value_ptr(lightColor));
    glUniform3fv(phongFlatDefaultAmbientLocation, 1, glm::value_ptr(defaultAmbient));
    glUniform3fv(phongFlatDefaultDiffuseLocation, 1, glm::value_ptr(defaultDiffuse));
    glUniform3fv(phongFlatDefaultSpecularLocation, 1, glm::value_ptr(defaultSpecular));  
    glUniform1f(phongFlatDefaultShininessLocation, shininess);

    // Get and set uniform locations for circle program
    GLuint circleModelviewLocation = glGetUniformLocation(circleProgram, "modelview");
    GLuint circleModelviewProjectionLocation = glGetUniformLocation(circleProgram, "modelviewProjection");
    GLuint circleLightColorLocation = glGetUniformLocation(circleProgram, "lightColor");
    GLuint circleDefaultAmbientLocation = glGetUniformLocation(circleProgram, "defaultAmbient");
    GLuint circleDefaultDiffuseLocation = glGetUniformLocation(circleProgram, "defaultDiffuse");
    GLuint circleDefaultSpecularLocation = glGetUniformLocation(circleProgram, "defaultSpecular");
    GLuint circleDefaultShininessLocation = glGetUniformLocation(circleProgram, "shininess");
    GLuint circleAmbientLocation = glGetUniformLocation(circleProgram, "circleAmbient");
    GLuint circleDiffuseLocation = glGetUniformLocation(circleProgram, "circleDiffuse");

    glUseProgram(circleProgram);
    glUniformMatrix4fv(circleModelviewLocation, 1, GL_FALSE, glm::value_ptr(modelview));
    glUniformMatrix4fv(circleModelviewProjectionLocation, 1, GL_FALSE, glm::value_ptr(modelviewProjection));
    glUniform3fv(circleLightColorLocation, 1, glm::value_ptr(lightColor));
    glUniform3fv(circleDefaultAmbientLocation, 1, glm::value_ptr(defaultAmbient));
    glUniform3fv(circleDefaultDiffuseLocation, 1, glm::value_ptr(defaultDiffuse));
    glUniform3fv(circleDefaultSpecularLocation, 1, glm::value_ptr(defaultSpecular));
    glUniform1f(circleDefaultShininessLocation, shininess);
    glUniform3fv(circleAmbientLocation, 1, glm::value_ptr(circleAmbient));
    glUniform3fv(circleDiffuseLocation, 1, glm::value_ptr(circleDiffuse));
    glUniform1i(glGetUniformLocation(circleProgram, "triangleBuffer"), 0);

    // Get and set uniform locations for voronoi program
    GLuint voronoiModelviewLocation = glGetUniformLocation(voronoiProgram, "modelview");
    GLuint voronoiModelviewProjectionLocation = glGetUniformLocation(voronoiProgram, "modelviewProjection");
    GLuint voronoiLightColorLocation = glGetUniformLocation(voronoiProgram, "lightColor");
    GLuint voronoiDefaultAmbientLocation = glGetUniformLocation(voronoiProgram, "defaultAmbient");
    GLuint voronoiDefaultSpecularLocation = glGetUniformLocation(voronoiProgram, "defaultSpecular");
    GLuint voronoiDefaultShininessLocation = glGetUniformLocation(voronoiProgram, "shininess");
    GLuint voronoiDiffuse1Location = glGetUniformLocation(voronoiProgram, "voronoiDiffuse1");
    GLuint voronoiDiffuse2Location = glGetUniformLocation(voronoiProgram, "voronoiDiffuse2");
    GLuint voronoiDiffuse3Location = glGetUniformLocation(voronoiProgram, "voronoiDiffuse3");

    glUseProgram(voronoiProgram);
    glUniformMatrix4fv(voronoiModelviewLocation, 1, GL_FALSE, glm::value_ptr(modelview));
    glUniformMatrix4fv(voronoiModelviewProjectionLocation, 1, GL_FALSE, glm::value_ptr(modelviewProjection));
    glUniform3fv(voronoiLightColorLocation, 1, glm::value_ptr(lightColor));
    glUniform3fv(voronoiDefaultAmbientLocation, 1, glm::value_ptr(defaultAmbient));
    glUniform3fv(voronoiDiffuse1Location, 1, glm::value_ptr(voronoiDiffuse1));
    glUniform3fv(voronoiDiffuse2Location, 1, glm::value_ptr(voronoiDiffuse2));
    glUniform3fv(voronoiDiffuse3Location, 1, glm::value_ptr(voronoiDiffuse3));
    glUniform3fv(voronoiDefaultSpecularLocation, 1, glm::value_ptr(defaultSpecular));
    glUniform1f(voronoiDefaultShininessLocation, shininess);
    glUniform1i(glGetUniformLocation(voronoiProgram, "triangleBuffer"), 0);

    // Enable depth testing
    glEnable(GL_DEPTH_TEST);

    bool sKeyWasPressed = false;
    bool wKeyWasPressed = false;
    bool wireframeMode = false;

    // Entering Main Loop
    while(!glfwWindowShouldClose(window))
    {
        // Each frame, reset color of each pixel to glClearColor
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int shaderProgram = shaderPrograms[currentMode];
        glUseProgram(shaderProgram);
       
        glBindVertexArray(VAO); // seeing as we only have a single VAO there's no need to bind it every time, but we'll do so to keep things a bit more organized

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

        if (currentMode == FLAT) {
            glBindVertexArray(flatVAO);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
            glDrawArrays(GL_TRIANGLES, 0, scene.nb_triangles * 3);
        }
        else {
            glBindVertexArray(VAO);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
            glDrawElements(GL_TRIANGLES, scene.nb_triangles * 3, GL_UNSIGNED_INT, 0);
        }
        
        glfwSwapBuffers(window);

        // Detect inputs
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        // Cycle through rendering modes
        bool sKeyPressed = (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS);
        if (sKeyPressed && !sKeyWasPressed) {
            currentMode = static_cast<renderMode>((currentMode + 1) % NUM_MODES);
        }
        sKeyWasPressed = sKeyPressed;

        // Toggle wireframe mode
        bool wKeyPressed = (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS);
        if (wKeyPressed && !wKeyWasPressed) {
            wireframeMode = !wireframeMode;
            if (wireframeMode) {
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            } else {
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            }
        }
        wKeyWasPressed = wKeyPressed;
    }

    // Free up memory
    glDeleteVertexArrays(1, &VAO);
    glDeleteVertexArrays(1, &flatVAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &NBO);
    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &TBO);
    glDeleteBuffers(1, &flatVBO);
    glDeleteBuffers(1, &flatNBO);
    glDeleteTextures(1, &texBuffer);
    glDeleteProgram(phongFlatProgram);
    glDeleteProgram(circleProgram);
    glDeleteProgram(voronoiProgram);

    pickScene = nullptr;

    // Shutdown GLFW
    glfwTerminate();
}





