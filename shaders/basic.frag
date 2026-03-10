#version 330 core
in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vLitColor;

uniform vec3 uBaseColor;
uniform vec3 uLightPos;
uniform vec3 uLightColor;
uniform vec3 uViewPos;
uniform float uAmbientIntensity;
uniform float uLinearAttenuation;
uniform float uQuadraticAttenuation;
uniform float uSpecularStrength;
uniform float uShininess;
uniform int uLightingModel;
uniform int uShadingMode;
uniform int uToonLevels;
uniform int uUseUnlitColor;

out vec4 FragColor;

float computeSpecular(vec3 normal, vec3 lightDir, vec3 viewDir)
{
    if (uLightingModel == 1)
    {
        vec3 reflectDir = reflect(-lightDir, normal);
        return pow(max(dot(viewDir, reflectDir), 0.0), uShininess);
    }

    vec3 halfwayDir = normalize(lightDir + viewDir);
    return pow(max(dot(normal, halfwayDir), 0.0), uShininess);
}

vec3 evaluateLighting(vec3 worldPos, vec3 normal)
{
    vec3 lightVector = uLightPos - worldPos;
    float distanceToLight = length(lightVector);
    vec3 lightDir = normalize(lightVector);
    vec3 viewDir = normalize(uViewPos - worldPos);
    float attenuation = 1.0 / (1.0 + uLinearAttenuation * distanceToLight + uQuadraticAttenuation * distanceToLight * distanceToLight);
    float diffuse = max(dot(normal, lightDir), 0.0);
    vec3 ambient = uAmbientIntensity * uBaseColor;

    if (uLightingModel == 3)
    {
        float toonBands = max(float(uToonLevels), 2.0);
        float quantizedDiffuse = floor(diffuse * toonBands) / (toonBands - 1.0);
        float rim = pow(1.0 - max(dot(normal, viewDir), 0.0), 2.0);
        vec3 toonDiffuse = quantizedDiffuse * uBaseColor * uLightColor;
        vec3 outline = step(0.35, rim) * vec3(0.08);
        return ambient + attenuation * toonDiffuse - outline;
    }

    vec3 diffuseTerm = diffuse * uBaseColor * uLightColor;
    if (uLightingModel == 0)
    {
        return ambient + attenuation * diffuseTerm;
    }

    float specular = computeSpecular(normal, lightDir, viewDir);
    vec3 specularTerm = uSpecularStrength * specular * uLightColor;
    return ambient + attenuation * (diffuseTerm + specularTerm);
}

void main()
{
    if (uUseUnlitColor == 1)
    {
        FragColor = vec4(uBaseColor, 1.0);
        return;
    }

    vec3 finalColor = uShadingMode == 0 ? vLitColor : evaluateLighting(vWorldPos, normalize(vNormal));
    FragColor = vec4(clamp(finalColor, 0.0, 1.0), 1.0);
}
