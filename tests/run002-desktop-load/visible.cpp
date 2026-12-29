// SPDX-License-Identifier: MIT
// Full staged _Composite vs upstream CPU and a separately rotated RGB panel.
#include "visible-kit.h"

namespace {
using namespace n150_render;
struct Pen {
	DrawState state;
	View parent,view;
	Link link;
	Owner owner{&link};
	Painter painter;
	DrawingEngine engine;
	BView api{&owner,&view,&engine};
	Pen(HWInterface* card,BRegion& clip,int x=0,int y=0)
		:painter(card->DrawingBuffer(),clip,x,y),engine{&painter,card} {
		parent.fFrame={40,20,900,650};
		view.fParent=&parent;
		view.fFrame={37,28,639,399};
		view.fScrollingOffset={7,6};
		state.fCombinedOrigin={0.25f,0.5f};
		view.fDrawState=&state;
		engine.SetDrawState(&state,0,0);
	}
};

uint64_t totalPixels=0;
void display(AccelerantHWInterface& hw,const BRegion& damage,
	const std::vector<uint32>& expected,std::vector<uint32>& panel)
{
	assert(hw.back.data==expected && hw.front.data==panel);
	std::vector<Rect> boxes;
	unsigned pixels=0;
	for (int i=0;i<damage.CountRects();++i) {
		const auto b=damage.RectAtInt(i);
		boxes.push_back({b.left,b.top,unsigned(b.right-b.left+1),unsigned(b.bottom-b.top+1)});
		for (int y=b.top;y<=b.bottom;++y) for (int x=b.left;x<=b.right;++x) {
			panel[hw.fRotation==90 ? x*H+H-1-y:(W-1-x)*H+y]=expected[y*W+x];
			++pixels;
		}
	}
	DesktopQueue::Receipt out{};
	assert(hw.fDesktopQueue.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
		hw.fRotation,1,{1,true},boxes.data(),boxes.size(),out)==DesktopQueue::Transfer::Published);
	assert(out.pixels==pixels && hw.front.data==panel && hw.back.data==expected);
	totalPixels+=pixels;
}

void direct(unsigned angle)
{
	model={};
	AccelerantHWInterface hw;
	hw.fRotation=angle;
	auto expected=hw.back.data,panel=hw.front.data;
	BRegion clip;
	Pen pen(&hw,clip);
	const auto& t=hw.fFrameClient.traffic();
	unsigned cases=0;
	// AS_FILL_RECT rounds both ends down after scale. AS_FILL_REGION
	// transforms the lower-right *exclusive* corner and re-bands.
	for (const float scale:{0.75f,1.0f,1.25f,2.0f}) for (bool region:{false,true}) {
		pen.state.fCombinedScale=scale;
		clip.Set(BRect(76,51,682,451));
		clip.Exclude(BRect(128,70,168,157));
		clip.Exclude(BRect(195,58,210,185));
		const BRect source(0,0,301,199);
		BRegion src(source);
		if (region) src.Exclude(BRect(0,105,301,121));
		const auto before=t;
		pen.painter.high=make_color(29+cases,94,186);
		unsigned pixels=0;
		for (int y=51;y<=451;++y) for (int x=76;x<=682;++x) {
			if ((x>=128 && x<=168 && y>=70 && y<=157)
				|| (x>=195 && x<=210 && y>=58 && y<=185)) continue;
			if (region) {
				const double ox=scale==1 ? 70:70.25,oy=scale==1 ? 42:42.5;
				if (x>std::ceil(ox+scale*302-1)
					|| y>std::ceil(oy+scale*200-1)
					|| (y>std::ceil(oy+scale*105-1) && y<std::floor(oy+scale*122)))
					continue;
			} else if (x>std::floor(70.25+scale*301) || y>std::floor(42.5+scale*199))
				continue;
			expected[y*W+x]=0xff005ebau | ((29+cases)<<16);
			++pixels;
		}
		hw.dirty.MakeEmpty();
		if (region) pen.api.FillRegion(&src);
		else pen.api.FillRect(source);
		assert(t.verified==before.verified+1 && t.issued==before.issued+1
			&& t.pixels==before.pixels+pixels && !pen.painter.stock);
		display(hw,hw.dirty,expected,panel);
		++cases;
	}
	// 4 x 4 intersections fit, 5 x 4 must not submit a partial frame.
	clip.MakeEmpty();
	for (int i=0;i<4;++i) clip.Include(BRect(80+i*90,50,159+i*90,340));
	BRegion rows;
	pen.state.fCombinedScale=1;
	for (int i=0;i<4;++i) rows.Include(BRect(0,20+i*50,399,59+i*50));
	const auto blits=model.blits;
	pen.api.FillRegion(&rows);
	assert(model.blits==blits+16 && !pen.painter.stock);
	clip.Include(BRect(444,50,468,340));
	pen.painter.high=make_color(0x71,0x04,0x33);
	auto after16=hw.back.data;
	pen.api.FillRegion(&rows);
	assert(model.blits==blits+16 && pen.painter.stock==4 && hw.back.data!=after16);
	assert(hw.back.data[81*W+125]==0xff710433 && hw.back.data[81*W+165]==after16[81*W+165]);
	for (unsigned fault=0;fault<9;++fault) {
		pen.state.masked=fault==0;
		pen.state.subpixel=fault==1;
		pen.painter.identity=fault!=2;
		pen.painter.mode=fault==3 ? B_OP_ALPHA:B_OP_COPY;
		pen.engine.fHasRendererOffset=fault==4;
		pen.painter.high.alpha=fault==5 ? 254:255;
		hw.fFlipping=fault==6;
		hw.fFloatingOverlaysLock.fail=fault==7;
		pen.engine.SetDrawState(&pen.state,0,0);
		const auto calls=pen.painter.stock;
		pen.api.FillRect({0,0,400,300},fault==8 ? pattern{}:B_SOLID_HIGH);
		assert(pen.painter.stock==calls+1 && model.blits==blits+16 && t.failed==0);
	}
	model.drop=true;
	pen.painter.high=make_color(0x9a,0x38,0x76);
	pen.api.FillRect({0,0,400,300});
	assert(t.failed==1 && t.issued==cases+2 && !model.open && hw.front.data==panel
		&& hw.back.data[81*W+125]==0xff9a3876 && hw.back.data[81*W+165]==after16[81*W+165]);
	pen.api.FillRect({0,0,400,300});
	assert(t.issued==cases+2 && model.opens==1 && model.closes==1);
	printf("VIEW angle=%u scales=4 checked=%u batch16=1 fallback20=1 refusals=9 lost_no_replay=1\n",
		angle,cases);
}

// A malformed base can have the correct *area* and still be missing
// pixels. Make the overlap land on the smallest, omitted rectangle.
void reject(Compositor& c,Window& front,Window& bottom)
{
	Compositor::Layer near{},far{};
	near.window=&front; far.window=&bottom;
	near.alpha=far.alpha=255;
	auto saved=c.fLayers;
	c.fBandTarget=&c.fDesktop->card.back;
	c.fBandLayerCount=2;
	c.fLayers={&near,&far};
	auto& hw=c.fDesktop->card;
	auto logical=hw.back.data,panel=hw.front.data;
	const auto& t=hw.fFrameClient.traffic();
	const auto before=t.attempted;
	BAutolock owner(hw.fFloatingOverlaysLock);
	for (int i=0;i<13;++i) {
		BRegion bg,bands(BRect(80,100,359,209));
		near.region.Set(BRect(80,100,199,209));
		far.region.Set(BRect(200,100,359,209));
		near.opaque=near.region;
		far.opaque=far.region;
		c.fBandBackground=&bg;
		switch (i) {
			case 0: near.opaque.Exclude(BRect(133,121,134,122)); break;
			case 1: near.opaque.Include(BRect(136,210,139,220)); break;
			case 2: near.clear.Set(BRect(95,102,105,112)); break;
			case 3: near.clear.MakeEmpty(); near.splitOpaque=true; break;
			case 4: near.splitOpaque=false; front.missing=true; break;
			case 5: front.missing=false; near.opaque.MakeEmpty(); near.region.MakeEmpty(); break;
			case 6: near.glass=near.opaque; break;
			case 7: near.glass.MakeEmpty(); far.shadow=near.opaque; break;
			case 8: far.shadow.MakeEmpty(); bands.Exclude(BRect(201,131,201,131)); break;
			case 9:
				near.opaque.MakeEmpty();
				for (int k=0;k<16;++k) near.opaque.Include(BRect(80+k*7,100,84+k*7,209));
				near.opaque.Include(BRect(196,120,196,120));
				near.region=near.opaque;
				far.opaque=bands;
				far.opaque.Exclude(&near.opaque);
				far.opaque.Include(BRect(196,120,196,120));
				far.opaque.Exclude(BRect(327,123,327,123));
				far.region=far.opaque;
				break;
		}
		if (i==10) c.fBandLayerCount=3;
		if (i==11) c.fBandBackground=&bands;
		if (i==12) c.fBandTarget=nullptr;
		const BRegion original(bands);
		assert(!c._ComposeDesktop(bg,bands) && t.attempted==before);
		assert(hw.back.data==logical && hw.front.data==panel && original==bands);
		c.fBandTarget=&hw.back;
		c.fBandLayerCount=2;
	}
	c.fLayers=saved;
}

uint32 mix(uint32 src,uint32 dst,unsigned alpha)
{
	uint32 result=dst&0xff000000;
	for (int j=0;j<24;j+=8) {
		const unsigned a=(src>>j)&255,b=(dst>>j)&255;
		result|=((alpha*a+(255-alpha)*b+127)/255)<<j;
	}
	return result;
}

void composed(unsigned angle)
{
	model={};
	Desktop desktop,reference;
	Compositor comp(&desktop),stock(&reference);
	Window base(&comp,23,19,584,356),top(&comp,80,100,155,119),middle(&comp,105,83,370,172);
	auto& hw=desktop.card;
	hw.fRotation=angle;
	auto panel=hw.front.data;
	const auto& t=hw.fFrameClient.traffic();
	reject(comp,top,base);
	top.next=&middle; middle.next=&base;
	middle.hidden=true;
	desktop.list.top=reference.list.top=&top;
	BRegion visible(BRect(0,0,639,399)),moved;
	unsigned frames=0,wakeSaved=0;
	auto draw=[&](const BRegion& damage,bool expected,bool small=false,bool checkAlpha=false) {
		BRegion shown,oracle;
		comp.damage.MakeEmpty();
		stock.damage.MakeEmpty();
		hw.pending=reference.card.pending=false;
		const auto before=t;
		const auto old=wakes;
		stock._Stock(damage,moved,&oracle);
		const auto baseline=wakes-old;
		comp._Composite(damage,moved,&shown);
		assert((shown==oracle) && (shown==damage) && (comp.damage==stock.damage));
		assert(hw.pending && reference.card.pending && !hw.parallel.held && !hw.fFloatingOverlaysLock.held);
		if (t.verified+t.keptFrames!=before.verified+before.keptFrames+expected)
			fprintf(stderr,"mismatch frame %u expected=%u attempted=%d rejected=%d verified=%d\n",
			frames,unsigned(expected),int(t.attempted-before.attempted),int(t.rejected-before.rejected),int(t.verified-before.verified));
		assert(t.verified+t.keptFrames==before.verified+before.keptFrames+expected);
		if (small) {
			assert(baseline==3 && wakes==old+baseline && damage.Frame().IntegerWidth()>600 && damage.Frame().IntegerHeight()>350);
			wakeSaved+=baseline;
		}
		if (checkAlpha) {
			const auto& a=top.card.fBuffer;
			const auto& b=base.card.fBuffer;
			for (int y=100;y<=218;++y) for (int x=80;x<=234;++x) {
				const uint32 s=a.data[(y-100)*a.pitch+x-80],d=b.data[(y-19)*b.pitch+x-23];
				const unsigned cover=top.transparent.Contains(x,y) ? (s>>24)*top.alpha/255:top.alpha;
				const auto pixel=!top.transparent.Contains(x,y) && top.alpha==255 ? s:mix(s,d,cover);
				assert(hw.back.data[y*W+x]==pixel);
			}
		}
		display(hw,shown,reference.card.back.data,panel);
		++frames;
	};
	// Fail allocation of the second visible layer. A partial scene
	// must not become a successful background fill or be presented.
	failLayer=2;
	moved.Set(BRect(118,140,147,153));
	BRegion pending;
	comp._Composite(visible,moved,&pending);
	assert(!failLayer && !pending.CountRects() && !t.attempted && !hw.pending);
	assert(comp.damage==visible && comp.fMoved==moved && hw.back.data==reference.card.back.data
		&& !hw.parallel.held && !comp.fDamageLock.held);
	comp.fMoved.MakeEmpty();
	draw(visible,true);
	moved.MakeEmpty();
	draw(visible,true);
	assert(t.keptFrames==1 && t.verified==1);
	top.alpha=143;
	draw(visible,true,true,true);
	top.transparent.Set(BRect(87,110,227,201));
	draw(visible,true,true,true);
	top.alpha=255;
	draw(visible,true,true,true);
	top.layout(12,true);
	draw(visible,true,true);
	top.layout(7,true,true);
	draw(visible,true,true);
	// A composited view must touch just the window buffer and report
	// its own damage. The first frame command comes from _Composite.
	BRegion clip(top.card.fBuffer.Frame());
	clip.Exclude(BRect(108,105,126,207));
	Pen pen(&top.card,clip,80,100);
	const auto prev=t;
	const auto old=hw.back.data;
	comp.damage.MakeEmpty();
	pen.state.fCombinedScale=1.25;
	pen.api.FillRect({0,0,200,170});
	assert(pen.painter.stock==1 && comp.damage==clip && t.issued==prev.issued && hw.back.data==old);
	assert(top.card.fBuffer.data[51*top.card.fBuffer.pitch+11]==0xff5581a7);
	const BRegion clientDamage(comp.damage);
	draw(clientDamage,true);
	middle.hidden=false;
	middle.alpha=150;
	auto& a=top.card.fBuffer;
	for (unsigned i=0;i<40;++i) {
		a.fLeft=70+(i*29)%200;
		a.fTop=75+(i*11)%95;
		top.layout(i%3==0 ? 11:0,i%5==1,i%10==1);
		top.transparent.Set(BRect(a.fLeft+8,a.fTop+7,a.fLeft+113,a.fTop+90));
		top.alpha=i%4==0 ? 127:255;
		middle.alpha=i%2==0 ? 255:137;
		middle.hidden=i%6==0;
		middle.underStack=i%9==0;
		BRegion damage(visible);
		for (int j=0;j<9;++j) damage.Exclude(BRect(27+j*59,49+i,35+j*59,57+i));
		draw(damage,true);
	}
	assert(t.splitFrames>0 && t.splitRects>0 && t.splitPixels>0);
	top.transparent.MakeEmpty(); top.layout();
	top.alpha=255; middle.hidden=true;
	top.updating.Set(BRect(a.fLeft+3,a.fTop+3,a.fLeft+100,a.fTop+68));
	draw(visible,true);
	assert(comp.damage==top.updating);
	moved=top.updating;
	draw(visible,true);
	assert(!comp.damage.CountRects());
	moved.MakeEmpty(); top.updating.MakeEmpty();
	top.ready=false; draw(visible,true); top.ready=true;
	top.direct=true; draw(visible,false); top.direct=false;
	a.valid=false; draw(visible,false); a.valid=true;
	a.fWidth-=4; draw(visible,false);
	top.alpha=137;
	top.transparent.Set(BRect(a.fLeft+a.fWidth,a.fTop,a.fLeft+a.fWidth+3,a.fTop+18));
	draw(visible,false);
	top.transparent.MakeEmpty(); top.alpha=255;
	a.fWidth+=4;
	hw.fFlipping=true; draw(visible,false); hw.fFlipping=false;
	hw.fFloatingOverlaysLock.fail=true; draw(visible,false); hw.fFloatingOverlaysLock.fail=false;
	// A dropped reply cannot activate the CPU split or reduce screen damage.
	top.layout(9,true);
	model.drop=true;
	BRegion fragments(visible);
	for (int k=0;k<13;++k) fragments.Exclude(BRect(36+k*42,20,42+k*42,57));
	const auto before=t;
	draw(fragments,false);
	assert(t.failed==1 && t.splitFrames==before.splitFrames && !model.open);
	draw(fragments,false);
	assert(t.issued==before.issued+1 && model.opens==1 && model.closes==1);
	printf("COMPOSITE angle=%u frames=%u verified=%llu split=%llu keeps=%llu "
		"cpu_px=%llu avoided_helper_wakes=%u malformed=13 deferred_allocation=1 lost_no_replay=1\n",
		angle,frames,(unsigned long long)t.verified,(unsigned long long)t.splitFrames,
		(unsigned long long)t.keptFrames,(unsigned long long)t.splitPixels,wakeSaved);
}
}

int main()
{
	for (unsigned angle:{90u,270u}) { direct(angle); composed(angle); }
	printf("TL18_VISIBLE=PASS panel_pixels=%llu IOCTL=WRAPPED GPU=NOT_RUN\n",(unsigned long long)totalPixels);
}
