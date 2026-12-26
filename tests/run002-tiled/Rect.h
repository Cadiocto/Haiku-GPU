// SPDX-License-Identifier: MIT
#pragma once
struct BRect {
	float left,top,right,bottom;
	bool IsValid() const { return left<=right && top<=bottom; }
};
