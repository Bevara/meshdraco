/*
 *  Draco decompression of glTF models - called by dec_draco.c, without GPAC.
 */

#ifndef _DRACO_PARTS_H_
#define _DRACO_PARTS_H_

#include "gltf_parts.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Reads the parts of a request and adds them, decompressed, to out. Returns 0
 * when they are damaged. */
int draco_parts(const unsigned char *data, size_t size, GltfOut *out);

#ifdef __cplusplus
}
#endif

#endif
