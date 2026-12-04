#version 330

in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 fragPosition;
in vec3 fragNormal;

uniform sampler2D texture0;
uniform vec4 colDiffuse;

uniform vec3 uViewPos;
uniform vec3 uFlashPos;
uniform vec3 uFlashDir;
uniform float uFlashActive;
uniform vec3 uMonsterPos;
uniform float uMonsterGlow;
uniform vec4 uFogColor;
uniform float uFogDensity;
uniform float uEyeVision;
uniform float uAmbientLevel;

out vec4 finalColor;

void main()
{
    vec4 texelColor = texture(texture0, fragTexCoord) * colDiffuse;
    vec3 normal = normalize(fragNormal);

    // Base moonlight ambient visibility so rooms and doorways remain readable.
    vec3 ambientTint = mix(vec3(0.76, 0.84, 1.0), vec3(1.0), clamp(uEyeVision, 0.0, 1.0));
    vec3 litColor = texelColor.rgb * (uAmbientLevel * ambientTint);

    // Close-range soft bounce around player so nearby walls/corners stay readable.
    float playerDist = length(uViewPos - fragPosition);
    float closeGlow = clamp(1.0 - playerDist / 6.0, 0.0, 1.0) * 0.28;
    litColor += texelColor.rgb * closeGlow;

    // Player spotlight cone (flashlight).
    if (uFlashActive > 0.01)
    {
        vec3 toFrag = fragPosition - uFlashPos;
        float dist = length(toFrag);
        vec3 lightDir = (dist > 0.0001) ? (-toFrag / dist) : vec3(0.0, 1.0, 0.0);

        float cosTheta = dot(normalize(uFlashDir), -lightDir);
        float innerCone = cos(radians(18.0));
        float outerCone = cos(radians(36.0));
        float spotFactor = clamp((cosTheta - outerCone) / (innerCone - outerCone), 0.0, 1.0);

        float ndotl = max(dot(normal, lightDir), 0.36);
        float attenuation = 1.0 / (1.0 + 0.03 * dist + 0.008 * dist * dist);

        vec3 warmBeam = vec3(1.0, 0.95, 0.86);
        litColor += texelColor.rgb * warmBeam * (spotFactor * ndotl * attenuation * 2.15 * uFlashActive);
    }

    // Eerie crimson aura emitted around Krasue.
    if (uMonsterGlow > 0.01)
    {
        vec3 toMonster = uMonsterPos - fragPosition;
        float mDist = length(toMonster);
        vec3 mDir = (mDist > 0.0001) ? (toMonster / mDist) : vec3(0.0, 1.0, 0.0);
        float mNdotL = max(dot(normal, mDir), 0.25);
        float mAtten = 1.0 / (1.0 + 0.16 * mDist + 0.08 * mDist * mDist);
        litColor += texelColor.rgb * vec3(1.0, 0.18, 0.22) * (mNdotL * mAtten * uMonsterGlow * 1.6);
    }

    // Eye-Vision ghostly crimson/violet tint shift.
    if (uEyeVision > 0.01)
    {
        float luma = dot(litColor, vec3(0.299, 0.587, 0.114));
        vec3 visionTint = mix(vec3(luma * 0.85, luma * 0.35, luma * 0.95), vec3(0.85, 0.16, 0.30) * (luma + 0.22), 0.45);
        litColor = mix(litColor, visionTint, clamp(uEyeVision, 0.0, 1.0));
    }

    // Exponential distance fog.
    float viewDist = length(uViewPos - fragPosition);
    float fogFactor = exp(-(viewDist * uFogDensity) * (viewDist * uFogDensity));
    fogFactor = clamp(fogFactor, 0.0, 1.0);

    vec3 outRgb = mix(uFogColor.rgb, litColor, fogFactor);
    outRgb = pow(max(outRgb, vec3(0.0)), vec3(1.0 / 1.18));
    finalColor = vec4(outRgb, texelColor.a);
}

