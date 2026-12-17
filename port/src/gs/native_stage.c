/*
 * The native stage renderer (route B, 16 Dec 2026): stage geometry the PC draws itself, from buffers it keeps on
 * the graphics card, in place of the stage file's PS2 meshes (which the game re-sends through DMA, VIF and the
 * vertex unit every frame).
 *
 * A stage added in stages/ (plat_stages.c) may have a native map beside it: `<name>.map3d` next to `<name>.unk`.
 * The .unk still gives the game everything else (collision, cameras, sounds, the sky); the .map3d is what is seen.
 * When the stage starts its file is read and put on the card (gs_gpu.c, nat_service); from then on StgModel_Draw
 * (src/battle/stgm_a.c) leaves out the stage's main group and queues one port-only VIF code, 0x0E, in its place:
 * gs_core.c hands it here with vertex program 4's screen matrix, so the map goes through the same camera and the
 * same depth rule (shaders/native.vert) as the stage did, and lines up with the fighters by construction.
 *
 * The file (little-endian; written by Super-Characters/tools/maps/native_cook.py):
 *   "BT3MAP3D", u32 version 1, f32 units per metre, u32 vertices, indices, draws, textures,
 *   f32 light[16] (sun direction + exposure, sun colour + strength, sky colour + strength, ground colour),
 *   version 2 only: f32 bake[4] (x 1 = the light is baked: shade = sqrt(light / y); z: the AgX colour curve on),
 *   f32 ground[4] (the ground light picture's rectangle: x0, z0 in metres, 1 / width, 1 / depth), u32 its texture
 *   (0xFFFFFFFF none). A vertex with shade alpha 128 is ground: its light comes from that picture; alpha 64 is the
 *   map's own sky (drawn as its picture is, unlit; bake.w 1: the stage's sky groups and scrolling clouds are left out),
 *   version 3 only: u32 the light picture of every surface (its texture index; uv2 below), and the vertices are
 *   followed by f32 uv2[2] per vertex (where in that picture; shade alpha 192 marks the ones that use it),
 *   then the vertices (32 bytes: f32 position[3] in metres, game axes (y down); s16 normal[4]; f32 uv[2];
 *   u8 shade[4]), the indices (u32), the draws (u32 first, count, texture, flags; f32 centre[3], radius), and the
 *   textures (u32 format (1 BC1, 3 BC3, 8 RGBA8), width, height, levels, bytes; then their bytes, levels in order).
 *
 * Switches (testing): BT3_NATIVE=0 never uses a native map. BT3_NATIVE_SCALE=<units per metre> overrides the file's.
 * BT3_NATIVE_LOG=1 prints the fighters' positions and heights every two seconds (to size maps to the fighters).
 * BT3_NATIVE_TEST=1 draws a test cube at the India Mohalla ring (step 1); BT3_NATIVE_TEST=x,y,z,size elsewhere;
 * BT3_NATIVE_TEST=follow,<size> a cube of that size beside player 1, to the side of the line to player 2.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "gs_internal.h"

extern int BtlStage_GetId(void);
extern int Battle_GetStage(void); /* the stage id the battle was set up with (an added stage: 0x24 on) */
extern void BtlCharApi_GetPos(int objId, float *out);
extern float BtlCharApi_GetHeight(int objId);
extern const char *PortStages_File(int stageId);

typedef struct NatDrawRec { uint32_t first, count, tex, flags; float c[3], r; } NatDrawRec;

static int sWanted = -1;
static float sCube[4] = {0.0f, 0.0f, -1100.0f, 300.0f}; /* x, y (ground), z, size */
static int sFollow;

static int sStage = -1;  /* the stage whose map is loaded (or was looked for) */
static int sHave;        /* a map for it exists and was handed to the renderer */
static float sScale = 100.0f, sLight[24];
static NatDrawRec *sDraws;
static uint32_t *sRanges;
static int sDrawN;
static PortNatJob sJob;
static int sJobPending;

static int env_on(const char *name, int def) {
    const char *e = getenv(name);
    return e == NULL ? def : e[0] != '0';
}

int PortNative_Wanted(void) {
    if (sWanted < 0) {
        const char *e = getenv("BT3_NATIVE_TEST");
        sWanted = e != NULL && e[0] != '0';
        if (sWanted && strncmp(e, "follow", 6) == 0) {
            sFollow = 1;
            sCube[3] = e[6] == ',' ? (float)atof(e + 7) : 100.0f;
            fprintf(stderr, "bt3: native stage: test cube beside player 1, size %.0f\n", (double)sCube[3]);
        } else if (sWanted && sscanf(e, "%f,%f,%f,%f", &sCube[0], &sCube[1], &sCube[2], &sCube[3]) == 4) {
            fprintf(stderr, "bt3: native stage: test cube at %.0f %.0f %.0f, size %.0f\n", (double)sCube[0], (double)sCube[1],
                    (double)sCube[2], (double)sCube[3]);
        } else if (sWanted) {
            fprintf(stderr, "bt3: native stage: test cube at the India Mohalla ring\n");
        }
    }
    return sWanted;
}

/* The sun on the ground (route B, 16 Dec 2026): a small copy of the ground light picture kept in memory, so a fighter
   standing in a house's shadow is drawn darker (src/sys/gfxm_d_c.c, ObjDraw_DrawParts). */
#define SUN_N 256
extern int Port_Setting(const char *name, int def); /* plat_settings.c */
static float *sSun;      /* SUN_N x SUN_N light, top row first, as the picture */
static float sSunRef;    /* the light of open ground in the sun (the 90th percentile): 1.0 there */

static void bc1_colour(uint16_t c, float *rgb) {
    rgb[0] = (float)((c >> 11) & 31) / 31.0f, rgb[1] = (float)((c >> 5) & 63) / 63.0f, rgb[2] = (float)(c & 31) / 31.0f;
}

static int cmp_float(const void *a, const void *b) {
    float x = *(const float *)a, y = *(const float *)b;
    return x < y ? -1 : x > y;
}

static void load_sun(FILE *fp, const PortNatTex *t, float bakeK) {
    uint32_t w = t->w, h = t->h, lv;
    long off = t->offset;
    uint8_t *blocks;
    float *sorted;
    uint32_t bx, by, i;

    free(sSun);
    sSun = NULL;
    if (t->fmt != 1 || Port_Setting("fighter_sun", 1) == 0) {
        return;
    }
    for (lv = 0; lv < t->levels && (w > SUN_N || h > SUN_N); lv++) {
        off += (long)((w + 3) / 4) * ((h + 3) / 4) * 8;
        w = w > 4 ? w / 2 : 4, h = h > 4 ? h / 2 : 4;
    }
    if (w != SUN_N || h != SUN_N) {
        return;
    }
    blocks = malloc((SUN_N / 4) * (SUN_N / 4) * 8);
    sSun = malloc(sizeof(float) * SUN_N * SUN_N);
    sorted = malloc(sizeof(float) * SUN_N * SUN_N);
    if (blocks == NULL || sSun == NULL || sorted == NULL || fseek(fp, off, SEEK_SET) != 0 ||
        fread(blocks, 8, (SUN_N / 4) * (SUN_N / 4), fp) != (SUN_N / 4) * (SUN_N / 4)) {
        free(blocks), free(sSun), free(sorted);
        sSun = NULL;
        return;
    }
    for (by = 0; by < SUN_N / 4; by++) {
        for (bx = 0; bx < SUN_N / 4; bx++) {
            const uint8_t *b = blocks + (by * (SUN_N / 4) + bx) * 8;
            uint16_t c0 = (uint16_t)(b[0] | b[1] << 8), c1 = (uint16_t)(b[2] | b[3] << 8);
            uint32_t bits = (uint32_t)b[4] | (uint32_t)b[5] << 8 | (uint32_t)b[6] << 16 | (uint32_t)b[7] << 24;
            float pal[4][3];
            int k, px;
            bc1_colour(c0, pal[0]);
            bc1_colour(c1, pal[1]);
            for (k = 0; k < 3; k++) {
                pal[2][k] = c0 > c1 ? (2 * pal[0][k] + pal[1][k]) / 3 : (pal[0][k] + pal[1][k]) / 2;
                pal[3][k] = c0 > c1 ? (pal[0][k] + 2 * pal[1][k]) / 3 : 0.0f;
            }
            for (px = 0; px < 16; px++) {
                const float *c = pal[(bits >> (2 * px)) & 3];
                float e = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
                sSun[(by * 4 + px / 4) * SUN_N + bx * 4 + px % 4] = e * e * bakeK; /* (stored as sqrt(light / K)) */
            }
        }
    }
    memcpy(sorted, sSun, sizeof(float) * SUN_N * SUN_N);
    qsort(sorted, SUN_N * SUN_N, sizeof(float), cmp_float);
    sSunRef = sorted[SUN_N * SUN_N * 9 / 10];
    free(sorted);
    free(blocks);
    if (sSunRef <= 0.0f) {
        free(sSun);
        sSun = NULL;
        return;
    }
    fprintf(stderr, "bt3: native map: the fighters take the sun from the ground light (open ground %.2f)\n", (double)sSunRef);
}

/* How much of the sun a fighter at x, y, z (game units; y down) gets: 1 in the open, down to 0.45 in deep shade, back
   towards 1 as it flies up (the ground's shadow is no longer on it 6 m up).
   1 when this map has no baked ground light, or none is drawn. */
static float sun_at(float x, float y, float z) {
    float u, v, fx, fy, a, b, c, d, l, up;
    int ix, iy;

    if (sSun == NULL || !sHave || sScale <= 0.0f) {
        return 1.0f;
    }
    u = (x / sScale - sLight[20]) * sLight[22] * SUN_N - 0.5f;
    v = (z / sScale - sLight[21]) * sLight[23] * SUN_N - 0.5f;
    if (!(u >= 0.0f && v >= 0.0f && u < SUN_N - 1 && v < SUN_N - 1)) {
        return 1.0f;
    }
    ix = (int)u, iy = (int)v, fx = u - ix, fy = v - iy;
    a = sSun[iy * SUN_N + ix], b = sSun[iy * SUN_N + ix + 1];
    c = sSun[(iy + 1) * SUN_N + ix], d = sSun[(iy + 1) * SUN_N + ix + 1];
    l = ((a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy) / sSunRef;
    l = l > 1.0f ? 1.0f : l < 0.45f ? 0.45f : l;
    up = -y / sScale / 6.0f;
    up = up < 0.0f ? 0.0f : up > 1.0f ? 1.0f : up;
    return l + (1.0f - l) * up;
}

/* For game code (src/sys/gfxm_d_c.c): the sun in thousandths, a whole number (game code has no x87 for a float) */
int PortNative_SunAt1000(float x, float y, float z) {
    return (int)(sun_at(x, y, z) * 1000.0f + 0.5f);
}

static void unload(void) {
    if (sHave) {
        GsGpuNat_Load(NULL);
    }
    sHave = 0;
    free(sDraws);
    free(sRanges);
    free(sJob.tex);
    sDraws = NULL;
    sRanges = NULL;
    sJob.tex = NULL;
    sDrawN = 0;
    sJobPending = 0;
}

/* Reads the map's table of contents (not its data: the renderer reads that straight into the card's memory). */
static int open_map(int stage) {
    const char *unk = PortStages_File(stage);
    char path[512], magic[8], *dot, *slash;
    uint32_t head[6], i;
    float light[24];
    uint32_t lm = 0xFFFFFFFFu, atlas = 0xFFFFFFFFu;
    long at;
    FILE *fp;

    if (!env_on("BT3_NATIVE", 1)) {
        return 0;
    }
    if (unk == NULL) {
        /* a disc stage (17 Dec 2026): its native remake is stages/disc_<stage number>.map3d */
        if (stage < 0) {
            return 0;
        }
        extern const char *PortStages_Dir(void);
        snprintf(path, sizeof(path), "%s/disc_%d.map3d", PortStages_Dir() != NULL ? PortStages_Dir() : "stages", stage);
        fprintf(stderr, "bt3: native map: disc stage %d (looks for %s)\n", stage, path);
    } else {
        snprintf(path, sizeof(path), "%s", unk);
        dot = strrchr(path, '.');
        slash = strrchr(path, '/');
        if (dot == NULL || (slash != NULL && dot < slash)) {
            return 0;
        }
        snprintf(dot, sizeof(path) - (size_t)(dot - path), ".map3d");
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        if (env_on("BT3_NATIVE_LOG", 0)) {
            fprintf(stderr, "bt3: native map: none for stage %d (%s)\n", stage, path);
        }
        return 0;
    }
    /* head: version, scale (as bits), vertices, indices, draws, textures */
    if (fread(magic, 1, 8, fp) != 8 || memcmp(magic, "BT3MAP3D", 8) != 0 || fread(head, 4, 6, fp) != 6 || head[0] < 1 || head[0] > 3 ||
        fread(light, 4, 16, fp) != 16 || (head[0] >= 2 && (fread(light + 16, 4, 8, fp) != 8 || fread(&lm, 4, 1, fp) != 1)) ||
        (head[0] == 3 && fread(&atlas, 4, 1, fp) != 1)) {
        fprintf(stderr, "bt3: native map: %s is not a map this version reads\n", path);
        fclose(fp);
        return 0;
    }
    memcpy(&sScale, &head[1], 4);
    if (getenv("BT3_NATIVE_SCALE") != NULL) {
        sScale = (float)atof(getenv("BT3_NATIVE_SCALE"));
    }
    if (head[0] < 2) {
        memset(light + 16, 0, 8 * sizeof(float));
    }
    memcpy(sLight, light, sizeof(sLight));
    memset(&sJob, 0, sizeof(sJob));
    snprintf(sJob.path, sizeof(sJob.path), "%s", path);
    sJob.nvert = head[2];
    sJob.nidx = head[3];
    sDrawN = (int)head[4];
    sJob.ntex = head[5];
    sJob.lm = (int)(lm < head[5] ? lm : -1);
    sJob.atlas = (int)(atlas < head[5] ? atlas : -1);
    sJob.uv2 = head[0] == 3;
    if (head[0] >= 2) {
        fprintf(stderr, "bt3: native map: Blender's baked light, ground light picture %d, light picture of every surface %d\n", sJob.lm,
                sJob.atlas);
    }
    at = 8 + 6 * 4 + 16 * 4 + (head[0] >= 2 ? 9 * 4 : 0) + (head[0] == 3 ? 4 : 0);
    sJob.vOff = at;
    at += (long)sJob.nvert * (sJob.uv2 ? 40 : 32);
    sJob.iOff = at;
    at += (long)sJob.nidx * 4;
    sDraws = malloc(sizeof(NatDrawRec) * (size_t)(sDrawN ? sDrawN : 1));
    sRanges = malloc(sizeof(uint32_t) * 3 * (size_t)(sDrawN ? sDrawN : 1));
    sJob.tex = calloc(sJob.ntex ? sJob.ntex : 1, sizeof(PortNatTex));
    fseek(fp, at, SEEK_SET);
    if ((int)fread(sDraws, sizeof(NatDrawRec), (size_t)sDrawN, fp) != sDrawN) {
        fclose(fp);
        unload();
        return 0;
    }
    at += (long)sizeof(NatDrawRec) * sDrawN;
    sJob.sky = -1; /* the sky dome (the draw thousands of metres round): its picture is what shiny surfaces reflect */
    for (i = 0; i < sDrawN; i++) {
        if (sDraws[i].r >= 3000.0f && sDraws[i].tex < (uint32_t)sJob.ntex) { sJob.sky = (int)sDraws[i].tex; }
    }
    for (i = 0; i < sJob.ntex; i++) {
        uint32_t t[5];
        if (fread(t, 4, 5, fp) != 5) {
            fclose(fp);
            unload();
            return 0;
        }
        sJob.tex[i].fmt = t[0], sJob.tex[i].w = t[1], sJob.tex[i].h = t[2], sJob.tex[i].levels = t[3], sJob.tex[i].bytes = t[4];
        sJob.tex[i].offset = at + 20;
        at += 20 + (long)t[4];
        fseek(fp, at, SEEK_SET);
    }
    if (sJob.lm >= 0) {
        load_sun(fp, &sJob.tex[sJob.lm], light[17] > 0.0f ? light[17] : 4.0f);
    }
    fclose(fp);
    fprintf(stderr, "bt3: native map: %s (%u triangles, %d draws, %u textures, %.0f units a metre, own normals)\n", path, sJob.nidx / 3, sDrawN,
            sJob.ntex, (double)sScale);
    return 1;
}

/* Each frame, from StgModel_Draw: 1 when the stage being drawn has its native map on the card (the stage's own
   main group is then left out). Starts the loading when the stage changes. */
int PortNative_Active(void) {
    /* (BtlStage_GetId is the id inside the stage file, which for an added stage is that of the disc stage its file
       was made from: the battle's own stage id says which file it is. -1 while a stage loads.) */
    int stage = BtlStage_GetId() < 0 ? -1 : Battle_GetStage();

    if (stage != sStage) {
        unload();
        sStage = stage;
        if (open_map(stage)) {
            sJobPending = 1;
        }
    }
    if (sJobPending) {
        int r = GsGpuNat_Load(&sJob);
        if (r == 1) {
            sJobPending = 0;
            sHave = 1;
        } else if (r == 0) {
            sJobPending = 0; /* (not the SDL_GPU renderer: the stage as it was) */
        }
    }
    return sHave && GsGpuNat_State() == 2 ? (((int)(sLight[19] + 0.5f) & 1) ? 2 : 1) : 0; /* 2: with a sky of its own (bake.w bit 1; bit 2: relief) */
}

/* BT3_NATIVE_LOG: where the fighters are, and how tall (game units), every two seconds of drawing. */
static void log_fighters(void) {
    static int every = -1;
    static unsigned n;
    float p0[4] __attribute__((aligned(16))), p1[4] __attribute__((aligned(16)));

    if (every < 0) {
        every = env_on("BT3_NATIVE_LOG", 0) ? 120 : 0;
    }
    if (every == 0 || ++n % (unsigned)every != 0) {
        return;
    }
    BtlCharApi_GetPos(0, p0);
    BtlCharApi_GetPos(1, p1);
    fprintf(stderr, "bt3: native: p1 %.1f %.1f %.1f height %.2f | p2 %.1f %.1f %.1f height %.2f\n", (double)p0[0], (double)p0[1],
            (double)p0[2], (double)BtlCharApi_GetHeight(0), (double)p1[0], (double)p1[1], (double)p1[2],
            (double)BtlCharApi_GetHeight(1));
}

static void put(float *o, float x, float y, float z, const float *rgb) {
    o[0] = x, o[1] = y, o[2] = z, o[3] = 1.0f;
    o[4] = rgb[0], o[5] = rgb[1], o[6] = rgb[2], o[7] = 128.0f;
    o[8] = 0.0f, o[9] = 0.0f, o[10] = 1.0f, o[11] = 0.0f;
}

static void draw_cube(const float *screen) {
    static const float col[6][3] = {{230, 60, 60}, {60, 200, 60}, {70, 90, 240}, {240, 220, 60}, {240, 240, 240}, {200, 80, 220}};
    float h, x0, x1, y0, y1, z0, z1, v[4 * 12], c[3];
    int i, k;

    c[0] = sCube[0], c[1] = sCube[1], c[2] = sCube[2];
    if (sFollow) { /* beside player 1: 0.9 of a cube to the side of the line to player 2 and one cube towards it */
        float p0[4] __attribute__((aligned(16))), p1[4] __attribute__((aligned(16))), dx, dz, len;
        BtlCharApi_GetPos(0, p0);
        BtlCharApi_GetPos(1, p1);
        dx = p1[0] - p0[0], dz = p1[2] - p0[2];
        len = dx * dx + dz * dz > 1e-6f ? 1.0f / __builtin_sqrtf(dx * dx + dz * dz) : 0.0f;
        c[0] = p0[0] - dz * len * sCube[3] * 0.9f + dx * len * sCube[3];
        c[1] = p0[1];
        c[2] = p0[2] + dx * len * sCube[3] * 0.9f + dz * len * sCube[3];
        {
            static int said;
            if (!said++) {
                fprintf(stderr, "bt3: native stage: test cube at %.0f %.0f %.0f (player 1 at %.0f %.0f %.0f)\n", (double)c[0], (double)c[1],
                        (double)c[2], (double)p0[0], (double)p0[1], (double)p0[2]);
            }
        }
    }
    h = sCube[3] * 0.5f;
    x0 = c[0] - h, x1 = c[0] + h;
    y1 = c[1], y0 = c[1] - sCube[3];
    z0 = c[2] - h, z1 = c[2] + h;
    {
        const float F[6][4][3] = {
            {{x0, y0, z0}, {x1, y0, z0}, {x0, y1, z0}, {x1, y1, z0}},
            {{x1, y0, z1}, {x0, y0, z1}, {x1, y1, z1}, {x0, y1, z1}},
            {{x0, y0, z1}, {x0, y0, z0}, {x0, y1, z1}, {x0, y1, z0}},
            {{x1, y0, z0}, {x1, y0, z1}, {x1, y1, z0}, {x1, y1, z1}},
            {{x0, y0, z1}, {x1, y0, z1}, {x0, y0, z0}, {x1, y0, z0}},
            {{x0, y1, z0}, {x1, y1, z0}, {x0, y1, z1}, {x1, y1, z1}},
        };
        Gs_RegWrite(0, 0x0C); /* PRIM: triangle strip, Gouraud, no texture */
        for (i = 0; i < 6; i++) {
            for (k = 0; k < 4; k++) {
                put(&v[k * 12], F[i][k][0], F[i][k][1], F[i][k][2], col[i]);
            }
            GsGpu_DrawVu4(0, v, 4, screen);
        }
    }
}

/* One draw queued by the game (VIF code 0x0E). screen: the camera matrix of vertex program 4. */
/* Is a draw's ball (centre in metres, radius) at least partly in the picture? The planes come straight from the
   screen matrix (vu4.vert: GS pixel x = s.x / s.w, y alike), the picture being 640 x 448 GS pixels from the
   XYOFFSET, widened by a half on each side for wide screens and the lower resolutions' margins. (16 Dec 2026) */
static int ball_seen(const float *m, const float *c, float r) {
    float ox = (float)(gGs.xyoffset[0] & 0xFFFF) / 16.0f, oy = (float)((gGs.xyoffset[0] >> 32) & 0xFFFF) / 16.0f;
    float lim[4][2];   /* the plane rows: a * s.x|s.y + b * s.w >= 0 */
    float x = c[0] * sScale, y = c[1] * sScale, z = c[2] * sScale, rr = r * sScale;
    float sx = m[0] * x + m[4] * y + m[8] * z + m[12], sy = m[1] * x + m[5] * y + m[9] * z + m[13];
    float sw = m[3] * x + m[7] * y + m[11] * z + m[15];
    int k;

    if (ox == 0.0f || oy == 0.0f) {
        return 1;
    }
    lim[0][0] = 1.0f, lim[0][1] = -(ox - 320.0f);         /* x >= left  */
    lim[1][0] = -1.0f, lim[1][1] = ox + 960.0f;           /* x <= right */
    lim[2][0] = 1.0f, lim[2][1] = -(oy - 224.0f);         /* y >= top   */
    lim[3][0] = -1.0f, lim[3][1] = oy + 672.0f;           /* y <= bottom */
    if (sw + rr * sqrtf(m[3] * m[3] + m[7] * m[7] + m[11] * m[11]) < 0.0f) {
        return 0;   /* wholly behind the camera */
    }
    for (k = 0; k < 4; k++) {
        int row = k < 2 ? 0 : 1;
        float a = lim[k][0], b = lim[k][1];
        float px = a * m[row] + b * m[3], py = a * m[4 + row] + b * m[7], pz = a * m[8 + row] + b * m[11];
        float d = a * (k < 2 ? sx : sy) + b * sw;
        float len = sqrtf(px * px + py * py + pz * pz);
        if (len > 0.0f && d < -rr * len) {
            return 0;
        }
    }
    return 1;
}

void PortNative_Draw(int id, const float *screen) {
    (void)id;
    log_fighters();
    if (sHave && GsGpuNat_State() == 2 && sDrawN > 0) {
        int i, n = 0;
        int cull = Port_Setting("map_cull", 1) != 0;
        for (i = 0; i < sDrawN; i++) {
            if (cull && !ball_seen(screen, sDraws[i].c, sDraws[i].r)) {
                continue;
            }
            sRanges[n * 3] = sDraws[i].first;
            sRanges[n * 3 + 1] = sDraws[i].count;
            sRanges[n * 3 + 2] = (sDraws[i].tex & 0x0FFFu) | ((sDraws[i].flags >> 24) & 15u) << 12 | ((sDraws[i].flags >> 8) & 0xFFFFu) << 16; /* (+ shine class 1 polished 2 gold 3 glass, + relief picture + 1) */
            n++;
        }
        Gs_RegWrite(0, 0x0C); /* (PRIM for the draw state: triangles, no GS texture; the map has its own) */
        for (i = 0; i < n; i += 1024) {
            GsGpu_DrawNat(0, screen, sScale, sLight, &sRanges[i * 3], n - i < 1024 ? n - i : 1024);
        }
    }
    if (PortNative_Wanted()) {
        draw_cube(screen);
    }
}
