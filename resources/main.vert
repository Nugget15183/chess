#version 330 core
layout(location=0) in vec2 aPos;

uniform vec2 uRes;
uniform vec2 uPos;
uniform vec2 uSize;
uniform vec4 uUV;

out vec2 vUV;
out vec2 vLocal;

void main() {
    vec2 pixel = uPos + aPos * uSize;
    gl_Position = vec4(pixel/uRes*2.0f-1.0f, 0.0f, 1.0f);

    vUV = mix(uUV.xy, uUV.zw, aPos);
    vLocal = aPos;
}