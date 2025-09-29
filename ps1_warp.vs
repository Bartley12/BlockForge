#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;

uniform mat4 mvp;
uniform float uSnap; // pixel grid size (e.g. 1.0/240.0)

out vec2 fragTexCoord;

void main() {
    vec4 pos = mvp * vec4(vertexPosition, 1.0);

    // Perspective divide to NDC
    pos.xyz /= pos.w;

    // Snap to pixel grid (simulate affine integer rounding)
    pos.xy = floor(pos.xy / uSnap + 0.5) * uSnap;

    // Reproject
    pos.xyz *= pos.w;

    gl_Position = pos;
    fragTexCoord = vertexTexCoord;
}
