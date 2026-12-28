/*
 *  Draco decompression of glTF models - see draco_parts.h. The decoding is that
 *  of the Draco library.
 */

#include "draco_parts.h"

#include "draco/compression/decode.h"

/* elements of one part: beyond, the file is refused rather than the page
 * brought down */
static const uint32_t kMaxCount = 50000000;

static size_t type_size(uint32_t type)
{
	return type == 5120 || type == 5121 ? 1 : type == 5122 || type == 5123 ? 2 : type == 5125 || type == 5126 ? 4 : 0;
}

template <typename T>
static bool copy_values(const draco::PointAttribute *a, uint32_t points, uint32_t comps, unsigned char *out)
{
	T v[4];
	for (uint32_t i = 0; i < points; i++)
	{
		if (!a->ConvertValue<T>(a->mapped_index(draco::PointIndex(i)), (int8_t)comps, v))
			return false;
		memcpy(out + (size_t)i * comps * sizeof(T), v, comps * sizeof(T));
	}
	return true;
}

static unsigned char *part(GltfOut *out, uint32_t accessor, uint32_t count, uint32_t stride)
{
	if ((size_t)count * stride > 0x40000000)
	{
		out->failed = 1;
		return NULL;
	}
	gltf_put32(out, GLTF_ACCESSOR);
	gltf_put32(out, accessor);
	gltf_put32(out, stride);
	gltf_put32(out, count * stride);
	return gltf_room(out, (size_t)count * stride);
}

static int decode_one(GltfIn *in, GltfOut *out, uint32_t *sent)
{
	uint32_t indices = gltf_get32(in), index_type = gltf_get32(in), attributes = gltf_get32(in), n = gltf_get32(in), i, k;
	const unsigned char *list = attributes < 0x1000 ? gltf_get(in, (size_t)attributes * 16) : NULL;
	const unsigned char *b = list ? gltf_get(in, n) : NULL;
	if (!b)
		return 0;

	draco::DecoderBuffer buffer;
	draco::Decoder decoder;
	buffer.Init((const char *)b, n);
	auto type = draco::Decoder::GetEncodedGeometryType(&buffer);
	if (!type.ok() || type.value() != draco::TRIANGULAR_MESH)
		return 0;
	auto decoded = decoder.DecodeMeshFromBuffer(&buffer);
	if (!decoded.ok())
		return 0;
	const draco::Mesh &mesh = *decoded.value();
	const uint32_t points = mesh.num_points(), faces = mesh.num_faces();
	if (points > kMaxCount || faces > kMaxCount)
		return 0;

	if (indices != GLTF_NONE)
	{
		const uint32_t size = (uint32_t)type_size(index_type);
		unsigned char *d = size ? part(out, indices, faces * 3, size) : NULL;
		if (!d)
			return 0;
		for (i = 0; i < faces; i++)
		{
			const draco::Mesh::Face &f = mesh.face(draco::FaceIndex(i));
			for (k = 0; k < 3; k++, d += size)
			{
				const uint32_t v = f[k].value();
				if (v >= points || (size < 4 && v >> (8 * size)))
					return 0;
				memcpy(d, &v, size);
			}
		}
		++*sent;
	}
	for (i = 0; i < attributes; i++)
	{
		uint32_t a[4];
		memcpy(a, list + i * 16, 16);
		const draco::PointAttribute *att = mesh.GetAttributeByUniqueId(a[0]);
		const uint32_t size = (uint32_t)type_size(a[2]);
		bool ok = false;
		if (!att || !size || !a[3] || a[3] > 4)
			return 0;
		unsigned char *d = part(out, a[1], points, a[3] * size);
		if (!d)
			return 0;
		switch (a[2])
		{
		case 5120: ok = copy_values<int8_t>(att, points, a[3], d); break;
		case 5121: ok = copy_values<uint8_t>(att, points, a[3], d); break;
		case 5122: ok = copy_values<int16_t>(att, points, a[3], d); break;
		case 5123: ok = copy_values<uint16_t>(att, points, a[3], d); break;
		case 5125: ok = copy_values<uint32_t>(att, points, a[3], d); break;
		case 5126: ok = copy_values<float>(att, points, a[3], d); break;
		}
		if (!ok)
			return 0;
		++*sent;
	}
	return 1;
}

int draco_parts(const unsigned char *data, size_t size, GltfOut *out)
{
	GltfIn in;
	uint32_t parts, sent = 0;
	const unsigned char *model;
	size_t model_size;

	if (!gltf_get_head(&in, data, size, &parts, &model, &model_size))
		return 0;
	gltf_put_head(out, 0, model, model_size);
	for (uint32_t i = 0; i < parts; i++)
		if (!decode_one(&in, out, &sent))
			return 0;
	if (!out->failed)
		memcpy(out->data + 4, &sent, 4);
	return 1;
}
