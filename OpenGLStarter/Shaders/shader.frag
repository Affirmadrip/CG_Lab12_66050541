#version 330 core

in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;

out vec4 colour;

uniform sampler2D texture1;
uniform vec3 lightColour;
uniform vec3 lightPos;
uniform vec3 viewPos;

vec3 ambientLight()
{
    float ambientStrength = 0.2f;
    return lightColour * ambientStrength;
}

vec3 diffuseLight()
{
    float diffuseStrength = 0.5f;
    vec3 norm     = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);

    float diff = max(dot(norm, lightDir), 0.0f);
    return lightColour * diff * diffuseStrength;
}

vec3 specularLight()
{
    float specularStrength = 0.8f;
    float shininess        = 64.0f;

    vec3 norm      = normalize(Normal);
    vec3 lightDir  = normalize(lightPos - FragPos);
    vec3 viewDir   = normalize(viewPos - FragPos);
    vec3 reflectDir= reflect(-lightDir, norm);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0f), shininess);
    return lightColour * spec * specularStrength;
}

void main()
{
    vec3 lighting = ambientLight() + diffuseLight() + specularLight();
    vec4 texColor = texture(texture1, TexCoord);
    colour = texColor * vec4(lighting, 1.0f);
}
