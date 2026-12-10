#define _CRT_SECURE_NO_WARNINGS

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;


#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/glad.h>

#define FAST_OBJ_IMPLEMENTATION
#include "fast_obj.h"

#define PAR_SHAPES_IMPLEMENTATION
#include "par_shapes.h"




#include <raymath.h>

#include <cassert>
#include <iostream>
#include <vector>
#include "Shader.h"


#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>





void APIENTRY DebugCallback(GLenum source, GLenum type, unsigned int id, GLenum severity, GLsizei length, const char* message, const void* userParam);
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

// Light Class
class Light 
{
     glm::vec3 position; 
     glm::vec3 color; 
     glm::vec3 attenuation =  glm::vec3(1,0,0);

     glm::vec3 ambient; 
     glm::vec3 difuse; 
     glm::vec3 specular; 

public:

     Light(glm::vec3 position, glm::vec3 color)
     {
         this->position = position; 
         this->color = color; 
     }

     Light(glm::vec3 position, glm::vec3 color,glm::vec3 Atennuataion)
     {
         this->position = position;
         this->color = color;
         this->attenuation = Atennuataion; 




     }


     glm::vec3 GetAttenuation() 
     {
         return attenuation;

     }

     glm::vec3 GetPosition() 
     {
         return position; 

     }

     glm::vec3 GetColor()
     {
         return color;

     }

     void SetPosition(glm::vec3 position)
     {
         this->position = position; 


     }
};

glm::vec3 PointLightPositions[] =
{
    { 0.7f, 0.2f, 2.0f }
};












//KEYBOARD CONTROLS
glm::vec3 CameraPos = glm::vec3(0.0f, 0.0f, 3.0f); 
glm::vec3 CameraFront = glm::vec3(0.0f, 0.0f,-1.0f);
glm::vec3 CameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
float CameraSpeed = 2.5f; 

float deltaTime = 0.0f; 
float lastFrame = 0.0f; 

float yaw = -90.0f; 
float pitch = 0.0f; 
float fov = 45.0f; 

bool firstMouse = true; 
float lastX = 800.0f / 2.0f; 
float lastY = 600.0f / 2.0f; 

void mouse_callback(GLFWwindow*window,double XPos, double YPos) 
{
    if (firstMouse)
    {
        lastX = XPos; 
        lastY = YPos; 
        firstMouse = false; 

    }

    float xOffset = XPos - lastX; 
    float yOffset = lastY - YPos; 

    float sensitivity = 0.1f; 
    xOffset *= sensitivity;
    yOffset *= sensitivity; 
    lastX = XPos;
    lastY = YPos; 


    yaw += xOffset; 
    pitch += yOffset; 

    if (pitch > 89.0f)
    {
        pitch = 89.0f; 
        

    }

    if (pitch < -89.0f)
    {
        pitch = -89.0f;


    }

    glm::vec3 front; 
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch)); 
    front.y = sin(glm::radians(pitch)); 
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch)); 
    CameraFront = glm::normalize(front); 

}


enum ShaderVertexAttribute : int
{
    ATTRIBUTE_POSITIONS,
    ATTRIBUTE_NORMALS,
    ATTRIBUTE_TCOORDS
};


struct DrawCall
{
    GLuint shader;
    GLuint vao; 

};





struct App
{
    GLFWwindow* window;
    int object_index;
    int attribute_color;
    int color_space;
};

struct Mesh
{
    std::vector<Vector3> positions;
    std::vector<Vector3> normals;
    std::vector<Vector2> tcoords;
    int index_count;

    GLuint vao;
    GLuint vbo_positions;
    GLuint vbo_normals;
    GLuint vbo_tcoords;
};

void LoadMeshGpu(Mesh* mesh);
void LoadMeshPar(Mesh* mesh, par_shapes_mesh* par);

void LoadMeshObj(Mesh* mesh, const char* path)
{
    fastObjMesh* obj_mesh;
    obj_mesh = fast_obj_read(path);
    
    mesh->index_count = obj_mesh->index_count;
    mesh->positions.resize(mesh->index_count);
    mesh->normals.resize(mesh->index_count);
    mesh->tcoords.resize(mesh->index_count); 

    for (fastObjUInt i = 0; i < mesh->index_count; i++)
    {
        Vector3* obj_positions_buffer = (Vector3*)obj_mesh->positions;
        fastObjUInt obj_position_index = obj_mesh->indices[i].p;
        mesh->positions[i] = obj_positions_buffer[obj_position_index];

        // TODO -- sample normal indices and add them to the mesh's normals buffer
        // TODO -- sample tcoord indices and add them to the mesh's tcoords buffer
    }

    for (fastObjUInt i = 0; i < mesh->index_count; i++)
    {
        Vector3* obj_normals_buffer = (Vector3*)obj_mesh->normals; 
        fastObjUInt obj_normal_index = obj_mesh->indices[i].n;
        mesh->normals[i] = obj_normals_buffer[obj_normal_index];
    }

    for (fastObjUInt i = 0; i < mesh->index_count; i++)
    {
        Vector2* obj_texture_coordinates_buffer = (Vector2*)obj_mesh->texcoords; 
        fastObjUInt obj_text_coords_index = obj_mesh->indices[i].t; 
        mesh->tcoords[i] = obj_texture_coordinates_buffer[obj_text_coords_index]; 

    }
    


    LoadMeshGpu(mesh);
    fast_obj_destroy(obj_mesh);
}




void LoadMeshHemisphere(Mesh* mesh)
{
    par_shapes_mesh* par = par_shapes_create_hemisphere(32, 32);
    par_shapes_translate(par, -0.5f, -0.5f, 0.0f);

    LoadMeshPar(mesh, par);
    LoadMeshGpu(mesh);

    par_shapes_free_mesh(par);
}


// Add a function to load a plane mesh using par_shapes
void LoadMeshPlane(Mesh* mesh) {
    
    const float scale = 4.0f; 
	par_shapes_mesh* par = par_shapes_create_plane(4, 4);// this takes only two paramaters slices AND STACKS
	par_shapes_translate(par, -0.5f, -0.5f, 0.0f);

    const float axis[] = { 1.0f, 0.0f, 0.0f };
	


	par_shapes_rotate(par, -90.0f * DEG2RAD, axis); // Rotate the plane to be flat on the ground
	par_shapes_scale(par, scale, scale, scale); // Scale the plane to be larger
	LoadMeshPar(mesh, par);
	LoadMeshGpu(mesh);
    
	par_shapes_free_mesh(par);
}

void LoadMeshSphere(Mesh* mesh)
{
    par_shapes_mesh* par = par_shapes_create_parametric_sphere(8, 8);

    LoadMeshPar(mesh, par);
    LoadMeshGpu(mesh);

    par_shapes_free_mesh(par);
}

void LoadMeshPar(Mesh* mesh, par_shapes_mesh* par)
{
    mesh->index_count = par->ntriangles * 3;
    mesh->positions.resize(mesh->index_count);
    mesh->normals.resize(mesh->index_count);
    mesh->tcoords.resize(mesh->index_count);

    Vector3* positions = (Vector3*)par->points;
    Vector3* normals = (Vector3*)par->normals;
    Vector2* tcoords = (Vector2*)par->tcoords;
    for (int i = 0; i < mesh->index_count; i++)
    {
        uint16_t index = par->triangles[i];
        Vector3 position = positions[index];
        Vector3 normal = normals[index];
        Vector2 tcoord = tcoords[index];

        mesh->positions[i] = position;
        mesh->normals[i] = normal;
        mesh->tcoords[i] = tcoord;
    }
}

void LoadMeshGpu(Mesh* mesh)
{
    glGenVertexArrays(1, &mesh->vao);
    glGenBuffers(1, &mesh->vbo_positions);
    glGenBuffers(1, &mesh->vbo_normals);
    glGenBuffers(1, &mesh->vbo_tcoords);

    glBindVertexArray(mesh->vao);

    // Note: positions, normals, and tcoords should be identical in size if loaded correctly!
    // Future improvement: optimize with index buffer (glElementArrayBuffer), but probably not cause that's more work 
    // TODO -- Change to assert after A3 late submission expires

    assert(!mesh->positions.empty());
    glBindBuffer(GL_ARRAY_BUFFER, mesh->vbo_positions);
    glVertexAttribPointer(ATTRIBUTE_POSITIONS, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glBufferData(GL_ARRAY_BUFFER, mesh->positions.size() * sizeof(Vector3), mesh->positions.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);

    if (!mesh->normals.empty())
    {
        glBindBuffer(GL_ARRAY_BUFFER, mesh->vbo_normals);
        glVertexAttribPointer(ATTRIBUTE_NORMALS, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glBufferData(GL_ARRAY_BUFFER, mesh->normals.size() * sizeof(Vector3), mesh->normals.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(1);
    }
    else
        printf("Warning: Uploading a mesh without normals to the GPU!\n");
    
    if (!mesh->tcoords.empty())
    {
        glBindBuffer(GL_ARRAY_BUFFER, mesh->vbo_tcoords);
        glVertexAttribPointer(ATTRIBUTE_TCOORDS, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
        glBufferData(GL_ARRAY_BUFFER, mesh->tcoords.size() * sizeof(Vector2), mesh->tcoords.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(2);
    }
    else
        printf("Warning: Uploading a mesh without tcoords to the GPU!\n");
    
    glBindVertexArray(GL_NONE);
}

void UnloadMeshGpu(Mesh* mesh)
{
    glDeleteBuffers(1, &mesh->vbo_positions);
    glDeleteBuffers(1, &mesh->vbo_normals);
    glDeleteBuffers(1, &mesh->vbo_tcoords);
    glDeleteVertexArrays(1, &mesh->vao);
}

















void Init(App* app);

int main()
{
   





    App app{};
    Init(&app);


    //Triangle code///////////////////////////////////////////////////////////////////////////////////////////////////
    DrawCall draw0{};
    Vector3 triangle_positions[] =
    {
        { 0.0f,  0.5f, 0.0f },
        { -0.5f, -0.5f, 0.0f },
        { 0.5f, -0.5f, 1.0f }
    };

    Vector3 triangle_colors[] =
    {
        { 1.0f, 0.0f, 0.0 },
        { 0.0f, 1.0f, 0.0 },
        { 0.0f, 0.0f, 1.0 }
    };

    GLuint triangle_vao = GL_NONE;
    GLuint triangle_positions_vbo = GL_NONE;
    glGenVertexArrays(1, &triangle_vao);
    glGenBuffers(1, &triangle_positions_vbo);

    glBindVertexArray(triangle_vao);
    GLuint triangle_colors_vbo = GL_NONE;
    glGenBuffers(1, &triangle_colors_vbo);

    glBindBuffer(GL_ARRAY_BUFFER, triangle_positions_vbo);      // The following array (vertex) buffer will be described (triangle_positions_vbo):
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);// Index 0, 3 components, float data, no implicit normalization, no stride, no offset
    glBufferData(GL_ARRAY_BUFFER, 3 * sizeof(Vector3), triangle_positions, GL_STATIC_DRAW); // Transfer memory of triangle_positions into currently bound vbo
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, triangle_colors_vbo);         // The following array (vertex) buffer will be described (triangle_colors_vbo):
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);// Index 1, 3 components, float data, no implicit normalization, no stride, no offset
    glBufferData(GL_ARRAY_BUFFER, 3 * sizeof(Vector3), triangle_colors, GL_STATIC_DRAW); // Transfer memory of triangle_colors into currently bound vbo
    glEnableVertexAttribArray(1);

    glBindVertexArray(GL_NONE);                                 // "Stop recording vertex buffer state"

    GLuint vs_shader_triangle = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/a1_triangle.vert");
    GLuint fs_shader_triangle = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/a1_triangle.frag");
    GLuint shader_program_triangle = LoadProgram(vs_shader_triangle, fs_shader_triangle);

    draw0.vao = triangle_vao;
    draw0.shader = shader_program_triangle;

    ///HOOMAN SHADER CODE
    GLuint a1_tri_vert = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/a1_triangle.vert");
    GLuint a1_tri_frag = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/a1_triangle.frag");
    GLuint a1_tri_shader = LoadProgram(a1_tri_vert, a1_tri_frag);

    ///////////////////////////////LINE SHADER //////////////////////////////

    GLuint a2_lines_vert = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/a2_lines.vert");
    GLuint a2_lines_frag = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/a2_lines.frag");
    GLuint a2_lines_shader = LoadProgram(a2_lines_vert, a2_lines_frag);

    // Vertex shaders:
    GLuint vs = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/default.vert");
    GLuint vsLines = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/lines.vert");
    GLuint vsVertexPositionColor = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/vertex_color.vert");
    GLuint vsColorBufferColor = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/buffer_color.vert");

    // Fragment shaders:
    GLuint fsLines = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/lines.frag");
    GLuint fsUniformColor = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/uniform_color.frag");
    GLuint fsVertexColor = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/vertex_color.frag");
    GLuint fsTcoords = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/tcoord_color.frag");
    GLuint fsNormals = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/normal_color.frag");
    GLuint fsTexture = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/texture_color.frag");
    GLuint fsTextureMix = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/texturemix_color.frag");

    // Shader programs:
    GLuint shaderUniformColor = LoadProgram(vs, fsUniformColor);
    GLuint shaderVertexPositionColor = LoadProgram(vsVertexPositionColor, fsVertexColor);
    GLuint shaderVertexBufferColor = LoadProgram(vsColorBufferColor, fsVertexColor);
    GLuint shaderLines = LoadProgram(vsLines, fsLines);
    GLuint shaderTcoords = LoadProgram(vs, fsTcoords);
    GLuint shaderNormals = LoadProgram(vs, fsNormals);
    GLuint shaderTexture = LoadProgram(vs, fsTexture);
    GLuint shaderTextureMix = LoadProgram(vs, fsTextureMix);

    // Add the triangle shaders
    GLuint triangleVs = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/vertex_color.vert");
    GLuint triangleFs = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/vertex_color.frag");
    GLuint shaderTriangle = LoadProgram(triangleVs, triangleFs);



    GLuint lightingVs = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/lighting.vert");
    GLuint lightingFs = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/lighting.frag");
    GLuint shaderLighting = LoadProgram(lightingVs, lightingFs);



    // Add point shader
    GLuint vsPoints = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/points.vert");
    GLuint shaderPoints = LoadProgram(vsPoints, fsVertexColor);



    //Create Textures and load textures to the gpu
    stbi_set_flip_vertically_on_load(true);
    int carWidth, carHeight, carChannels = 0;
    stbi_uc* pixelsCar = stbi_load("assets/textures/shoes-texture.jpg", &carWidth, &carHeight, &carChannels,0); 
    GLuint carTexture = GL_NONE; 
    glGenTextures(1, &carTexture); 
    glBindTexture(GL_TEXTURE_2D, carTexture); 
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, carWidth, carHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, pixelsCar); 
    glGenerateMipmap(GL_TEXTURE_2D); 
    glBindTexture(GL_TEXTURE_2D, GL_NONE);
    free(pixelsCar); 
    pixelsCar = nullptr; 


    int planeWidth, planeHeight, planeChannels = 0;
    stbi_uc* pixelsPlane = stbi_load("assets/textures/white_plane_text.png", &planeWidth, &planeHeight, &planeChannels, 0);
    GLuint planeTexture = GL_NONE;
    glGenTextures(1, &planeTexture);
    glBindTexture(GL_TEXTURE_2D, planeTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, planeWidth, planeHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, pixelsPlane);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, GL_NONE);
    free(pixelsPlane);
    pixelsPlane = nullptr;

    
    



    /*stbi_set_flip_vertically_on_load(true);
    int w, h, ch;
    stbi_uc* pixels = stbi_load("assets/textures/shoes-texture.jpg", &w, &h, &ch, 3); // force 3 channels
    if (!pixels) { printf("Failed to load texture: %s\n", stbi_failure_reason()); }

    GLuint carTexture = GL_NONE;
    glGenTextures(1, &carTexture);
    glBindTexture(GL_TEXTURE_2D, carTexture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);   // needed when width*3 isn't a multiple of 4
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    stbi_image_free(pixels);*/






    ///////////////////////






    //Triangle code///////////////////////////////////////////////////////////////////////////////////////////////////



    














    


    int width, height;
    glfwGetWindowSize(app.window, &width, &height);

    glm::mat4 view = glm::lookAt(CameraPos, CameraPos + CameraFront, CameraUp);
    glm::mat4 proj = glm::perspective(glm::radians(fov), width / (float)height, 0.1f, 100.0f);
    glm::mat4 world = glm::mat4(1.0f);

    Mesh meshes[6];
    LoadMeshHemisphere(&meshes[0]);
    LoadMeshSphere(&meshes[2]);
	LoadMeshPlane(&meshes[5]);
    LoadMeshObj(&meshes[1], "./assets/meshes/shoes.obj");
    

    GLuint vs_shader = LoadShader(GL_VERTEX_SHADER, "./assets/shaders/a3_mesh.vert");
    GLuint fs_shader = LoadShader(GL_FRAGMENT_SHADER, "./assets/shaders/a3_mesh.frag");
    GLuint shader_program = LoadProgram(vs_shader, fs_shader);
    glEnable(GL_DEPTH_TEST);

    glfwSetCursorPosCallback(app.window, mouse_callback);
    glfwSetInputMode(app.window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); 
    while (!glfwWindowShouldClose(app.window))
    {
        app.object_index = 2; 
        float currentFrame = glfwGetTime(); 
        deltaTime = currentFrame - lastFrame; 
        lastFrame = currentFrame; 


        





        static float animate_z = 0.0f;
        view = glm::lookAt(CameraPos, CameraPos + CameraFront, CameraUp);
        glm::mat4 mvp = proj * view * world;




        //OLD CAMERA LOGIC
        /*Matrix world = MatrixRotateY(glfwGetTime() * 100.0f * DEG2RAD) *
            MatrixTranslate(0.0f, 0.0f, 5.0f + (sinf(glfwGetTime()) * 3.0f) * animate_z);
        Matrix view = MatrixLookAt({ 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, Vector3UnitY);
        Matrix proj = MatrixPerspective(PI * 0.5f, (width / (float)height), 0.1, 100.0);
        Matrix mvp = world * view * proj;*/

        //OLD CAMERA LOGIC



        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClearDepth(1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (glfwGetKey(app.window, GLFW_KEY_W) == GLFW_PRESS)
        {
            CameraPos += CameraSpeed * deltaTime * CameraFront;
        }

        if (glfwGetKey(app.window, GLFW_KEY_S) == GLFW_PRESS)
        {
            CameraPos -= CameraSpeed * deltaTime * CameraFront;
        }

        if (glfwGetKey(app.window, GLFW_KEY_A) == GLFW_PRESS) 
        {
            CameraPos -= glm::normalize(glm::cross(CameraFront, CameraUp)) * CameraSpeed * deltaTime; 

        }

        if (glfwGetKey(app.window, GLFW_KEY_D) == GLFW_PRESS)
        {
            CameraPos += glm::normalize(glm::cross(CameraFront, CameraUp)) * CameraSpeed * deltaTime;

        }

        if (glfwGetKey(app.window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        {
            CameraPos += CameraUp * CameraSpeed * deltaTime;

        }

        if (glfwGetKey(app.window, GLFW_KEY_SPACE) == GLFW_PRESS)
        {
            CameraPos -= CameraUp * CameraSpeed * deltaTime;

        }


       

       



      




        if (app.object_index == 0)
        {
            

           

            glUseProgram(shader_program);
            GLint loc_world = glGetUniformLocation(shader_program, "u_world");
            GLint loc_mvp = glGetUniformLocation(shader_program, "u_mvp");
            GLint loc_style = glGetUniformLocation(shader_program, "u_style");
            GLint loc_color_space = glGetUniformLocation(shader_program, "u_color_space");

            glUniformMatrix4fv(loc_world, 1, GL_FALSE, glm::value_ptr(world));
            glUniformMatrix4fv(loc_mvp, 1, GL_FALSE, value_ptr(mvp));
            glUniform1i(loc_style, app.attribute_color);
            glUniform1i(loc_color_space, app.color_space);

            const Mesh& mesh = meshes[0];
            glBindVertexArray(mesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, mesh.index_count);
            app.attribute_color = 1;
        }


        if (app.object_index == 1)
        {
           

           
            glUseProgram(shader_program);
            GLint loc_world = glGetUniformLocation(shader_program, "u_world");
            GLint loc_mvp = glGetUniformLocation(shader_program, "u_mvp");
            GLint loc_style = glGetUniformLocation(shader_program, "u_style");
            GLint loc_color_space = glGetUniformLocation(shader_program, "u_color_space");

            glUniformMatrix4fv(loc_world, 1, GL_FALSE, value_ptr(world));
            glUniformMatrix4fv(loc_mvp, 1, GL_FALSE, value_ptr(mvp));
            glUniform1i(loc_style, app.attribute_color);
            glUniform1i(loc_color_space, app.color_space);

            const Mesh& mesh = meshes[1];
            glBindVertexArray(mesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, mesh.index_count);
            app.attribute_color = 2;

        }



        if (app.object_index == 2)
        {
            glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
            glClearDepth(1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            glUseProgram(shaderLighting);

            GLint viewPosLoc = glGetUniformLocation(shaderLighting, "viewPos"); 
            glUniform3f(viewPosLoc, CameraPos.x, CameraPos.y, CameraPos.z); 


            glUniform1f(glGetUniformLocation(shaderLighting, "material.shininess"), 32.0f); 

            glUniform3f(glGetUniformLocation(shaderLighting, "dirLight.direction"),-0.2f, -1.0f,-0.3f); 

            glUniform3f(glGetUniformLocation(shaderLighting, "dirLight.ambient"), 0.05f, 0.05f, 0.05f);

            glUniform3f(glGetUniformLocation(shaderLighting, "dirLight.diffuse"), 0.4f, 0.4f, 0.4f);

            glUniform3f(glGetUniformLocation(shaderLighting, "dirLight.specular"), 0.5f, 0.5f, 0.5f);


            glUniform3f(glGetUniformLocation(shaderLighting, "pointlights[0].position"), PointLightPositions[0].x, PointLightPositions[0].y, PointLightPositions[0].z);
            glUniform3f(glGetUniformLocation(shaderLighting, "pointlights[0].ambient"), 0.05f, 0.05f, 0.05f);
            glUniform3f(glGetUniformLocation(shaderLighting, "pointlights[0].diffuse"), 0.8f, 0.8f, 0.8f);
            glUniform3f(glGetUniformLocation(shaderLighting, "pointlights[0].specular"), 1.0f, 1.0f, 1.0f);
            glUniform1f(glGetUniformLocation(shaderLighting, "pointlights[0].constant"), 1.0f);
            glUniform1f(glGetUniformLocation(shaderLighting, "pointlights[0].linear"), 0.09f);
            glUniform1f(glGetUniformLocation(shaderLighting, "pointlights[0].quadratic"), 0.032f);

            // spot light
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.position"),CameraPos.x,CameraPos.y,CameraPos.z);
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.direction"), CameraFront.x, CameraFront.y, CameraFront.z);
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.ambient"),0.0f, 0.0f, 0.0f);
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.diffuse"), 1.0f, 1.0f, 1.0f);
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.specular"), 1.0f, 1.0f, 1.0f);
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.specular"), 1.0f);
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.quadratic"), 0.032f);
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.cutOff"),glm::cos(glm::radians(12.5f)));
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.outerCutOff"), glm::cos(glm::radians(15.0f)));

           
            






            GLint lightPosLoc = glGetUniformLocation(shaderLighting, "light.position"); 

            GLint lightSpotDirLight = glGetUniformLocation(shaderLighting, "light.direction");

            GLint lightSpotCutOffLoc = glGetUniformLocation(shaderLighting, "light.cutOff");

            GLint lightSpotOuterCutOffLoc = glGetUniformLocation(shaderLighting, "light.outerCutOff");


            glUniform3f(lightPosLoc, CameraPos.x, CameraPos.y, CameraPos.z); 
            glUniform3f(lightSpotDirLight, CameraFront.x, CameraFront.y, CameraFront.z);
            glUniform1f(lightSpotCutOffLoc, glm::cos(glm::radians(12.5f))); 
            glUniform1f(lightSpotOuterCutOffLoc, glm::cos(glm::radians(17.5f)));

            for (GLuint i = 0; i < 1; i++) 
            {
                

            }
            
            


            
            /*glm::vec3 meshPos = glm::vec3(0.0f, 0.0f, 0.0f);
            float meshScale = 1.0f;
            float t = glfwGetTime();

           
            glUniform1i(glGetUniformLocation(shaderLighting, "unlit"), 0);
            glUniform1i(glGetUniformLocation(shaderLighting, "material.diffuse"), 0);
            glUniform1i(glGetUniformLocation(shaderLighting, "material.specular"), 1);
            glUniform1f(glGetUniformLocation(shaderLighting, "material.shininess"), 32.0f);

            GLint loc_model = glGetUniformLocation(shaderLighting, "model");
            glUniformMatrix4fv(glGetUniformLocation(shaderLighting, "view"), 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(shaderLighting, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
            glUniform3fv(glGetUniformLocation(shaderLighting, "viewPos"), 1, glm::value_ptr(CameraPos));

            
            glm::vec3 dirColor = glm::vec3(0.1f, 0.2f, 0.8f);     
            glm::vec3 dirFrom = glm::vec3(-5.0f, 6.0f, 5.0f);     
            glm::vec3 dirDir = glm::normalize(meshPos - dirFrom);
            glUniform3fv(glGetUniformLocation(shaderLighting, "dirLight.direction"), 1, glm::value_ptr(dirDir));
            glUniform3fv(glGetUniformLocation(shaderLighting, "dirLight.ambient"), 1, glm::value_ptr(dirColor * 0.40f));
            glUniform3fv(glGetUniformLocation(shaderLighting, "dirLight.diffuse"), 1, glm::value_ptr(dirColor * 0.90f));
            glUniform3fv(glGetUniformLocation(shaderLighting, "dirLight.specular"), 1, glm::value_ptr(dirColor * 0.50f));

            
            glm::vec3 spotPos = meshPos + glm::vec3(0.0f, 3.0f, 0.0f);
            glUniform3fv(glGetUniformLocation(shaderLighting, "spotLight.position"), 1, glm::value_ptr(spotPos));
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.direction"), 0.0f, -1.0f, 0.0f);
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.cutOff"), cosf(glm::radians(12.0f)));
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.outerCutOff"), cosf(glm::radians(18.0f)));
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.constant"), 1.0f);
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.linear"), 0.05f);
            glUniform1f(glGetUniformLocation(shaderLighting, "spotLight.quadratic"), 0.01f);
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.ambient"), 0.0f, 0.0f, 0.0f);
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.diffuse"), 1.5f, 1.5f, 1.3f);
            glUniform3f(glGetUniformLocation(shaderLighting, "spotLight.specular"), 1.0f, 1.0f, 1.0f);

           
            glm::vec3 pointColor = glm::vec3(1.0f, 0.5f, 0.2f);  
            float orbitRadius = 2.5f;
            float orbitSpeed = 1.0f; 
            glm::vec3 pointPos = meshPos + glm::vec3(cosf(t * orbitSpeed) * orbitRadius,
                1.0f,
                sinf(t * orbitSpeed) * orbitRadius);
            glUniform3fv(glGetUniformLocation(shaderLighting, "pointLights[0].position"), 1, glm::value_ptr(pointPos));
            glUniform1f(glGetUniformLocation(shaderLighting, "pointLights[0].constant"), 1.0f);
            glUniform1f(glGetUniformLocation(shaderLighting, "pointLights[0].linear"), 0.22f);
            glUniform1f(glGetUniformLocation(shaderLighting, "pointLights[0].quadratic"), 0.20f);
            glUniform3f(glGetUniformLocation(shaderLighting, "pointLights[0].ambient"), 0.0f, 0.0f, 0.0f);
            glUniform3fv(glGetUniformLocation(shaderLighting, "pointLights[0].diffuse"), 1, glm::value_ptr(pointColor * 1.5f));
            glUniform3fv(glGetUniformLocation(shaderLighting, "pointLights[0].specular"), 1, glm::value_ptr(pointColor));

           
            glm::mat4 planeModel = glm::scale(glm::mat4(1.0f), glm::vec3(3.0f));
            glUniformMatrix4fv(loc_model, 1, GL_FALSE, glm::value_ptr(planeModel));
            glUniform1f(glGetUniformLocation(shaderLighting, "uvScale"), 4.0f);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, planeTexture);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, planeTexture);
            glBindVertexArray(meshes[5].vao);
            glDrawArrays(GL_TRIANGLES, 0, meshes[5].index_count);

           
            glm::mat4 meshModel = glm::translate(glm::mat4(1.0f), meshPos) *
                glm::scale(glm::mat4(1.0f), glm::vec3(meshScale));
            glUniformMatrix4fv(loc_model, 1, GL_FALSE, glm::value_ptr(meshModel));
            glUniform1f(glGetUniformLocation(shaderLighting, "uvScale"), 1.0f);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, carTexture);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, carTexture);
            glBindVertexArray(meshes[1].vao);
            glDrawArrays(GL_TRIANGLES, 0, meshes[1].index_count);
            */




        }






       
           

       


        





        if (app.object_index == 3)
        {
            static float animate_z = 0.0f;


            
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


            glUseProgram(draw0.shader);
            glBindVertexArray(draw0.vao);
            Matrix m = MatrixTranslate(0.0f, 0.0f, 0.0f);
            GLuint loc = glad_glGetUniformLocation(draw0.shader, "transform");
            GLuint uStyle = glGetUniformLocation(shader_program_triangle, "u_style_choice");
            glUniform1i(uStyle, 0);
            glUniformMatrix4fv(loc, 1, GL_FALSE, value_ptr(mvp));
            glDrawArrays(GL_TRIANGLES, 0, 3);

        }


        if (app.object_index == 4)
        {
            

            glUseProgram(shader_program);

            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            glUseProgram(draw0.shader);
            glBindVertexArray(draw0.vao);
            Matrix m = MatrixTranslate(0.0f, 0.0f, 0.0f);
            GLuint loc = glad_glGetUniformLocation(draw0.shader, "transform");
            GLuint uStyle = glGetUniformLocation(shader_program_triangle, "u_style_choice");
            glUniform1i(uStyle, 1);
            glUniformMatrix4fv(loc, 1, GL_FALSE,value_ptr(mvp));
            glDrawArrays(GL_TRIANGLES, 0, 3);

        }



       




        /*else if (app.object_index < 3) {
            static float animate_z = 0.0f;

            Matrix world = MatrixRotateY(glfwGetTime() * 100.0f * DEG2RAD) *
                MatrixTranslate(0.0f, 0.0f, 5.0f + (sinf(glfwGetTime()) * 3.0f) * animate_z);
            Matrix view = MatrixLookAt({ 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, Vector3UnitY);
            Matrix proj = MatrixPerspective(PI * 0.5f, (width / (float)height), 0.1, 100.0);
            Matrix mvp = world * view * proj;

            glUseProgram(shader_program);

            
            GLint loc_world = glGetUniformLocation(shader_program, "u_world");
            GLint loc_mvp = glGetUniformLocation(shader_program, "u_mvp");
            GLint loc_style = glGetUniformLocation(shader_program, "u_style");
            GLint loc_color_space = glGetUniformLocation(shader_program, "u_color_space");

            glUniformMatrix4fv(loc_world, 1, GL_FALSE, MatrixToFloat(world));
            glUniformMatrix4fv(loc_mvp, 1, GL_FALSE, MatrixToFloat(mvp));
            glUniform1i(loc_style, app.attribute_color);
            glUniform1i(loc_color_space, app.color_space);

            const Mesh& mesh = meshes[app.object_index];
            glBindVertexArray(mesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, mesh.index_count);
            

        }*/






        /*glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClearDepth(1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        static float animate_z = 0.0f;

        Matrix world = MatrixRotateY(glfwGetTime() * 100.0f * DEG2RAD) * MatrixTranslate(0.0f, 0.0f, 5.0f + (sinf(glfwGetTime()) * 3.0f) * animate_z);
        Matrix view = MatrixLookAt({ 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, Vector3UnitY);
        //Matrix proj = MatrixOrtho(-10.0, 10.0, -10.0, 10.0, 0.1, 10.0);                   // 2D projection (objects appear the same size regardless of distance from the camera)
        Matrix proj = MatrixPerspective(PI * 0.5f, (width / (float)height), 0.1, 100.0);    // 3D projection (objects closer to the camera appear bigger)
        Matrix mvp = world * view * proj;

        glUseProgram(shader_program);
        GLint loc_world = glGetUniformLocation(shader_program, "u_world");
        GLint loc_mvp = glGetUniformLocation(shader_program, "u_mvp");
        GLint loc_style = glGetUniformLocation(shader_program, "u_style");
        GLint loc_color_space = glGetUniformLocation(shader_program, "u_color_space");

        glUniformMatrix4fv(loc_world, 1, GL_FALSE, MatrixToFloat(world));
        glUniformMatrix4fv(loc_mvp, 1, GL_FALSE, MatrixToFloat(mvp));
        glUniform1i(loc_style, app.attribute_color);
        glUniform1i(loc_color_space, app.color_space);

        const Mesh& mesh = meshes[app.object_index];
        glBindVertexArray(mesh.vao);

        glDrawArrays(GL_TRIANGLES, 0, mesh.index_count);*/

        glfwSwapBuffers(app.window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    App* app = (App*)glfwGetWindowUserPointer(window);

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    if (key == GLFW_KEY_TAB && action == GLFW_PRESS)
    {
        ++app->object_index %= 5;
    }

    if (key == GLFW_KEY_C && action == GLFW_PRESS)
    {
        ++app->attribute_color %= 3;
    }
    if (key == GLFW_KEY_V && action == GLFW_PRESS)
    {
        ++app->color_space %= 2;
    }

   



}

void Init(App* app)
{
    assert(glfwInit() == GLFW_TRUE);

    // Request certain OpenGL features
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef NDEBUG
    // Don't make a debug context if in release mode
#else
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

    app->window = glfwCreateWindow(1600, 900, "Graphics 1", nullptr, nullptr);
    assert(app->window != nullptr);

    glfwSetWindowUserPointer(app->window, app);
    glfwSetKeyCallback(app->window, KeyCallback);

    glfwMakeContextCurrent(app->window);
    assert(gladLoadGLLoader((GLADloadproc)glfwGetProcAddress) == true);

#ifdef NDEBUG
#else
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(DebugCallback, nullptr);
#endif
}

void APIENTRY DebugCallback(GLenum source, GLenum type, unsigned int id, GLenum severity, GLsizei length, const char* message, const void* userParam)
{
    // ignore non-significant error/warning codes
    if (id == 131169 || id == 131185 || id == 131218 || id == 131204) return;

    std::cout << "---------------" << std::endl;
    std::cout << "Debug message (" << id << "): " << message << std::endl;

    switch (source)
    {
    case GL_DEBUG_SOURCE_API:             std::cout << "Source: API"; break;
    case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   std::cout << "Source: Window System"; break;
    case GL_DEBUG_SOURCE_SHADER_COMPILER: std::cout << "Source: Shader Compiler"; break;
    case GL_DEBUG_SOURCE_THIRD_PARTY:     std::cout << "Source: Third Party"; break;
    case GL_DEBUG_SOURCE_APPLICATION:     std::cout << "Source: Application"; break;
    case GL_DEBUG_SOURCE_OTHER:           std::cout << "Source: Other"; break;
    } std::cout << std::endl;

    switch (type)
    {
    case GL_DEBUG_TYPE_ERROR:               std::cout << "Type: Error"; break;
    case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: std::cout << "Type: Deprecated Behaviour"; break;
    case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  std::cout << "Type: Undefined Behaviour"; break;
    case GL_DEBUG_TYPE_PORTABILITY:         std::cout << "Type: Portability"; break;
    case GL_DEBUG_TYPE_PERFORMANCE:         std::cout << "Type: Performance"; break;
    case GL_DEBUG_TYPE_MARKER:              std::cout << "Type: Marker"; break;
    case GL_DEBUG_TYPE_PUSH_GROUP:          std::cout << "Type: Push Group"; break;
    case GL_DEBUG_TYPE_POP_GROUP:           std::cout << "Type: Pop Group"; break;
    case GL_DEBUG_TYPE_OTHER:               std::cout << "Type: Other"; break;
    } std::cout << std::endl;

    switch (severity)
    {
    case GL_DEBUG_SEVERITY_HIGH:         std::cout << "Severity: high"; break;
    case GL_DEBUG_SEVERITY_MEDIUM:       std::cout << "Severity: medium"; break;
    case GL_DEBUG_SEVERITY_LOW:          std::cout << "Severity: low"; break;
    case GL_DEBUG_SEVERITY_NOTIFICATION: std::cout << "Severity: notification"; break;
    } std::cout << std::endl;
    std::cout << std::endl;
}
