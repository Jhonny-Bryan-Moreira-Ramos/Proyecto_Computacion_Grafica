#version 330 core
out vec4 FragColor;

in vec2 TexCoords;
in vec3 FragPos;  
in vec3 Normal;   

// Light Maps
uniform sampler2D texture_diffuse1; // Textura base
uniform sampler2D lightMap; // Light Map para ciertas lámparas
uniform bool useLightMap; // Bandera para activar o desactivar el Light Map
//uniform sampler2D texture_diffuse1;
uniform sampler2D piso; 

// Point Lights (máximo 4 para optimizar)
struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
};
#define NR_POINT_LIGHTS 47
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform int numPointLights;

// Flash Light (simulación de linterna)
struct FlashLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    vec3 color;
    float intensity;
};
uniform FlashLight flashLight;
uniform bool useFlashLight;

// Material y luces
uniform vec3 viewPos;
uniform bool enableLighting; // Para alternar iluminación

void main()
{    
    FragColor = texture(piso, TexCoord);
    vec4 baseColor = texture(texture_diffuse1, TexCoords);

    // Light Map (Si está activo, lo aplicamos)
    if (useLightMap) {
        vec4 lightColor = texture(lightMap, TexCoords);
        FragColor = baseColor * lightColor; // Multiplica la textura por el light map
        return;
    }

    vec3 resultColor = baseColor.rgb;

    if (enableLighting) {
        vec3 normal = normalize(Normal);
        vec3 viewDir = normalize(viewPos - FragPos);
        
        // Limitar el alcance de las Point Lights
        float maxDistance = 15.0; // Alcance máximo para todas las luces puntuales

        // Procesar Point Lights
        for (int i = 0; i < numPointLights; i++) {
            vec3 lightDir = normalize(pointLights[i].position - FragPos);
            float distance = length(pointLights[i].position - FragPos); // Distancia entre la luz y el fragmento

            if (distance < maxDistance) { // Sólo iluminar dentro del rango
                float diff = max(dot(normal, lightDir), 0.0);
                vec3 diffuse = diff * pointLights[i].color * pointLights[i].intensity;

                // Atenuación simple basada en la distancia
                float attenuation = 1.0 - (distance / maxDistance);
                resultColor += diffuse * attenuation;
            }
        }

        // Procesar Flash Light
        if (useFlashLight) {
            vec3 lightDir = normalize(flashLight.position - FragPos);
            float theta = dot(lightDir, normalize(-flashLight.direction));
            float epsilon = flashLight.cutOff - flashLight.outerCutOff;
            float intensity = clamp((theta - flashLight.outerCutOff) / epsilon, 0.0, 1.0);
            resultColor += intensity * flashLight.color * flashLight.intensity;
        }
    }

    FragColor = vec4(resultColor, 1.0);
}
