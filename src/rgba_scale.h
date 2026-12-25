#pragma once
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <vector>
extern "C" {
#include <libswscale/swscale.h>
}

namespace bp
{
	// swscale 6.1.x can write a full SIMD vector past the visible row (observed:
	// yuvj420p 120x180 -> RGBA writes 32 bytes after a tightly packed buffer).
	// Give every row its own padding, then compact in place; PageImage still
	// exposes exactly width * height * 4 bytes and uses no second image buffer.
	inline bool scaleRgbaTight(SwsContext* sws, const uint8_t* const src[4], const int srcStride[4],
		int srcH, int w, int h, std::vector<uint8_t>& out)
	{
		if (!sws || w <= 0 || h <= 0 || w > (std::numeric_limits<int>::max() - 128) / 4) return false;
		const int row = w * 4;
		const int stride = ((row + 63) & ~63) + 64;
		if ((size_t)h > (std::numeric_limits<size_t>::max() - 64) / (size_t)stride) return false;
		out.assign((size_t)stride * h + 64, 255);
		uint8_t* dst[4] = {out.data(), nullptr, nullptr, nullptr};
		int dstStride[4] = {stride, 0, 0, 0};
		if (sws_scale(sws, src, srcStride, 0, srcH, dst, dstStride) != h)
		{
			out.clear();
			return false;
		}
		for (int y = 1; y < h; ++y)
			std::memmove(out.data() + (size_t)y * row, out.data() + (size_t)y * stride, row);
		out.resize((size_t)row * h);
		return true;
	}
}
