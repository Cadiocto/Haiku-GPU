// SPDX-License-Identifier: MIT
// Mesa 236dab66, N150-Iris-cpu-19, artifact 18168020889. The two
// initializer layouts, object identities, VAs and terminal writes come
// from client-draw-1.txt and draw-layout-1.txt. Rebuild the other words
// using the common cold setup and ISP/fine tail in cold-layout.txt.
// No draw commands, shader or indirect state are substituted here.
namespace {
static void drawSetupPair()
{
	win::use=true;
	old.count=1;
	old.pages[0].physical=0x1000000;
	assert(preserveIdentity(plan,{0xe00000,4096}));
	assert(win::globals.reserve(epoch,win::dma,{exclusions,exclusions})==B_OK);
	assert(owner.reserve(domain,plan,128,1024,128,3)==B_OK && opened==3);
	attached=true;
	memset(file,0,sizeof(file));
	identifier(file[32]);
	Binding objs[]={{16,131072,0x7effd79000,false,file[0]},
		{3,4096,0x7effdff000,true,file[32]},
		{1,2097152,0x7effe00000,false,file[33]},
		{15,4096,0x7effd99000,true,file[545]},
		{5,524288,0x13f780000,false,file[546]},
		{14,16384,0x7effd96000,true,file[674]},
		{6,65536,0x1ff7ef000,false,file[678]},
		{13,65536,0xfffef000,false,file[694]},
		{29,65536,0x27fff0000,false,file[710]}};
	auto* batch=reinterpret_cast<uint32_t*>(file[0]);
	frame(batch,0,448,objs);
	batch[420/4+2]=uint32_t(objs[3].gpuVa);
	const Ticket first{9,1,71},second{9,2,72};
	win::frame({9,1,1,1,0,448,4,objs,0},first,{},1);
	assert(file[545][0]==1);
	objs[0]={18,131072,0x7effd58000,false,file[0]};
	objs[3]={17,4096,0x7effd78000,true,file[545]};
	file[545][0]=0;
	memset(file[0],0,131072);
	frame(batch,1,768,objs);
	memmove(batch+284/4,batch+688/4,76);
	memset(batch+360/4,0,768-360);
	batch[332/4+2]=uint32_t(objs[3].gpuVa);
	Job setup{9,2,1,1,0,360,4,objs,1};
	const auto refused=[&] {
		const auto rc=win::desktop.submitIris(win::globals,owner,win::gate,win::platform,
			win::quiet,win::screen,nullptr,0,profile,setup,second,{},100);
		assert(rc==Event::Refused && win::desktop.close() && owner.releasable());
		assert(!win::held && !win::bound && !win::regs[0x550/4] && !file[545][0]);
		assert(win::desktop.retiredIris(epoch,first));
	};
	for (unsigned i=0;i<90;++i) {
		batch[i]^=1;
		refused();
		batch[i]^=1;
	}
	setup.count=5;
	refused();
	setup.count=4;
	setup.previousCookie=71;
	refused();
	setup.previousCookie=0;
	objs[2].handle=31;
	refused();
	objs[2].handle=1;
	file[33][0]=1;
	refused();
	file[33][0]=0;
	setup.context=2;
	refused();
	setup.context=1;
	static uint8_t program[65536]{1};
	win::frame(setup,second,{program,sizeof(program)},2,true);
	assert(file[545][0]==1 && !result[5][0]);
	// Distinguish an invalid slot from an unsupported render. A stale
	// initializer, an alternate object count or a different command
	// length cannot turn an ordinary slot 0 draw into a control dispatch.
	setup.sequence=3;
	const auto stored=win::sets;
	const auto reject=[&](unsigned slot,unsigned bytes,unsigned count,const char* expected) {
		const char* stage=nullptr;
		auto j=setup;
		j.slot=slot;
		j.bytes=bytes;
		j.count=count;
		assert(win::desktop.submitIris(win::globals,owner,win::gate,win::platform,
			win::quiet,win::screen,nullptr,0,profile,j,{9,3,73},{},100,&stage)==Event::Refused);
		assert(stage && !strcmp(stage,expected));
		assert(win::sets==stored && win::desktop.retiredIris(epoch,second));
		assert(win::desktop.close() && owner.releasable() && !win::held && !win::bound);
	};
	reject(2,360,4,"gate");
	reject(0,360,4,"command");
	reject(0,2464,4,"command");
	reject(0,2048,5,"command");
	reject(1,360,4,"command");
	puts("PASS Iris render slot after shaderless compute reached command, no LOAD, old receipt intact");
	assert(owner.releaseGeneration(epoch,second) && owner.cleanForOpen(&old,epoch,plan));
	attached=false;
	assert(win::globals.discard()==B_OK && owner.discard()==B_OK);
}
}
