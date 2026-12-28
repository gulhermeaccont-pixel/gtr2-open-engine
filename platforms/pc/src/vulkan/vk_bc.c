/* SPDX-License-Identifier: MPL-2.0 */
#include "vk_bc.h"

static void rgb565(unsigned c, int *o) {
    int r = c >> 11, g = (c >> 5) & 63, b = c & 31;
    o[0] = r << 3 | r >> 2; o[1] = g << 2 | g >> 4; o[2] = b << 3 | b >> 2; o[3] = 255;
}

static void block(int kind, const uint8_t *s, uint8_t px[16][4]) {
    const uint8_t *col = kind == 1 ? s : s + 8;
    unsigned c0 = col[0] | col[1] << 8, c1 = col[2] | col[3] << 8;
    uint32_t idx = col[4] | col[5] << 8 | col[6] << 16 | (uint32_t)col[7] << 24;
    int p[4][4], i, k, a[8];
    uint64_t ai = 0;
    rgb565(c0, p[0]); rgb565(c1, p[1]);
    for (k = 0; k < 4; k++) {
        if (kind != 1 || c0 > c1) {
            p[2][k] = (2 * p[0][k] + p[1][k]) / 3;
            p[3][k] = (p[0][k] + 2 * p[1][k]) / 3;
        } else {
            p[2][k] = (p[0][k] + p[1][k]) / 2;
            p[3][k] = 0;
        }
    }
    if (kind == 3) {
        a[0] = s[0]; a[1] = s[1];
        for (i = 1; i < 7; i++)
            if (a[0] > a[1]) a[i + 1] = ((7 - i) * a[0] + i * a[1]) / 7;
            else if (i < 5) a[i + 1] = ((5 - i) * a[0] + i * a[1]) / 5;
        if (a[0] <= a[1]) { a[6] = 0; a[7] = 255; }
        for (i = 0; i < 6; i++) ai |= (uint64_t)s[2 + i] << (8 * i);
    }
    for (i = 0; i < 16; i++) {
        for (k = 0; k < 4; k++) px[i][k] = (uint8_t)p[idx >> (2 * i) & 3][k];
        if (kind == 2) px[i][3] = (uint8_t)((s[i / 2] >> (4 * (i & 1)) & 15) * 17);
        if (kind == 3) px[i][3] = (uint8_t)a[ai >> (3 * i) & 7];
    }
}

int vk_bc_decode(int kind, const uint8_t *src, size_t bytes, int w, int h, uint8_t *out) {
    size_t step = kind == 1 ? 8 : 16, bw = (size_t)(w + 3) / 4, bh = (size_t)(h + 3) / 4, x, y;
    uint8_t px[16][4];
    int i, k;
    if (bytes < bw * bh * step) return 0;
    for (y = 0; y < bh; y++)
        for (x = 0; x < bw; x++) {
            block(kind, src + (y * bw + x) * step, px);
            for (i = 0; i < 16; i++) {
                int ox = (int)x * 4 + i % 4, oy = (int)y * 4 + i / 4;
                if (ox < w && oy < h)
                    for (k = 0; k < 4; k++) out[((size_t)oy * w + ox) * 4 + k] = px[i][k];
            }
        }
    return 1;
}
