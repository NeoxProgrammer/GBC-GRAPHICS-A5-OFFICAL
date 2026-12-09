#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

struct Material {
    sampler2D diffuse;
    sampler2D specular;
    float shininess;
};

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight {
    vec3 position;
    vec3 direction;     // direction the spotlight points (world space)
    float cutOff;       // cos(inner angle)
    float outerCutOff;  // cos(outer angle)
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

#define NR_POINT_LIGHTS 1

uniform Material material;
uniform DirLight dirLight;
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform vec3 viewPos;

uniform float uvScale;     // tiles the texture (used by the ground plane)
uniform bool unlit;        // draw a flat color (used for the light marker sphere)
uniform vec3 unlitColor;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 texDiff, vec3 texSpec)
{
    vec3 lightDir = normalize(-light.direction);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    vec3 ambient  = light.ambient  * texDiff;
    vec3 diffuse  = light.diffuse  * diff * texDiff;
    vec3 specular = light.specular * spec * texSpec;
    return ambient + diffuse + specular;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 texDiff, vec3 texSpec)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    float dist = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    vec3 ambient  = light.ambient  * texDiff;
    vec3 diffuse  = light.diffuse  * diff * texDiff;
    vec3 specular = light.specular * spec * texSpec;
    return (ambient + diffuse + specular) * attenuation;
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 texDiff, vec3 texSpec)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    float dist = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    // soft-edged cone
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    vec3 ambient  = light.ambient * texDiff;
    vec3 diffuse  = light.diffuse  * diff * texDiff;
    vec3 specular = light.specular * spec * texSpec;
    return (ambient + (diffuse + specular) * intensity) * attenuation;
}

void main()
{
    if (unlit)
    {
        FragColor = vec4(unlitColor, 1.0);
        return;
    }

    vec2 uv = TexCoords * uvScale;
    vec3 texDiff = vec3(texture(material.diffuse, uv));
    vec3 texSpec = vec3(texture(material.specular, uv));

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 result = CalcDirLight(dirLight, norm, viewDir, texDiff, texSpec);
    for (int i = 0; i < NR_POINT_LIGHTS; i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir, texDiff, texSpec);
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir, texDiff, texSpec);

    FragColor = vec4(result, 1.0);
}