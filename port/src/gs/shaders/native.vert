#version 450
// The native stage renderer (route B, native_stage.c): a map's own meshes, kept on the graphics card, through the
// stage's camera. Same transform and the same whole-number depth rule as vertex program 4 (vu4.vert), so the map
// lines up with the fighters, the effects and the rest of the stage exactly as the PS2 stage did.
// Vertices (32 bytes): position in metres (x east, y DOWN as the game's, z south), normal, uv, colour.
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec4 inNrm;   // short4 normalised
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inCol;   // ubyte4 normalised: baked shade (rgb) and alpha
layout(location = 4) in vec2 inUv2;   // map version 3: where in the light picture of every surface (shade alpha 192)
layout(location = 0) out vec3 vNrm;
layout(location = 1) out vec2 vUv;
layout(location = 2) out vec4 vCol;
layout(location = 3) out vec3 vPos;
layout(location = 4) out vec2 vUv2;
layout(set = 1, binding = 0) uniform U {
    mat4 screen;  // program 4's screen matrix (VU memory 0..3)
    vec4 misc;    // x, y: XYOFFSET in pixels, z: depth maximum (as vu4.vert)
    vec4 target;  // as vu4.vert
    vec4 scale;   // x: game units per metre of the file
} u;
void main() {
    vec4 s = u.screen * vec4(inPos * u.scale.x, 1.0);
    vec2 half_ = u.target.y > 0.0 ? u.target.yz : vec2(512.0);
    float tx = half_.x * (u.target.x > 0.0 ? u.target.x : 1.0), ty = half_.y * (u.target.x > 0.0 ? u.target.x : 1.0);
    gl_Position = vec4((s.x - u.misc.x * s.w) / tx - s.w, s.w - (s.y - u.misc.y * s.w) / ty, s.z / abs(u.misc.z), s.w);
    if (s.w > 0.0 && u.misc.z > 0.0) gl_Position.z = (floor(s.z / s.w) + 0.5) / u.misc.z * s.w;
    vNrm = inNrm.xyz;
    vUv = inUv;
    vCol = inCol;
    vPos = inPos;
    vUv2 = inUv2;
}
