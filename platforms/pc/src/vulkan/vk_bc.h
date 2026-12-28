/* SPDX-License-Identifier: MPL-2.0 */
/* CPU decoding of BC1/BC2/BC3 (DXT1..5) to RGBA8, for GPUs without textureCompressionBC. */
#pragma once
#include <stddef.h>
#include <stdint.h>
/* kind: 1 = BC1, 2 = BC2, 3 = BC3. out holds w*h*4 bytes. Returns 0 if src is too short. */
int vk_bc_decode(int kind, const uint8_t *src, size_t bytes, int w, int h, uint8_t *out);
