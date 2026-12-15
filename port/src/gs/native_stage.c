/*
 * The native stage renderer (route B, 16 Dec 2026): stage geometry the PC draws itself, from buffers it keeps, in
 * place of the stage file's PS2 meshes (which the game re-sends through DMA, VIF and the vertex unit every frame).
 *
 * Where it is drawn: StgModel_Draw (src/battle/stgm_a.c, PORT) queues one port-only VIF code, 0x0E ("PORT NATIVE",
 * unused by the PS2), right after the stage's main group and after loading vertex program 4 with the stage's
 * camera. gs_core.c hands that code to PortNative_Draw with VU memory 0..3, the screen matrix program 4 would use,
 * so this geometry goes through the same transform and depth rule (shaders/vu4.vert) as the stage itself: it lines
 * up with the fighters and the effects by construction, and is drawn in the frame's own order.
 *
 * Step 1 (now): BT3_NATIVE_TEST=1 draws a test cube (3 m, coloured faces) at the centre of the India Mohalla ring
 * (game units: x 0, z -1100, standing on y 0; y grows down), to check the camera and the depth against the fighters.
 * BT3_NATIVE_TEST=x,y,z,size puts it elsewhere.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "gs_internal.h"

static int sWanted = -1;
static float sCube[4] = {0.0f, 0.0f, -1100.0f, 300.0f}; /* x, y (ground), z, size */

int PortNative_Wanted(void) {
    if (sWanted < 0) {
        const char *e = getenv("BT3_NATIVE_TEST");
        sWanted = e != NULL && e[0] != '0';
        if (sWanted && sscanf(e, "%f,%f,%f,%f", &sCube[0], &sCube[1], &sCube[2], &sCube[3]) == 4) {
            fprintf(stderr, "bt3: native stage: test cube at %.0f %.0f %.0f, size %.0f\n", sCube[0], sCube[1], sCube[2], sCube[3]);
        } else if (sWanted) {
            fprintf(stderr, "bt3: native stage: test cube at the India Mohalla ring\n");
        }
    }
    return sWanted;
}

static void put(float *o, float x, float y, float z, const float *rgb) {
    o[0] = x, o[1] = y, o[2] = z, o[3] = 1.0f;          /* position (world, game units) */
    o[4] = rgb[0], o[5] = rgb[1], o[6] = rgb[2], o[7] = 128.0f; /* colour, 0..255 (128 = normal) */
    o[8] = 0.0f, o[9] = 0.0f, o[10] = 1.0f, o[11] = 0.0f;  /* texture coordinates (not used: no texture) */
}

/* One draw queued by the game (id: which; 0 = the test cube). screen: the camera matrix of vertex program 4. */
void PortNative_Draw(int id, const float *screen) {
    static const float col[6][3] = {{230, 60, 60}, {60, 200, 60}, {70, 90, 240}, {240, 220, 60}, {240, 240, 240}, {200, 80, 220}};
    float h, x0, x1, y0, y1, z0, z1, v[4 * 12];
    /* the four corners of each face, as a strip (0 1 2 3 = two triangles) */
    float f[6][4][3];
    int i, k;

    (void)id;
    if (!PortNative_Wanted()) {
        return;
    }
    h = sCube[3] * 0.5f;
    x0 = sCube[0] - h, x1 = sCube[0] + h;
    y1 = sCube[1], y0 = sCube[1] - sCube[3]; /* standing on the ground: y grows down */
    z0 = sCube[2] - h, z1 = sCube[2] + h;
    {
        const float F[6][4][3] = {
            {{x0, y0, z0}, {x1, y0, z0}, {x0, y1, z0}, {x1, y1, z0}}, /* north */
            {{x1, y0, z1}, {x0, y0, z1}, {x1, y1, z1}, {x0, y1, z1}}, /* south */
            {{x0, y0, z1}, {x0, y0, z0}, {x0, y1, z1}, {x0, y1, z0}}, /* west */
            {{x1, y0, z0}, {x1, y0, z1}, {x1, y1, z0}, {x1, y1, z1}}, /* east */
            {{x0, y0, z1}, {x1, y0, z1}, {x0, y0, z0}, {x1, y0, z0}}, /* top */
            {{x0, y1, z0}, {x1, y1, z0}, {x0, y1, z1}, {x1, y1, z1}}, /* bottom */
        };
        for (i = 0; i < 6; i++) for (k = 0; k < 4; k++) f[i][k][0] = F[i][k][0], f[i][k][1] = F[i][k][1], f[i][k][2] = F[i][k][2];
    }
    /* PRIM: triangle strip (4), Gouraud colours (bit 3), no texture, no blending: the cube's own colours */
    Gs_RegWrite(0, 0x0C);
    for (i = 0; i < 6; i++) {
        for (k = 0; k < 4; k++) {
            put(&v[k * 12], f[i][k][0], f[i][k][1], f[i][k][2], col[i]);
        }
        GsGpu_DrawVu4(0, v, 4, screen);
    }
}
