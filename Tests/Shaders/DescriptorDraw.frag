#version 450

layout(set = 0, binding = 0) uniform Constants {
    vec4 tint;
};
layout(set = 0, binding = 1) uniform sampler imageSampler;
layout(set = 0, binding = 2) uniform texture2D imageTexture;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 color;

void main() {
    color = texture(sampler2D(imageTexture, imageSampler), uv) * tint;
}
