#version 330 core
layout (location = 0) in vec3 aPos;      // Vertex position from VBO
layout (location = 1) in vec3 aNormal;   // Vertex normal from VBO
layout (location = 2) in vec2 aTexCoords;// Texture coordinates

out vec3 FragPos;  // Output world position to fragment shader
out vec3 Normal;   // Output transformed normal to fragment shader
out vec2 TexCoords;// Output texture coords

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    // 1. Calculate final clip-space position for rendering
    gl_Position = projection * view * model * vec4(aPos, 1.0);

    // 2. Calculate world-space position (needed for point light distance)
    FragPos = vec3(model * vec4(aPos, 1.0));

    // 3. Transform the normal to world space (using inverse-transpose)
    Normal = mat3(transpose(inverse(model))) * aNormal;

    // 4. Pass texture coordinates through unchanged
    TexCoords = aTexCoords;
}