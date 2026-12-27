#version 440

layout(location = 0) in vec3 position;
// core::packNormal (octahedral, 16 bits per axis; 0: degenerate triangle) read as four normalized bytes: integer
// vertex attributes broke drawing on some OpenGL drivers.
layout(location = 1) in vec4 normal;

layout(std140, binding = 0) uniform Uniforms {
    mat4 mvp;
    mat4 modelView;
    vec4 color;
    vec4 info;     // x: object id (for the pick pass), y: 1 = tint overhangs of this item
    vec4 overhang; // xyz: world up in view space, w: cos(threshold)
    vec4 clip;     // x, y: world Z range kept; z: 1 = clip this item; w: 1 = paint back faces as the cut cap
    vec4 zRow;     // world Z = dot(zRow, vec4(position, 1))
    mat4 normalMatrix; // inverse transpose of modelView (upper 3x3)
} u;

layout(location = 0) out vec3 vViewPos;
layout(location = 1) out float vWorldZ;
layout(location = 2) flat out vec4 vViewNormal; // w = 0: none (use screen-space derivatives)

vec3 decodeNormal(vec4 b)
{
    vec4 bytes = floor(b * 255.0 + 0.5);
    vec2 e = (vec2(bytes.x + bytes.y * 256.0, bytes.z + bytes.w * 256.0) - 1.0) / 65534.0 * 2.0 - 1.0;
    vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return normalize(n);
}

void main()
{
    vViewPos = (u.modelView * vec4(position, 1.0)).xyz;
    vWorldZ = dot(u.zRow, vec4(position, 1.0));
    vViewNormal = dot(normal, normal) == 0.0 ? vec4(0.0) : vec4(mat3(u.normalMatrix) * decodeNormal(normal), 1.0);
    gl_Position = u.mvp * vec4(position, 1.0);
}
