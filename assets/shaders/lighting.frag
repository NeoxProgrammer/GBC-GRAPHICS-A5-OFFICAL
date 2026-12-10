
#version 330 core

#define NUMBER_OF_POINTLIGHTS 1

struct Material
{
    sampler2D diffuse;
    sampler2D specular;
    float shininess;
};

struct DirLight
{
    vec3 direction;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight
{
    vec3 position;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;

    float constant;
    float linear;
    float quadratic;
};

struct SpotLight
{
    vec3 position;
    vec3 direction;

    float cutOff;
    float outerCutOff;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;

    float constant;
    float linear;
    float quadratic;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

out vec4 color;

uniform vec3 viewPos;

uniform Material material;
uniform DirLight dirLight;
uniform SpotLight spotLight;
uniform PointLight pointLights[NUMBER_OF_POINTLIGHTS];

vec3 CalculateDirLight(DirLight light, vec3 normal, vec3 viewDir);

vec3 CalculatePointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir);

vec3 CalculateSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir);


void main()
{
    vec3 norm = normalize(Normal);

    vec3 viewDir = normalize(viewPos - FragPos);

    // Directional light
    vec3 result = CalculateDirLight(dirLight, norm, viewDir);

    // Point lights
    for (int i = 0; i < NUMBER_OF_POINTLIGHTS; i++)
    {
        result += CalculatePointLight(pointLights[i], norm, FragPos, viewDir);
    }

    // Spotlight
    result += CalculateSpotLight(spotLight, norm, FragPos, viewDir);

    color = vec4(result, 1.0);
}




vec3 CalculateDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);

    float diff = max(dot(normal, lightDir), 0.0);

    vec3 reflectDir = reflect(-lightDir, normal);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    vec3 diffuseTexture = texture(material.diffuse, TexCoords).rgb;
    vec3 specularTexture = texture(material.specular, TexCoords).rgb;

    vec3 ambient = light.ambient * diffuseTexture;

    vec3 diffuse = light.diffuse * diff * diffuseTexture;

    vec3 specular = light.specular * spec * specularTexture;

    return ambient + diffuse + specular;
}




vec3 CalculatePointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);

    float diff = max(dot(normal, lightDir), 0.0);

    vec3 reflectDir = reflect(-lightDir, normal);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    float distance = length(light.position - fragPos);

    float attenuation = 1.0 / (
        light.constant +
        light.linear * distance +
        light.quadratic * (distance * distance)
    );

    vec3 diffuseTexture = texture(material.diffuse, TexCoords).rgb;
    vec3 specularTexture = texture(material.specular, TexCoords).rgb;

    vec3 ambient = light.ambient * diffuseTexture;

    vec3 diffuse = light.diffuse * diff * diffuseTexture;

    vec3 specular = light.specular * spec * specularTexture;

    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;

    return ambient + diffuse + specular;
}




vec3 CalculateSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);

    float diff = max(dot(normal, lightDir), 0.0);

    vec3 reflectDir = reflect(-lightDir, normal);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    float distance = length(light.position - fragPos);

    float attenuation = 1.0 / (
        light.constant +
        light.linear * distance +
        light.quadratic * (distance * distance)
    );

    float theta = dot(lightDir, normalize(-light.direction));

    float epsilon = light.cutOff - light.outerCutOff;

    float intensity = clamp(
        (theta - light.outerCutOff) / epsilon,
        0.0,
        1.0
    );

    vec3 diffuseTexture = texture(material.diffuse, TexCoords).rgb;
    vec3 specularTexture = texture(material.specular, TexCoords).rgb;

    vec3 ambient = light.ambient * diffuseTexture;

    vec3 diffuse = light.diffuse * diff * diffuseTexture;

    vec3 specular = light.specular * spec * specularTexture;

    ambient *= attenuation;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;

    return ambient + diffuse + specular;
}
