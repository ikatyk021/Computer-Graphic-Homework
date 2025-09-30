#version 330 core

// Data from vertex shader.
in vec3 iPosWorld;
in vec3 iNormalWorld;
in vec2 iTexCoord;

uniform vec3 cameraPos;
uniform sampler2D mapKd;
uniform int mapKdExist;

// Material properties.
uniform vec3 Ka;
uniform vec3 Kd;
uniform vec3 Ks;
uniform float Ns;
// Light data.
uniform vec3 ambientLight;
uniform vec3 dirLightDir;
uniform vec3 dirLightRadiance;
uniform vec3 pointLightPos;
uniform vec3 pointLightIntensity;

uniform vec3 spotLightDir;
uniform vec3 spotLightPos;
uniform vec3 spotLightIntensity;
uniform float FalloffStart;
uniform float TotalWidth;

out vec4 FragColor;

vec3 Diffuse(vec3 Kd, vec3 I, vec3 N, vec3 lightDir)
{
    return Kd * I * max(0, dot(N, lightDir));
}

vec3 Specular( vec3 Ks, float Ns, vec3 I, vec3 lightDir, vec3 N, vec3 viewDir)
{
    //Blinn-Phong
    vec3 vH = normalize(lightDir + viewDir);
    float spec = max(0, dot(N, vH));
    return Ks * I * pow(spec, Ns);
}

void main()
{
    vec3 texColor;
    if(mapKdExist == 1){        //若有mapKd就用mapKd算
        texColor = texture2D(mapKd, iTexCoord).rgb;
    }
    else{       //沒有的話就用Kd算
        texColor = Kd;
    }
    vec3 N = normalize(iNormalWorld);
    vec3 viewDir = normalize(cameraPos - iNormalWorld);
 
    // -------------------------------------------------------------
    // Ambient light.
    vec3 ambient = Ka * ambientLight;
    // -------------------------------------------------------------
    // Directional light.
    vec3 vsLightDir = normalize(-dirLightDir);
    // Diffuse.
    vec3 diffuse = Diffuse(texColor, dirLightRadiance, N, vsLightDir);
    // Specular.
    vec3 specular = Specular(Ks, Ns, dirLightRadiance, vsLightDir, N, viewDir);

    vec3 dirLight = diffuse + specular;
    // -------------------------------------------------------------

    // Point light.
    vsLightDir = normalize(pointLightPos - iPosWorld);
    float distToPointLight = distance(pointLightPos, iPosWorld);
    float attenuationPoint = 1.0f / (distToPointLight * distToPointLight);   //跟距離平方成反比
    vec3 radiance = pointLightIntensity * attenuationPoint;
    // Diffuse.
    diffuse = Diffuse(texColor, radiance, N, vsLightDir);
    // Specular.
    specular = Specular(Ks, Ns, radiance, vsLightDir, N, viewDir);

    vec3 pointLight = diffuse + specular;
    // -------------------------------------------------------------
    
    //Spot Light.
    vec3 wsSpotLightDir = normalize(spotLightPos - iPosWorld);
    float distToSpotLight = distance(spotLightPos, iPosWorld);
    float A = degrees(acos(dot(-normalize(spotLightDir), wsSpotLightDir)));
    float attenuationSpot = clamp((A - TotalWidth) / (FalloffStart - TotalWidth), 0, 1);    //將算出來的東西壓縮在0到1之間
    attenuationSpot /= (distToSpotLight * distToSpotLight);     //跟距離平方成反比
    vec3 spotRadiance = spotLightIntensity * attenuationSpot;

    //Diffuse
    diffuse = Diffuse(texColor, spotRadiance, N, wsSpotLightDir);

    //Specular
    specular = Specular(Ks, Ns, spotRadiance, wsSpotLightDir, N, viewDir);

    vec3 spotLight = diffuse + specular;
    // -------------------------------------------------------------

    vec3 iLightingColor = ambient + dirLight + pointLight + spotLight;
    //vec3 iLightingColor = ambient;
    //vec3 iLightingColor = ambient + dirLight;
    //vec3 iLightingColor = spotLight;

    //FragColor = vec4(N, 1.0);
    FragColor = vec4(iLightingColor, 1.0);
}
