#version 450
// The native stage renderer's surfaces (native.vert): the model's own texture, lit by the sun and the sky.
// Step 2 of route B: sun (direction, colour), a sky and ground light by the normal's height, the vertex shade
// (baked ambient occlusion from the cooker), alpha-tested leaves. Shadows, ambient occlusion on screen and normal
// maps come in step 4.
layout(location = 0) in vec3 vNrm;
layout(location = 1) in vec2 vUv;
layout(location = 2) in vec4 vCol;
layout(location = 3) in vec3 vPos;
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outAux;
layout(depth_less) out float gl_FragDepth;
layout(set = 2, binding = 0) uniform sampler2D tex;
layout(set = 3, binding = 0) uniform F {
    vec4 sunDir;   // xyz: towards the sun (y DOWN as the game's: a sun above has y < 0); w: exposure
    vec4 sunCol;   // rgb, w: strength
    vec4 skyCol;   // rgb: light from above, w: strength
    vec4 gndCol;   // rgb: light from below (bounced), w: depth steps (as gs.frag's extra.x; 0 = none)
} f;
void main() {
    vec4 t = texture(tex, vUv);
    if (t.a < 0.5) discard;
    vec3 n = normalize(gl_FrontFacing ? vNrm : -vNrm);
    // (a face seen from behind: its normal turned towards the eye, so a single-sided leaf is lit on both sides)
    float up = clamp(-n.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 amb = mix(f.gndCol.rgb, f.skyCol.rgb, up) * f.skyCol.w;
    float sun = max(dot(n, normalize(f.sunDir.xyz)), 0.0);
    vec3 light = amb + f.sunCol.rgb * f.sunCol.w * sun;
    vec3 rgb = t.rgb * vCol.rgb * light * f.sunDir.w;
    // the whole-number depth of gs.frag, so the fighters' "greater or equal" test meets the map as it met the stage
    if (f.gndCol.w > 0.0 && f.gndCol.w < 2.0e7) {
        float zn = floor(gl_FragCoord.z * f.gndCol.w), zq = zn / f.gndCol.w;
        gl_FragDepth = zq > gl_FragCoord.z ? (zn - 1.0) / f.gndCol.w : zq;
    } else {
        gl_FragDepth = gl_FragCoord.z;
    }
    outColor = vec4(clamp(rgb, 0.0, 1.0), 1.0);
    outAux = vec4(128.0 / 255.0, 0.0, 0.0, 1.0); // the alpha byte an opaque stage pixel has (0x80)
}
