/*
 *			GPAC - Multimedia Framework C SDK
 *
 *  This file is part of GPAC / Draco filter for glTF models.
 *
 *  The glTF reader (meshgltf) sends the compressed parts of a model, this filter
 *  sends them back decompressed: see gltf_parts.h.
 */

#include <gpac/filters.h>
#include <gpac/constants.h>

#include "draco_parts.h"

typedef struct
{
	GF_FilterPid *ipid, *opid;
	Bool done;
} GF_GltfDracoCtx;

static GF_Err gltfdraco_configure_pid(GF_Filter *filter, GF_FilterPid *pid, Bool is_remove)
{
	GF_GltfDracoCtx *ctx = (GF_GltfDracoCtx *)gf_filter_get_udta(filter);

	if (is_remove)
	{
		if (ctx->opid)
		{
			gf_filter_pid_remove(ctx->opid);
			ctx->opid = NULL;
		}
		ctx->ipid = NULL;
		return GF_OK;
	}
	if (!gf_filter_pid_check_caps(pid))
		return GF_NOT_SUPPORTED;

	ctx->ipid = pid;
	gf_filter_pid_set_framing_mode(pid, GF_TRUE);

	if (!ctx->opid)
		ctx->opid = gf_filter_pid_new(filter);
	gf_filter_pid_set_property(ctx->opid, GF_PROP_PID_STREAM_TYPE, &PROP_UINT(GF_STREAM_FILE));
	gf_filter_pid_set_property(ctx->opid, GF_PROP_PID_FILE_EXT, &PROP_STRING(GLTF_PARTS_EXT));
	return GF_OK;
}

static void free_parts(GF_Filter *filter, GF_FilterPid *pid, GF_FilterPacket *pck)
{
	u32 size;
	free((void *)gf_filter_pck_get_data(pck, &size));
}

static GF_Err gltfdraco_process(GF_Filter *filter)
{
	GF_FilterPacket *pck, *dst;
	const u8 *data;
	u32 size;
	GltfOut out;
	int res;
	GF_GltfDracoCtx *ctx = (GF_GltfDracoCtx *)gf_filter_get_udta(filter);

	if (ctx->done)
		return GF_EOS;
	pck = gf_filter_pid_get_packet(ctx->ipid);
	if (!pck)
	{
		if (gf_filter_pid_is_eos(ctx->ipid))
		{
			gf_filter_pid_set_eos(ctx->opid);
			return GF_EOS;
		}
		return GF_OK;
	}
	ctx->done = GF_TRUE;
	data = gf_filter_pck_get_data(pck, &size);
	memset(&out, 0, sizeof(out));
	res = data ? draco_parts(data, size, &out) : 0;
	gf_filter_pid_drop_packet(ctx->ipid);
	if (!res || out.failed)
	{
		GF_LOG(GF_LOG_ERROR, GF_LOG_CODEC, ("[GltfDraco] %s\n", out.failed ? "Not enough memory" : "Damaged geometry"));
		free(out.data);
		gf_filter_pid_set_eos(ctx->opid);
		return out.failed ? GF_OUT_OF_MEM : GF_NON_COMPLIANT_BITSTREAM;
	}
	dst = gf_filter_pck_new_shared(ctx->opid, out.data, (u32)out.size, free_parts);
	if (!dst)
	{
		free(out.data);
		return GF_OUT_OF_MEM;
	}
	gf_filter_pck_set_framing(dst, GF_TRUE, GF_TRUE);
	gf_filter_pck_set_sap(dst, GF_FILTER_SAP_1);
	gf_filter_pck_send(dst);
	gf_filter_pid_set_eos(ctx->opid);
	return GF_EOS;
}

static const GF_FilterCapability GltfDracoCaps[] =
	{
		CAP_UINT(GF_CAPS_INPUT, GF_PROP_PID_STREAM_TYPE, GF_STREAM_FILE),
		CAP_STRING(GF_CAPS_INPUT, GF_PROP_PID_FILE_EXT, "gltf-draco"),
		CAP_UINT(GF_CAPS_OUTPUT, GF_PROP_PID_STREAM_TYPE, GF_STREAM_FILE),
};

GF_FilterRegister GltfDracoRegister = {
	.name = "gltfdraco",
	GF_FS_SET_DESCRIPTION("Draco decompression of glTF models")
		GF_FS_SET_HELP("This filter decompresses the geometry of glTF models stored with Draco (KHR_draco_mesh_compression). meshgltf reads the model, sends it here when it needs to, and takes it back to draw it with mesh3d.")
			.private_size = sizeof(GF_GltfDracoCtx),
	.flags = GF_FS_REG_HIDE_WEIGHT,
	SETCAPS(GltfDracoCaps),
	.configure_pid = gltfdraco_configure_pid,
	.process = gltfdraco_process,
};

const GF_FilterRegister *EMSCRIPTEN_KEEPALIVE gltfdraco_register(GF_FilterSession *session)
{
	return &GltfDracoRegister;
}

#include "filter_register.h"
__attribute__((constructor))
void register_gltfdraco(void)
{
	gf_filter_auto_register("gltfdraco", gltfdraco_register);
}
