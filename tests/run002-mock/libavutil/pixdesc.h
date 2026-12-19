// SPDX-License-Identifier: MIT
#include "frame.h"
#define AV_PIX_FMT_FLAG_HWACCEL 8
struct AVPixFmtDescriptor { unsigned flags; };
const AVPixFmtDescriptor* av_pix_fmt_desc_get(AVPixelFormat);
