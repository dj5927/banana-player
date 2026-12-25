#pragma once
#include "rgba_scale.h"
#include <array>
#include <iostream>
#include <memory>
#include <vector>

// Exercise the exact geometry that overran a 120x180 tight RGBA buffer with
// Ubuntu 24.04's FFmpeg 6.1 x86 SIMD conversion. Compare each visible row to
// an independently padded reference; preserve dimensions, RGB and alpha.
inline bool rgbaScaleRegression()
{
	constexpr int sw = 120, sh = 180;
	using Context = std::unique_ptr<SwsContext, decltype(&sws_freeContext)>;
	for (auto format : {AV_PIX_FMT_YUVJ420P, AV_PIX_FMT_YUVJ422P, AV_PIX_FMT_YUV420P})
	{
		const int ys = 128, cs = 64, chromaH = format == AV_PIX_FMT_YUVJ422P ? sh : sh / 2;
		std::vector<uint8_t> y((size_t)ys * sh + 64), u((size_t)cs * chromaH + 64, 90),
			v((size_t)cs * chromaH + 64, 160);
		for (int row = 0; row < sh; ++row)
			for (int x = 0; x < sw; ++x) y[(size_t)row * ys + x] = (uint8_t)(32 + (row + x) % 180);
		const uint8_t* src[4] = {y.data(), u.data(), v.data(), nullptr};
		int srcStride[4] = {ys, cs, cs, 0};
		for (auto dims : {std::array<int, 2>{120, 180}, {60, 90}, {57, 86}, {240, 360}})
		{
			const int w = dims[0], h = dims[1], flags = w < sw ? SWS_AREA : SWS_BICUBIC;
			Context ctx(sws_getContext(sw, sh, format, w, h, AV_PIX_FMT_RGBA, flags, nullptr, nullptr, nullptr), sws_freeContext);
			Context ref(sws_getContext(sw, sh, format, w, h, AV_PIX_FMT_RGBA, flags, nullptr, nullptr, nullptr), sws_freeContext);
			std::vector<uint8_t> result;
			const int refStride = ((w * 4 + 127) & ~127) + 128;
			std::vector<uint8_t> expected((size_t)refStride * h + 128, 255);
			uint8_t* dst[4] = {expected.data(), nullptr, nullptr, nullptr};
			int dstStride[4] = {refStride, 0, 0, 0};
			if (!ctx || !ref || !bp::scaleRgbaTight(ctx.get(), src, srcStride, sh, w, h, result)
				|| sws_scale(ref.get(), src, srcStride, 0, sh, dst, dstStride) != h
				|| result.size() != (size_t)w * h * 4)
				return false;
			for (int row = 0; row < h; ++row)
				if (std::memcmp(result.data() + (size_t)row * w * 4, expected.data() + (size_t)row * refStride, (size_t)w * 4) != 0)
					return false;
		}
	}
	return true;
}
