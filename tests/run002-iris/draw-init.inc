// SPDX-License-Identifier: MIT
// Mesa 236dab66, N150-Iris-cpu-19, artifact 18168020889. The two
// initializer layouts, object identities, VAs and terminal writes come
// from client-draw-1.txt and draw-layout-1.txt. Rebuild the other words
// using the common cold setup and ISP/fine tail in cold-layout.txt.
// No draw commands, shader or indirect state are substituted here.
namespace {
static void drawSetupPair(unsigned seed=0,bool texture=false)
{
	win::use=true;
	old.count=1;
	old.pages[0].physical=0x1000000;
	assert(preserveIdentity(plan,{0xe00000,4096}));
	assert(win::globals.reserve(epoch,win::dma,{exclusions,exclusions})==B_OK);
	// The observed drawing request is larger than the compute fixture.
	alignas(4096) static uint64_t payload[2048][512];
	banks[1]=payload[0];
	nPages[1]=2048;
	auto graphics=domain;
	graphics.grant.bytes=4096*(4+nPages[0]+nPages[1]+nPages[2]);
	assert(owner.reserve(graphics,plan,128,2048,128,3)==B_OK && opened==3);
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
	if (seed) {
		shared_test::scene(texture,seed,objs);
		assert(owner.releaseGeneration(epoch,{9,5,75}) && owner.cleanForOpen(&old,epoch,plan));
		attached=false;
		assert(win::globals.discard()==B_OK && owner.discard()==B_OK);
		return;
	}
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
	// #19 and #20 client-draw-1, request 3. Reproduce the twelve BO
	// identities, lengths, VAs, permissions and all post-sync fields.
	// Omit the unvalidated shader and commands. This is a negative
	// admission test, never a simulated draw or executable replacement.
	alignas(4096) static uint64_t fixture[1316][512];
	Binding draw[]={{8,131072,0x7effddc000,false,fixture[0]},
		{3,4096,0x7effdff000,true,fixture[32]},
		{28,65536,0xfffdf000,false,fixture[33]},
		{27,2097152,0x7effa00000,false,fixture[49]},
		{29,65536,0x27fff0000,false,fixture[561]},
		{6,65536,0x1ff7ef000,false,fixture[577]},
		{5,524288,0x13f780000,false,fixture[593]},
		{24,8192,0x7effcf0000,true,fixture[721]},
		{25,65536,0xfffef000,false,fixture[723]},
		{26,262144,0x7effc80000,false,fixture[739]},
		{1,2097152,0x7effe00000,false,fixture[803]},
		{7,4096,0x7effdfe000,true,fixture[1315]}};
	identifier(fixture[32]);
	const auto pipe=[](unsigned offset,unsigned flags,uint64_t address,uint32_t value=0) {
		const auto header=(offset==152 || offset==1140) ? 0x7a000204u:0x7a000004u;
		uint32_t words[]={header,flags,uint32_t(address),uint32_t(address>>32),value,0};
		memcpy(reinterpret_cast<uint8_t*>(fixture[0])+offset,words,sizeof(words));
	};
	const auto wa=draw[1].gpuVa+128;
	pipe(40,0x107021,wa);
	pipe(152,0x104404,wa);
	pipe(420,0x40107021,wa);
	pipe(1140,0x104404,wa);
	pipe(1300,0x4000,wa);
	pipe(2120,0x4000,wa);
	pipe(2436,0x10007021,draw[11].gpuVa,1);
	reinterpret_cast<uint32_t*>(fixture[0])[2460/4]=0x05000000;
	setup.objects=draw;
	setup.context=2;
	setup.slot=0;
	assert(owner.writerTransition(setup,second,1));
	assert(!owner.writerTransition(setup,first,1) && !owner.writerTransition(setup,second,2)
		&& !owner.writerTransition(setup,{9,2,71},1) && !owner.writerTransition(setup,{10,2,72},1));
	for (unsigned i=0;i<7;++i) {
		auto changed=setup;
		if (!i) changed.generation++;
		else if (i==1) changed.context=0;
		else if (i==2) changed.context=1;
		else if (i==3) changed.vm++;
		else if (i==4) changed.sequence++;
		else if (i==5) changed.slot=1;
		else changed.previousCookie=72;
		assert(!owner.writerTransition(changed,second,1));
	}
	reject(0,2464,12,"command");
	assert(owner.writerTransition(setup,second,1));
	assert(!fixture[1315][0] && !fixture[32][16] && !fixture[721][0]);
	assert(owner.releaseGeneration(epoch,second) && owner.cleanForOpen(&old,epoch,plan));
	attached=false;
	assert(win::globals.discard()==B_OK && owner.discard()==B_OK);
}
}
