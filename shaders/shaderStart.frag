#version 410 core

// ----------------------------------------------------------------------------------
// --- SECȚIUNEA 1: VARIABILE DE INTRARE (DIN VERTEX SHADER) ---
// ----------------------------------------------------------------------------------
in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;
in vec4 fragPosLightSpace; // Coordonate pentru Shadow Map

// ----------------------------------------------------------------------------------
// --- SECȚIUNEA 2: VARIABILE DE IEȘIRE (CULOAREA FINALĂ) ---
// ----------------------------------------------------------------------------------
out vec4 fColor;

// ----------------------------------------------------------------------------------
// --- SECȚIUNEA 3: UNIFORME (CONTROL DIN C++) ---
// ----------------------------------------------------------------------------------

// A. Texturi
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D shadowMap;

// B. Lumina Direcțională (Soarele)
uniform vec3 lightDir; 
uniform vec3 lightColor;

// C. Lumina Punctiformă (Becul/Focul)
uniform vec3 pointLightPos;
uniform vec3 pointLightColor;

// D. Lumina Spot (Lanterna)
uniform int spotLightInit; // 1 = On, 0 = Off

// E. Control Efecte Atmosferice
uniform int fogInit; // 1 = On, 0 = Off

// ----------------------------------------------------------------------------------
// --- SECȚIUNEA 4: VARIABILE GLOBALE & CONSTANTE ILUMINARE ---
// ----------------------------------------------------------------------------------

// Proprietăți Material (Global)
float ambientStrength = 0.2f;
float specularStrength = 0.5f;
float shininess = 32.0f;

// Constante pentru Atenuare (Lumina Punctiformă)
float constant = 1.0f;
float linear = 0.09f;
float quadratic = 0.032f;

// Variabile globale pentru cumularea luminii
// Acestea sunt modificate de fiecare funcție (computeDirLight, computeSpotLight, etc.)
vec3 ambientSum = vec3(0.0f);
vec3 diffuseSum = vec3(0.0f);
vec3 specularSum = vec3(0.0f);

// ----------------------------------------------------------------------------------
// --- SECȚIUNEA 5: FUNCȚII PENTRU LUMINI ---
// ----------------------------------------------------------------------------------

// 5.1 Lumina Direcțională (Soarele)
void computeDirLight()
{
    vec3 cameraPosEye = vec3(0.0f); // În View Space, camera e la (0,0,0)
    vec3 normalEye = normalize(fNormal);
    vec3 lightDirN = normalize(lightDir);
    vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz);

    // Ambient
    ambientSum += ambientStrength * lightColor;
    
    // Diffuse
    float diff = max(dot(normalEye, lightDirN), 0.0f);
    diffuseSum += diff * lightColor;
    
    // Specular
    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float spec = pow(max(dot(viewDirN, reflectDir), 0.0f), shininess);
    specularSum += specularStrength * spec * lightColor;
}

// 5.2 Lumina Punctiformă (Becul)
void computePointLight()
{
    vec3 cameraPosEye = vec3(0.0f);
    vec3 normalEye = normalize(fNormal);
    vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz);
    vec3 lightDirN = normalize(pointLightPos - fPosEye.xyz);
    
    // Calculăm distanța și atenuarea
    float distance = length(pointLightPos - fPosEye.xyz);
    float attenuation = 1.0 / (constant + linear * distance + quadratic * (distance * distance));

    // Adăugăm contribuția atenuată la sumele globale
    ambientSum += (ambientStrength * pointLightColor) * attenuation;
    
    float diff = max(dot(normalEye, lightDirN), 0.0f);
    diffuseSum += (diff * pointLightColor) * attenuation;

    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float spec = pow(max(dot(viewDirN, reflectDir), 0.0f), shininess);
    specularSum += (specularStrength * spec * pointLightColor) * attenuation;
}

// 5.3 Lumina Spot (Lanterna - Versiunea Puternică)
void computeSpotLight()
{
    vec3 lightPos = vec3(0.0f); // Poziția camerei
    vec3 spotDir = vec3(0.0f, 0.0f, -1.0f); // Direcția înainte
    
    // Culoare "Over-bright" pentru a bate la distanță
    vec3 color = vec3(20.0f, 20.0f, 20.0f); 

    vec3 normalEye = normalize(fNormal);
    vec3 lightDirN = normalize(lightPos - fPosEye.xyz);
    float distance = length(lightPos - fPosEye.xyz);
    
    // Atenuare foarte slabă (pentru distanțe lungi)
    float att = 1.0 / (1.0f + 0.002f * distance + 0.00005f * (distance * distance));

    // Unghiuri largi (30 - 45 grade)
    float cutOff = cos(radians(30.0f));      
    float outerCutOff = cos(radians(45.0f)); 

    float theta = dot(-lightDirN, normalize(spotDir));
    float epsilon = cutOff - outerCutOff;
    float intensity = clamp((theta - outerCutOff) / epsilon, 0.0f, 1.0f);

    // Diffuse
    float diff = max(dot(normalEye, lightDirN), 0.0f);
    diffuseSum += (diff * color) * att * intensity;
    
    // Specular
    vec3 viewDirN = normalize(-fPosEye.xyz);
    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float spec = pow(max(dot(viewDirN, reflectDir), 0.0f), shininess);
    specularSum += (specularStrength * spec * color) * att * intensity;
}

// ----------------------------------------------------------------------------------
// --- SECȚIUNEA 6: EFECTE SPECIALE (UMBRĂ & CEAȚĂ) ---
// ----------------------------------------------------------------------------------

// 6.1 Calcul Umbră (Shadow Mapping cu PCF)
float computeShadow()
{
    vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    normalizedCoords = normalizedCoords * 0.5 + 0.5; // Transformare în [0, 1]
    
    if (normalizedCoords.z > 1.0f) return 0.0f; // Dacă e în spatele planului "far"
    
    vec3 normal = normalize(fNormal);
    vec3 lightDirN = normalize(lightDir);
    float bias = max(0.005f * (1.0f - dot(normal, lightDirN)), 0.0005f);

    float shadow = 0.0f;
    vec2 texelSize = 1.0f / textureSize(shadowMap, 0);
    float currentDepth = normalizedCoords.z;

    // PCF Loop (Percentage Closer Filtering) pentru umbre mai soft
    for(int x = -1; x <= 1; ++x)
    {
        for(int y = -1; y <= 1; ++y)
        {
            float pcfDepth = texture(shadowMap, normalizedCoords.xy + vec2(x, y) * texelSize).r;
            shadow += currentDepth - bias > pcfDepth ? 1.0f : 0.0f;
        }
    }
    shadow /= 9.0f;
    return shadow;
}

// 6.2 Calcul Ceață
float computeFog()
{
    float fogDensity = 0.05f; // Cât de groasă e ceața
    float fragmentDistance = length(fPosEye.xyz);
    float fogFactor = exp(-pow(fragmentDistance * fogDensity, 2));
    return clamp(fogFactor, 0.0f, 1.0f);
}

// ----------------------------------------------------------------------------------
// --- SECȚIUNEA 7: FUNCȚIA MAIN ---
// ----------------------------------------------------------------------------------
void main() 
{
    // PASUL 1: Calculăm Lumina Direcțională (Soarele)
    computeDirLight();

    // PASUL 2: Calculăm Umbrele (Doar pentru soare)
    float shadow = computeShadow();

    // Aplicăm umbra doar pe componentele Diffuse și Specular ale Soarelui
    vec3 dirAmbient = ambientSum;
    vec3 dirDiffuse = (1.0f - shadow) * diffuseSum;
    vec3 dirSpecular = (1.0f - shadow) * specularSum;

    // Resetăm sumele globale pentru a calcula luminile locale (care nu au umbre)
    ambientSum = vec3(0.0f); 
    diffuseSum = vec3(0.0f); 
    specularSum = vec3(0.0f);
    
    // PASUL 3: Calculăm Luminile Locale (Point + Spot)
    computePointLight();
    
    if (spotLightInit == 1) {
        computeSpotLight();
    }

    // PASUL 4: Combinăm totul
    // Total = (Soare cu Umbre) + (Lumini Locale fără Umbre)
    vec3 totalAmbient = dirAmbient + ambientSum; 
    vec3 totalDiffuse = dirDiffuse + diffuseSum;
    vec3 totalSpecular = dirSpecular + specularSum;

    // PASUL 5: Aplicăm Texturile
    vec3 texDiffuse = texture(diffuseTexture, fTexCoords).rgb;
    vec3 texSpecular = texture(specularTexture, fTexCoords).rgb;

    vec3 finalColor = min((totalAmbient * texDiffuse) + (totalDiffuse * texDiffuse) + (totalSpecular * texSpecular), 1.0f);

    // PASUL 6: Aplicăm Ceața (dacă este activată)
    if (fogInit == 1)
    {
        float fogFactor = computeFog();
        vec4 fogColor = vec4(0.5f, 0.5f, 0.5f, 1.0f); // Culoarea gri a ceții
        fColor = mix(fogColor, vec4(finalColor, 1.0f), fogFactor);
    }
    else 
    {
        fColor = vec4(finalColor, 1.0f);
    }
}