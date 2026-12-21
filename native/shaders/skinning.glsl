#version 330 core

// GPU skeletal skinning reference shader.
// Vertex attributes: position=0, normal=1, bone indices=4, weights=5.
// The application must upload uBones and bind a compatible vertex layout.
#ifndef MO2_MAX_BONES
#define MO2_MAX_BONES 128
#endif

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 4) in uvec4 aBoneIndices;
layout(location = 5) in vec4 aBoneWeights;

uniform mat4 uModel;
uniform mat4 uViewProjection;
uniform mat4 uBones[MO2_MAX_BONES];

out vec3 vWorldNormal;

void main() {
    mat4 skin = mat4(0.0);
    float totalWeight = 0.0;

    for (int i = 0; i < 4; ++i) {
        float weight = aBoneWeights[i];
        uint boneIndex = aBoneIndices[i];
        if (weight > 0.0 && boneIndex < uint(MO2_MAX_BONES)) {
            skin += uBones[boneIndex] * weight;
            totalWeight += weight;
        }
    }

    if (totalWeight > 0.000001) {
        skin /= totalWeight;
    } else {
        skin = mat4(1.0);
    }

    vec4 localPosition = skin * vec4(aPosition, 1.0);
    vec3 localNormal = mat3(skin) * aNormal;
    vWorldNormal = normalize(mat3(uModel) * localNormal);
    gl_Position = uViewProjection * uModel * localPosition;
}
