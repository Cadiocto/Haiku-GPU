#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run the pinned private player's converter chain against a generated PCM source.
set -euo pipefail
app=$(realpath -e "${1:?pass disposable tree after stage-direct-app.py}")
here=$(cd "$(dirname "$0")" && pwd)
audio="$app/src/apps/mediaplayer/media_node_framework/audio"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat >"$tmp/SupportDefs.h" <<'CPP'
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
using int8 = int8_t;
using uint8 = uint8_t;
using uchar = unsigned char;
using int16 = int16_t;
using uint16 = uint16_t;
using int32 = int32_t;
using uint32 = uint32_t;
using int64 = int64_t;
using uint64 = uint64_t;
using bigtime_t = int64_t;
using status_t = int32_t;
using type_code = uint32_t;
enum { B_OK, B_NO_INIT, B_NO_MEMORY, B_BAD_VALUE, B_ERROR };
#define B_HOST_IS_BENDIAN 0
CPP
cat >"$tmp/MediaDefs.h" <<'CPP'
#pragma once
#include "SupportDefs.h"
enum { B_MEDIA_RAW_AUDIO = 1, B_MEDIA_BIG_ENDIAN, B_MEDIA_LITTLE_ENDIAN };
struct media_raw_audio_format {
    enum { B_AUDIO_FLOAT = 0x24, B_AUDIO_INT = 4, B_AUDIO_SHORT = 2,
           B_AUDIO_UCHAR = 0x11, B_AUDIO_CHAR = 1, B_AUDIO_SIZE_MASK = 15 };
    float frame_rate;
    uint32 channel_count, format, byte_order;
    size_t buffer_size;
};
struct media_format {
    uint32 type;
    struct { media_raw_audio_format raw_audio; } u;
};
CPP
cat >"$tmp/ByteOrder.h" <<'CPP'
#pragma once
#include "SupportDefs.h"
enum { B_ANY_TYPE, B_INT16_TYPE, B_INT32_TYPE, B_FLOAT_TYPE, B_SWAP_ALWAYS };
inline void swap_data(type_code, void*, size_t, int) { abort(); }
CPP
python3 -B "$here/audio-interval.py" "$app" "$tmp/schedule.inc"
read -r -a flags <<< "${PLAYBACK_FLAGS:--fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all}"
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -fno-strict-aliasing -O2 \
    -I"$tmp" -I"$audio" "${flags[@]}" "$here/audio-phase.cpp" \
    "$audio"/Audio{Reader,Adapter,Resampler,VolumeConverter,FormatConverter,ChannelConverter}.cpp \
    -Wl,--wrap=_ZnamRKSt9nothrow_t -o "$tmp/phase"
"$tmp/phase"
