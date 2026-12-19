// SPDX-License-Identifier: MIT
#include "Run002Report.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

static const char* evidence(uint32_t state)
{
	switch (state) {
		case N150_CONFIRMED: return "confirmed";
		case N150_REJECTED: return "rejected";
		default: return "unknown";
	}
}

int main()
{
	const int fd = open(RENKU_N150_REPORT_FILE,O_RDONLY);
	if (fd < 0) { perror(RENKU_N150_REPORT_FILE); return 1; }
	n150_probe_report r{};
	auto* bytes = reinterpret_cast<char*>(&r);
	size_t have = 0;
	while (have < sizeof(r)) {
		const ssize_t n = read(fd,bytes + have,sizeof(r) - have);
		if (n < 0 && errno == EINTR) continue;
		if (n <= 0) break;
		have += n;
	}
	char extra;
	const bool eof = read(fd,&extra,1) == 0;
	close(fd);
	if (have != sizeof(r) || !eof || r.magic != N150_REPORT_MAGIC
		|| r.version != N150_REPORT_VERSION || r.bytes != sizeof(r) || r.drhdCount > 16
		|| r.submissionEnabled) {
		fputs("invalid or incompatible no-submit report\n",stderr);
		return 2;
	}
	printf("RENKU-N150 RUN002 read-only report v%u\n",r.version);
	printf("pci_8086_46d4_1e50_8039=%s source=pci.bus_manager matches=%u revision=%u\n",
		evidence(r.device),r.deviceMatches,r.revision);
	printf("dmar=%s source=ACPICA DRHD=%u RMRR=%u address_bits=%u\n",
		evidence(r.dmar),r.drhdCount,r.rmrrCount,r.hostAddressBits);
	printf("firmware_scope_0000_00_02_0=%s source=DMAR (not an OS attachment)\n",evidence(r.firmwareCoverage));
	for (unsigned i = 0; i < r.drhdCount; ++i) {
		const auto& u = r.units[i];
		printf("drhd[%u]: segment=%u endpoint=%u include_all=%u vtd_sample=%s VER=%08x GSTS=%08x\n",
			i,u.segment,u.endpoint,u.includeAll,evidence(u.sample),u.version,u.status);
	}
	printf("vtd_snapshot=%s identity_dma_candidate=%s\n",evidence(r.vtd),evidence(r.identityDma));
	printf("boot_layout=%s boot_area=%s stride=%u active_scanout=%s\n",
		evidence(r.bootLayoutMatch),evidence(r.bootAreaMatch),r.bootStride,evidence(r.activeScanout));
	printf("protected_dma_ranges=%s dma_owner=%s ggtt_owner=%s bcs_owner=%s bcs_context_46d4=%s\n",
		evidence(r.protectedRanges),evidence(r.dmaOwner),evidence(r.ggttOwner),
		evidence(r.bcsOwner),evidence(r.bcsContext));
	printf("submission_enabled=0 hardware_acceleration_tested=0 blocker_code=%u\n",r.blocker);
	return ferror(stdout) ? 3 : 0;
}
