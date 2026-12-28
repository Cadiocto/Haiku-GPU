// SPDX-License-Identifier: MIT
#pragma once
enum class Case16 {
	Normal, Before, Client, Long, Desktop, NoService, NoProfile, Shutdown,
	NoReceipt, OldReceipt, BadPixels, Clock, LostOwner, Restore, BeforeLoad,
	Live
};
extern Case16 scenario16;
int m2Client();
