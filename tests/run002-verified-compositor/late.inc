// SPDX-License-Identifier: MIT
// Called inside the same translation unit as the verified startup test.
void portrait(Desktop& d)
{
	missing(d,0);
	for (auto& ws:d.fWorkspaces) {
		display_mode mode{};
		d.fVirtualScreen.screen.GetMode(mode);
		assert(ws.current.Set(0,nullptr,d.card.back.Bounds(),mode,0.65f)==B_OK);
	}
}

void savedChoice()
{
	for (int scenario=0;scenario<7;++scenario) {
		reset();
		Desktop d;
		portrait(d);
		if (scenario==0) d.setting.load(B_OK,{B_OK,false});
		if (scenario==1) d.setting.load(B_OK,{B_OK,true});
		if (scenario==2) safe=true;
		if (scenario==3) failVideo=true;
		if (scenario==4) failAllocation=1;
		if (scenario==5) d.setting.load(B_OK,{B_BAD_TYPE,false});
		if (scenario==6) d.setting.load(B_ERROR,{B_OK,false});
		d.Restore();
		d.Optional();
		assert(!failAllocation && !model.opens && d.fCompositor.IsSet()==(scenario==1));
		auto* initial=d.fCompositor.p;
		assert(d.SetScreenRotation(0,90)==B_OK && !d.suspended && !bitmap.paused);
		assert(!d.setting.writes && !model.opens && !d.card.fPendingDesktop);
		assert(d.fCompositor.p==initial && d.saved==1 && d.fWorkspaces[0].stored.value.rotation==90);
		assert(d.SetScreenRotation(0,90)==B_OK && d.saved==1 && d.card.notifications==1);
	}
	printf("LATE_POLICY saved_safe_bad_alloc=7 auto_attempts=0\n");
}

void restored(int angle)
{
	ScreenConfigurations saved;
	{
		reset();
		Desktop d;
		portrait(d);
		d.Optional();
		assert(d.fCompositor.IsSet() && !d.setting.writes);
		auto* original=d.fCompositor.p;
		assert(d.SetScreenRotation(0,angle)==B_OK);
		saved=d.fWorkspaces[0].stored;
		assert(saved.saved && saved.value.rotation==angle && saved.value.frame==d.card.back.Bounds());
		// Native preference changes persist for the next desktop. They do
		// not tear down the compositor underneath existing WindowBuffers.
		d.setting.SetCompositedDesktop(false);
		assert(d.fCompositor.p==original && !d.setting.NoCompositorSetting() && d.setting.writes==1);
	}
	for (int setting:{0,1,2}) {
		reset();
		Desktop d;
		portrait(d);
		d.fWorkspaces[0].stored=saved;
		d.Restore();
		assert(d.card.fRotation==angle && d.fVirtualScreen.updates==1 && !d.saved);
		assert(d.fWorkspaces[0].current.value.frame==d.card.back.Bounds());
		if (setting!=2) d.setting.load(B_OK,{B_OK,setting==1});
		d.Optional();
		assert(d.fCompositor.IsSet()==(setting!=0) && !d.setting.writes);
		assert(model.opens==unsigned(setting==2) && flipRequests==(setting==1));
		assert(!d.card.fPendingDesktop);
	}
	printf("LATE_RESTORE angle=%d explicit_off_on_missing=3\n",angle);
}

void turns(int first,int failure)
{
	reset();
	Desktop d,cpu;
	portrait(d);
	auto& hw=d.card;
	const auto& t=hw.fFrameClient.traffic();
	const auto initial=hw.back.data,panel=hw.front.data;
	model.audit=true;
	d.Restore();
	d.Optional();
	assert(t.verified==1 && t.layerFrames==0 && model.opens==1 && !hw.fPendingDesktop);
	assert(d.fCompositor.IsSet() && hw.fRotation==0 && !hw.notifications && !d.saved);
	assert(initial==hw.back.data && panel==hw.front.data && !flipRequests);
	model.audit=false;
	auto* c=d.fCompositor.p;
	Compositor stock(&cpu);
	Window top(c,95,84,171,126),base(c,25,11,549,345);
	top.layout(8,true);
	top.next=&base;
	top.alpha=172;
	top.transparent.Set(BRect(132,106,237,194));
	d.list.top=cpu.list.top=&top;
	const int other=360-first;
	assert(d.SetScreenRotation(1,first)==B_NAME_NOT_FOUND);
	assert(d.SetScreenRotation(0,45)==B_BAD_VALUE && !d.suspended && !d.saved);
	auto draw=[&](Failure f) {
		fault=f;
		cpu.card.back=hw.back;
		BRegion damage(BRect(0,0,639,399));
		for (int j=0;j<11;++j) damage.Exclude(BRect(19+52*j,32,28+52*j,43));
		BRegion original,shown,moved;
		stock._Stock(damage,moved,&original);
		c->_Composite(damage,moved,&shown);
		assert(original==shown && original==damage && hw.back.data==cpu.card.back.data);
		assert(d.fCompositor.p==c && base.card.fCompositor==c && !d.suspended && !bitmap.paused);
		assert(!flipRequests && !d.setting.writes);
		const auto a=hw.fRotation;
		if (a==0 || a==180) return;
		const Rect all{0,0,W,H};
		const auto e=hw.fDesktopGeneration;
		DesktopQueue::Receipt out{};
		assert(hw.fDesktopQueue.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
			a,e,{e,true},&all,1,out)==DesktopQueue::Transfer::Published);
		assert(out.pixels==W*H);
		for (unsigned y=0;y<H;++y) for (unsigned x=0;x<W;++x)
			assert(hw.front.data[a==90 ? x*H+H-1-y:(W-1-x)*H+y]==cpu.card.back.data[y*W+x]);
		displayed+=out.pixels;
	};
	auto turn=[&](int angle) {
		const auto epoch=hw.fDesktopGeneration;
		const auto controls=t.controls;
		const auto touched=d.saved;
		assert(d.SetScreenRotation(0,angle)==B_OK && hw.fRotation==angle);
		assert(hw.fDesktopGeneration==epoch+1 && d.saved==touched+1 && d.changed==d.saved);
		assert(d.fWorkspaces[0].stored.value.rotation==angle && d.fCompositor.p==c);
		assert(t.controls==controls && model.opens==1 && !bitmap.paused && !d.suspended);
		for (const auto& ws:d.fWorkspaces) assert(ws.current.value.frame==hw.back.Bounds());
	};
	draw(NoFailure);
	assert(t.verified==1 && t.issued==1 && hw.front.data==panel);
	turn(first);
	assert(hw.fPendingDesktop==hw.fDesktopGeneration);
#ifdef HAVE_DEFERRED
	draw(Deferred);
	assert(hw.fVerifiedDesktop==1 && hw.fPendingDesktop==2 && t.verified==1 && !t.failed);
#endif
	draw(NoFailure);
	assert(hw.fVerifiedDesktop==2 && !hw.fPendingDesktop && t.verified==2 && t.splitFrames==1);
	// A repeated quarter-turn can keep the same allocation on RGBA panels.
	// Regardless of address, the new epoch needs its own accepted packet.
	hw.front.format=B_RGBA32;
	const auto* pixels=hw.back.Bits();
	turn(other);
	assert(hw.back.Bits()==pixels);
	draw(NoFailure);
	assert(t.verified==3 && !t.keptFrames && hw.fVerifiedDesktop==3 && !hw.fPendingDesktop);
	turn(0);
	draw(NoFailure);
	turn(180);
	draw(NoFailure);
	assert(t.verified==3 && t.issued==3 && hw.fPendingDesktop==5);
	turn(first);
	draw(NoFailure);
	assert(t.verified==4 && hw.fVerifiedDesktop==6 && !hw.fPendingDesktop);
	hw.front.format=B_RGB32;
	if (failure==0) {
		turn(other);
		draw(LostAfter);
		assert(t.failed==1 && t.issued==5 && model.closes==1);
	} else if (failure==1) {
		// An unrelated mode remap breaks the rotation chain.
		assert(hw._UpdateBackBuffer()==B_OK);
		turn(other);
		draw(NoFailure);
		assert(!t.failed && t.issued==4);
	} else {
		// Allocation failure keeps the last CPU buffer/pixels but still
		// invalidates the acceleration epoch. No second allocation.
		failAllocation=1;
		const auto writes=d.saved;
		const auto epoch=hw.fDesktopGeneration;
		const auto* pixels=hw.back.Bits();
		const auto old=hw.back.data;
		assert(d.SetScreenRotation(0,other)==B_NO_MEMORY && hw.fRotation==first);
		assert(!bitmap.paused && !d.suspended && d.saved==writes && !failAllocation);
		assert(hw.fBackBuffer.IsSet() && hw.back.Bits()==pixels && hw.back.data==old);
		assert(hw.fDesktopGeneration==epoch+1 && !hw.fPendingDesktop);
		draw(NoFailure);
		assert(!t.failed && t.issued==4);
	}
	assert(hw.fVerifiedDesktop==UINT64_MAX && t.verified==4);
	const auto controls=t.controls;
	assert(d.SetScreenRotation(0,360-hw.fRotation)==B_OK);
	draw(NoFailure);
	assert(t.controls==controls && hw.fVerifiedDesktop==UINT64_MAX && model.opens==1);
	printf("LATE_TURN first=%d loss=%d proof=1 split=3 replay=0 cpu_continues=1\n",first,failure);
}

void late()
{
	savedChoice();
	noProof(0);
	for (int a:{90,270}) {
		restored(a);
		for (int loss=0;loss<3;++loss)
			turns(a,loss);
	}
}
