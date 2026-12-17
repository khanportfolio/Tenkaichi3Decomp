#version 450
// The native stage renderer's surfaces (native.vert): the model's own texture, lit by the sun and the sky.
// Step 2 of route B: sun (direction, colour), a sky and ground light by the normal's height, the vertex shade
// (baked ambient occlusion from the cooker), alpha-tested leaves. Shadows, ambient occlusion on screen and normal
// maps come in step 4.
layout(location = 0) in vec3 vNrm;
layout(location = 1) in vec2 vUv;
layout(location = 2) in vec4 vCol;
layout(location = 3) in vec3 vPos;
layout(location = 4) in vec2 vUv2;
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outAux;
layout(depth_less) out float gl_FragDepth;
layout(set = 2, binding = 0) uniform sampler2D tex;
layout(set = 2, binding = 1) uniform sampler2D groundLight; // the ground light picture baked in Blender (top-down)
layout(set = 2, binding = 2) uniform sampler2D surfLight;   // map version 3: every surface's own light, per pixel (vUv2)
layout(set = 2, binding = 3) uniform sampler2D relief;      // the surface's normal map (Blender's Normal Map node), when bake.w >= 2
layout(set = 2, binding = 4) uniform sampler2D skyPic;      // the sky dome's picture (equirect, as native_cook's sky_dome): reflections
layout(set = 3, binding = 0) uniform F {
    vec4 sunDir;   // xyz: towards the sun (y DOWN as the game's: a sun above has y < 0); w: exposure
    vec4 sunCol;   // rgb, w: strength
    vec4 skyCol;   // rgb: light from above, w: strength
    vec4 gndCol;   // rgb: light from below (bounced), w: depth steps (as gs.frag's extra.x; 0 = none)
    vec4 bake;     // x 1: the light is baked (shade = sqrt(light / y)); z 1: Blender's AgX colour curve; w: 1 own sky + 2 relief
    vec4 ground;   // the ground picture's rectangle: x0, z0 (metres), 1 / width, 1 / depth
} f;
layout(set = 3, binding = 1) uniform C {
    vec4 cam;      // xyz: the camera, metres of the map (game axes, y down); w: this draw's shine class
} c;               // (17 Dec 2026, live shine: 1 polished floor, 2 gold, 3 glass; 0 none)

// the sky picture in a direction (game axes): native_cook's dome, u = atan2(by, -bx) / 2pi + 0.5, v 0 up .. 1 at -10 deg
vec3 sky_dir(vec3 r) {
    float bx = r.x, by = -r.z, bz = -r.y;
    float e = asin(clamp(bz, -1.0, 1.0));
    vec2 uv = vec2(atan(by, -bx) / 6.2831853 + 0.5, clamp((90.0 - degrees(e)) / 100.0, 0.002, 0.998));
    return textureLod(skyPic, uv, 0.0).rgb;
}
// Blender's AgX view (the map's own colour look), a close fit (Benjamin Wrensch's polynomial of the AgX base curve)
vec3 agx(vec3 c) {
    const mat3 inM = mat3(0.842479062253094, 0.0423282422610123, 0.0423756549057051,
                          0.0784335999999992, 0.878468636469772, 0.0784336,
                          0.0792237451477643, 0.0791661274605434, 0.879142973793104);
    const mat3 outM = mat3(1.19687900512017, -0.0528968517574562, -0.0529716355144438,
                           -0.0980208811401368, 1.15190312990417, -0.0980434501171241,
                           -0.0990297440797205, -0.0989611768448433, 1.15107367264116);
    c = inM * max(c, vec3(1e-10));
    c = clamp((log2(c) + 12.47393) / 16.5, 0.0, 1.0);
    vec3 x2 = c * c, x4 = x2 * x2;
    c = 15.5 * x4 * x2 - 40.14 * x4 * c + 31.96 * x4 - 6.868 * x2 * c + 0.4298 * x2 + 0.1191 * c - 0.00232;
    c = outM * c;
    return pow(max(c, vec3(0.0)), vec3(2.2));   // back to linear: the sRGB step is done once below
}
void main() {
    // (derivatives first, where every pixel of the 2 x 2 group still runs: the relief below needs them)
    vec3 dp1 = dFdx(vPos), dp2 = dFdy(vPos);
    vec2 du1 = dFdx(vUv), du2 = dFdy(vUv);
    vec3 rel = texture(relief, vUv).xyz;
    vec4 t = texture(tex, vUv);
    if (t.a < 0.5) discard;
    // The model's own normal as it is (chars45f): gl_FrontFacing is turned round by the game's upside-down screen
    // and lit the ground from below (black). A leaf (vertex alpha 0 from the cooker) is lit on both sides instead.
    vec3 n = normalize(vNrm);
    bool leaf = vCol.a < 0.5;
    float up = clamp(-n.y * 0.5 + 0.5, 0.0, 1.0);
    if (leaf) up = max(up, 0.6);
    vec3 amb = mix(f.gndCol.rgb, f.skyCol.rgb, up) * f.skyCol.w;
    float d = dot(n, normalize(f.sunDir.xyz));
    float sun = leaf ? abs(d) * 0.85 : max(d, 0.0);
    vec3 light = amb + f.sunCol.rgb * f.sunCol.w * sun;
    vec3 rgb;
    if (vCol.a > 0.15 && vCol.a < 0.35) {
        rgb = t.rgb;                        // the map's own sky (vertex alpha 64): its picture already has the look
    } else if (f.bake.x > 0.5) {
        // Blender's own light (Cycles: sun, sky, shadows, bounce), baked per corner, or for the ground per pixel
        vec3 L;
        if (vCol.a > 0.7 && vCol.a < 0.8) {
            // Blender's light for this very spot (shade alpha 192): window and balcony shadows, corners, bounce.
            // The finest levels only: further down, the islands of the picture would run into each other.
            float lod = min(textureQueryLod(surfLight, vUv2).y, 2.0);
            vec3 s = textureLod(surfLight, vUv2, lod).rgb;
            L = s * s * f.bake.y;
        } else if (vCol.a > 0.4 && vCol.a < 0.6) {
            vec2 g = (vec2(vPos.x, vPos.z) - f.ground.xy) * f.ground.zw;
            vec3 s = texture(groundLight, g).rgb;
            L = s * s * f.bake.y;
        } else {
            L = vCol.rgb * vCol.rgb * f.bake.y;
        }
        // The relief (16 Dec 2026): the baked light is per surface; the normal map tilts it per pixel, brighter where
        // a bump faces the sun, darker where it turns away (a frame from the screen-space derivatives, no tangents)
        if (f.bake.w > 1.5 && !leaf) {
            vec3 nm = rel * 2.0 - 1.0;
            if (abs(nm.x) + abs(nm.y) > 0.02) {
                vec3 p2 = cross(dp2, n), p1 = cross(n, dp1);
                vec3 T = p2 * du1.x + p1 * du2.x, B = p2 * du1.y + p1 * du2.y;
                float k = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-20));
                vec3 nb = normalize(T * k * nm.x + B * k * nm.y + n * max(nm.z, 0.2));
                vec3 sd = normalize(f.sunDir.xyz);
                float dg = max(dot(n, sd), 0.0), db = max(dot(nb, sd), 0.0);
                L *= clamp((0.4 + db) / (0.4 + dg), 0.6, 1.5);
            }
        }
        vec3 albedo = pow(t.rgb, vec3(2.2));    // the picture's colour, linear (as Blender uses it)
        rgb = albedo * L * f.sunDir.w;
        rgb = f.bake.z > 0.5 ? agx(rgb) : rgb;
        rgb = pow(clamp(rgb, 0.0, 1.0), vec3(1.0 / 2.2));
    } else {
        rgb = t.rgb * vCol.rgb * light * f.sunDir.w;
    }
    // the whole-number depth of gs.frag, so the fighters' "greater or equal" test meets the map as it met the stage
    if (f.gndCol.w > 0.0 && f.gndCol.w < 2.0e7) {
        float zn = floor(gl_FragCoord.z * f.gndCol.w), zq = zn / f.gndCol.w;
        gl_FragDepth = zq > gl_FragCoord.z ? (zn - 1.0) / f.gndCol.w : zq;
    } else {
        gl_FragDepth = gl_FragCoord.z;
    }
    // Live shine (17 Dec 2026): gold, glass and polished floors reflect the sky and catch the sun as the camera moves.
    // In the baked light's shadow (darker than open sun) the sun's glint goes; the sky's reflection stays.
    int cls = int(c.cam.w + 0.5);
    if (cls > 0 && !leaf && f.bake.x > 0.5) {
        vec3 V = normalize(vPos - c.cam.xyz);
        vec3 N = n;
        vec3 R = reflect(V, N);
        float ndv = clamp(dot(-V, N), 0.0, 1.0);
        vec3 sd = normalize(f.sunDir.xyz);
        float lit = clamp(dot(rgb, vec3(0.333)) * 1.6 - 0.35, 0.0, 1.0);   // (in the sun or not, from the baked picture)
        vec3 sk = sky_dir(R);
        float spec = pow(max(dot(R, sd), 0.0), cls == 1 ? 400.0 : cls == 2 ? 60.0 : 900.0) * lit;
        if (cls == 2) {             // gold: a metal, its colour tints the reflection
            vec3 g = pow(t.rgb, vec3(2.2));
            rgb = rgb * 0.55 + sk * (g * 1.6 + 0.08) * 0.75 + spec * vec3(1.0, 0.85, 0.55) * 1.4;
        } else if (cls == 3) {      // glass: mostly the sky at a glancing view (Fresnel), a sharp sun glint
            float fr = 0.12 + 0.88 * pow(1.0 - ndv, 5.0);
            rgb = mix(rgb, sk, clamp(0.35 + fr, 0.0, 0.9)) + spec * 2.0;
        } else {                    // polished marble: a faint sky at a glancing view and a soft glint
            float fr = 0.03 + 0.97 * pow(1.0 - ndv, 5.0);
            rgb = mix(rgb, sk, fr * 0.45) + spec * 0.35;
        }
    }
    outColor = vec4(clamp(rgb, 0.0, 1.0), 1.0);
    outAux = vec4(128.0 / 255.0, 0.0, 0.0, 1.0); // the alpha byte an opaque stage pixel has (0x80)
}
