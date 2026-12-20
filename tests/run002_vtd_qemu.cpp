// SPDX-License-Identifier: MIT
// Drives the production legacy-register transaction via qtest, with an
// isolated emulated EDU requester rather than the physical N150 GPU.
#include "../experiments/run002/VtdRegisterLease.h"
#include "../experiments/run002/VtdSecondLevel.h"
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
using namespace n150_copy;

constexpr uint64_t mmio=0xfed90000,edu=0xc1000000,oldRoot=0x300000,newRoot=0x400000;
constexpr uint64_t src=0x500000,dst=0x600000,ro=0x700000,iova=0x1000000;
alignas(4096) static uint64_t tables[6][512];
static bool owned=true;

static uint64_t q(const char* type,uint64_t addr,uint64_t value=UINT64_MAX)
{
	std::cout << type << " 0x" << std::hex << addr;
	if (value!=UINT64_MAX) std::cout << " 0x" << value;
	std::cout << std::endl;
	std::string line,status;
	if (!std::getline(std::cin,line)) std::abort();
	std::istringstream parser(line);
	parser>>status;
	if (status!="OK") {
		std::cerr<<line<<'\n';
		std::abort();
	}
	uint64_t result=0;
	parser>>std::hex>>result;
	return result;
}
static void cfg(uint32_t off,uint32_t value)
{
	q("outl",0xcf8,0x80001800|off);
	q("outl",0xcfc,value);
}
static void dance(uint64_t device,uint64_t internal,bool write)
{
	q("writeq",edu+0x80,write?internal:device);
	q("writeq",edu+0x88,write?device:internal);
	q("writeq",edu+0x90,8);
	q("writeq",edu+0x98,write?3:1);
	for (unsigned i=0;i<80;++i) {
		if (!(q("readq",edu+0x98)&1)) return;
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	std::abort();
}
int main(int argc,char** argv)
{
	const bool protection=argc>=2 && std::string(argv[1])=="protection";
	const bool four=argc==3 && std::string(argv[2])=="four";
	const auto aw=four ? VtdAw::Four : VtdAw::Three;
	cfg(0x10,edu);
	cfg(0x4,6);
	assert(uint32_t(q("readl",edu))==0x010000ed);

	VtdSlPage sl[]{{tables[2],newRoot+8192},{tables[3],newRoot+12288},
		{tables[4],newRoot+16384},{tables[5],newRoot+20480}};
	VtdSlMap maps[]{{iova,src,VtdAccess::Read},{iova+4096,dst,VtdAccess::ReadWrite},
		{iova+8192,ro,VtdAccess::Read}};
	VtdSlImage img{};
	assert(buildVtdSecondLevel(sl,4,maps,3,39,img,aw));
	assert(buildVtdDedicatedRoot({tables[0],newRoot},{tables[1],newRoot+4096},img,39,2));
	// Separate fixture only, rebind otherwise identical legacy encoding to
	// the virtual EDU device at 00:03.0. No production PCI alias is added.
	tables[1][48]=tables[1][32]; tables[1][49]=tables[1][33];
	tables[1][32]=tables[1][33]=0;
	for (unsigned i=0;i<img.used+2;++i)
		for (unsigned j=0;j<512;++j)
			if (tables[i][j]) q("writeq",newRoot+4096*i+8*j,tables[i][j]);

	q("writeq",mmio+32,oldRoot);
	q("writel",mmio+24,1u<<30);
	q("writeq",src,0x3132434455667788);
	q("writeq",dst,0x8790123465789abc);
	q("writeq",ro,0x3344556677889900);
	const VtdRegisterIo io{nullptr,
		[](void*,uint64_t e){return owned && e==7;},[](void*,uint64_t){return true;},
		[](void*,uint32_t off){return uint32_t(q("readl",mmio+off));},
		[](void*,uint32_t off){return q("readq",mmio+off);},
		[](void*,uint32_t off,uint32_t v){q("writel",mmio+off,v);return true;},
		[](void*,uint32_t off,uint64_t v){q("writeq",mmio+off,v);return true;},
		[](void*){return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now().time_since_epoch()).count());},[](void*){}};
	VtdRegisterLease lease(io);
	// Exercise a specific advertised walk. Do not mask the real CAP.
	assert(lease.arm(7,39,2) && vtdSupports(lease.supportedWalks(),aw));
	assert(img.aw==aw && tables[1][49]==(0x200u|unsigned(aw)));
	assert(lease.activate(newRoot,img.aw));
	std::cerr<<"QEMU EDU: active legacy AW="<<unsigned(aw)<<"\n";
	dance(iova,0x40000,false);
	dance(iova+4096,0x40000,true);
	assert(q("readq",dst)==0x3132434455667788 && q("readq",src)==0x3132434455667788);
	assert(lease.check(7));
	if (protection) {
		dance(iova+8192,0x40000,true);
		assert(q("readq",ro)==0x3344556677889900);
		assert(!lease.check(7) && !lease.restore() && !lease.release());
		assert(q("readq",mmio+32)==newRoot && lease.state()==VtdRegisterLease::Quarantine);
		std::cerr<<"PASS: QEMU EDU DMA write rejected on RO leaf; fault quarantines pinned root\n";
	} else {
		assert(lease.restore() && lease.release());
		assert(q("readq",mmio+32)==oldRoot && q("readl",mmio+28)==(1u<<30));
		std::cerr<<"PASS: QEMU EDU DMA PA != IOVA; legacy root and initial TES restored\n";
	}
}
