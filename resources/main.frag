#version 330 core

in vec2 vUV;
in vec2 vLocal;

out vec4 FragColor;

uniform vec2 uSize;
uniform sampler2D tex;
uniform bool drawCircle;
uniform bool uSolid;
uniform vec4 uColor;

void main() {
    if(uSolid){
        FragColor = uColor;
        return;
    }
    vec4 col = texture(tex, vUV);

    if(drawCircle){
        float dist = length((vLocal-0.5f)*uSize);

        float radius = 0.12f * min(uSize.x, uSize.y);

        float circ = 1.0f - smoothstep(radius - 1.0f, radius, dist);

        vec3 grey = vec3(0.5f);
        col.rgb = mix(col.rgb, grey, circ);
        col.a = max(col.a, circ - 0.5f);
    }

    FragColor = col;
}