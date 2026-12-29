// SPDX-License-Identifier: MIT
// Reuse TL18's private AVC register/TileY model, including its independent
// mapping, malformed-reference, timeout, CSB, GGTT and close assertions.
#define N150_VCS_IP_TEST
#include "../../run002-vcs-owner/main.cpp"

void modelRead(renku_vld_control& q)
{
    // Do not synthesize a reply. This is the real render driver's READ on
    // the same delegated file used by ip::control for SUBMIT and WAIT.
    assert(q.in.op==RENKU_VLD_READ && q.in.sequence==ip::retiredCount);
    assert(ip::issue(q)==B_OK && q.out.bytes==q.in.bytes);
}
