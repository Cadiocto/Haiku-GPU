// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
enum color_space { B_RGB32=1, B_RGB16=2 };
struct rgb_color { uint8_t red,green,blue,alpha; };
