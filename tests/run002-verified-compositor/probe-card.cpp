// SPDX-License-Identifier: MIT
// Staged fCardFD control client, model ioctl and GPU. The CPU writes use
// run002-gop's compiled console implementation on simulated VM mappings.
#include "probe-kit.h"
#include "fault.h"
Failure fault;

void* fixtureStart();
int32_t fixturePublish(uint64_t,uint32_t,uint32_t,uint32_t,uint32_t);
bool fixtureEquals(const void*);
void fixturePause();
void fixtureOnline();
void fixtureResume();
void fixtureClose();

namespace {
using namespace n150_panel;
static State state{Version,Cpu,41,0,B_OK,B_NOT_ALLOWED,B_NOT_ALLOWED,B_NOT_ALLOWED,B_NOT_ALLOWED,0};
static const char* mode;
static unsigned starts,stops,queries,sends,active;
static AccelerantHWInterface* card;
static bool draining,denied;
static Request last;

bool is(const char* variant) { return !strcmp(mode,variant); }

void returned()
{
	fixtureResume();
	state.phase=Returned;
	++state.generation;
	state.completed=0;
	state.stopStatus=state.resumeStatus=B_OK;
	draining=false;
}

void paint(AccelerantHWInterface& hw,Window& window,Compositor& c,unsigned color)
{
	auto& b=window.card.fBuffer;
	std::fill(b.data.begin(),b.data.end(),color);
	BRegion damage(b.Frame()),moved,shown;
	c._Composite(damage,moved,&shown);
	assert(shown==damage && hw.back.data[1]==color);
	assert(hw.CopyBackToFront(b.Frame())==B_OK);
}

void matches(AccelerantHWInterface& hw)
{
	const auto angle=hw.fRotation;
	std::vector<uint32> image(W*H);
	for (unsigned y=0;y<hw.back.h;++y)
		for (unsigned x=0;x<hw.back.w;++x) {
			auto offset=!angle ? y*H+x : angle==90 ? x*H+H-1-y:(W-1-x)*H+y;
			image[offset]=hw.back.data[y*hw.back.pitch+x];
		}
	assert(!memcmp(hw.front.Bits(),image.data(),hw.front.BitsLength()));
	assert(fixtureEquals(image.data()));
	assert(state.completed && hw.fRamOutput.done==state.completed);
}

void prepare(Desktop& d)
{
	auto& hw=d.card;
	card=&hw;
	hw.fRotation=0;
	hw.fRamPanelSelected=true;
	hw.back=RenderingBuffer(H,W,H);
	hw.front.mapped=fixtureStart();
	d.setting.load(B_ENTRY_NOT_FOUND,{B_NAME_NOT_FOUND,false});
}

void malformed()
{
	Desktop d;
	prepare(d);
	auto& hw=d.card;
	const auto good=state;
	for (unsigned i=0;i<7;++i) {
		state=good;
		switch (i) {
			case 0: ++state.version; break;
			case 1: state.phase=Online; break;
			case 2: state.generation=0; break;
			case 3: ++state.completed; break;
			case 4: state.cloneStatus=B_ERROR; break;
			case 5: ++state.reserved; break;
			case 6: state.completed=UINT64_MAX; break;
		}
		assert(hw._InitRamPanel()!=B_OK && !hw.fRamOutput.submit && !hw.fRamPanel.version);
	}
	assert(!sends && !starts && !stops && !model.opens);
	puts("HOST_RAM_CARD=PASS refused_queries=7 controller=MODEL GPU=NOT_RUN");
}
}

int fixtureControl(int fd,unsigned long op,void* arg,size_t length)
{
	using namespace n150_panel;
	assert(card && card->fFloatingOverlaysLock.IsLocked() && fd==77 && arg);
	if (op==Query) {
		++queries;
		assert(length==sizeof(state));
		if (is("noquery") || draining || (is("unknown") && starts)) return B_NOT_ALLOWED;
		auto reply=state;
		if (is("stale") && state.phase==Online)
			++reply.completed;
		if (is("lost") && state.phase==Returned)
			reply.generation=41;
		memcpy(arg,&reply,sizeof(reply));
		return B_OK;
	}
	assert(length==sizeof(Request));
	const auto r=*static_cast<Request*>(arg);
	assert(r.generation==state.generation);
	if (op==Publish) {
		assert(card->fRamOutput.sending && !draining);
		if (is("retry") && state.phase==Online && !denied) {
			denied=true;
			return B_BUSY;
		}
		assert(r.sequence==state.completed+1);
		if (!state.completed) assert(!r.x && !r.y && r.width==H && r.height==W);
		if (is("write")) return B_BUSY;
		const auto rc=fixturePublish(r.sequence,r.x,r.y,r.width,r.height);
		if (rc==B_OK) {
			++sends;
			active+=unsigned(state.phase==Online);
			state.completed=r.sequence;
			last=r;
		}
		return rc;
	}
	assert(!card->fRamOutput.submit && !card->fRamOutput.sending);
	assert(r.sequence==state.completed && r.sequence && !r.x && !r.y && !r.width && !r.height);
	if (op==Start) {
		assert(!starts++ && state.phase==Cpu && !model.opens);
		if (is("rejected")) return B_NOT_ALLOWED;
		fixturePause();
		state.startStatus=B_OK;
		state.phase=Online;
		if (is("cancelled")) {
			returned();
			return B_NOT_ALLOWED;
		}
		state.bindStatus=is("bind") ? B_ERROR:B_OK;
		if (state.bindStatus==B_OK) fixtureOnline();
		return B_OK;
	}
	assert(op==Stop && state.phase==Online);
	++stops;
	if (is("stop") && stops==1) {
		draining=true;
		return B_BUSY;
	}
	returned();
	return B_OK;
}

#ifdef RAM_PANEL_BRIDGE
bool panelRequest(bool,void*,uint64_t (*)(void*),bool (*)(void*,uint64_t),bool (*)(void*));
static bool control(Desktop& desktop,bool start)
{
    return panelRequest(start,&desktop,
        [](void* p)->uint64_t {return static_cast<Desktop*>(p)->PendingCompositionEpoch();},
        [](void* p,uint64_t epoch){return static_cast<Desktop*>(p)->VerifyBoundComposition(epoch);},
        [](void* p){return static_cast<Desktop*>(p)->StopBoundComposition();});
}
#endif
int main(int argc,char** argv)
{
	mode=argc==1 ? "invalid":argv[1];
	if (argc==1) {
		malformed();
		return 0;
	}
	assert(argc==2);
	Desktop d;
	prepare(d);
	auto& hw=d.card;
	if (is("foreign")) {
		hw.fRamPanelSelected=false;
		n150_panel::State reply{};
		assert(!hw._QueryRamPanel(reply));
		assert(hw._InitRamPanel()==B_NOT_SUPPORTED);
		assert(!hw.PendingDesktopEpoch() && hw.StopDesktopSubmissions());
		assert(!queries && !starts && !stops && !sends && !model.opens
			&& !hw.fRamOutput.submit && !hw.fRamPanel.version);
		puts("HOST_RAM_FOREIGN=PASS queries=0 starts=0 publishes=0 GPU=NOT_RUN");
		return 0;
	}
	if (is("noquery")) {
		assert(hw.fRamPanelSelected && hw._InitRamPanel()==B_ERROR);
		assert(queries==1 && !starts && !stops && !sends && !model.opens
			&& !hw.fRamOutput.submit && !hw.fRamPanel.version);
		puts("HOST_RAM_SELECTED_QUERY_FAIL=PASS no_fallback=1 GPU=NOT_RUN");
		return 0;
	}
	if (is("write")) {
		assert(hw._InitRamPanel()==B_ERROR && !sends && !hw.fRamOutput.submit);
		assert(!hw.PendingDesktopEpoch() && !starts && !model.opens);
		puts("HOST_RAM_CARD case=write no_partial=1 no_activation=1");
		return 0;
	}
	assert(hw._InitRamPanel()==B_OK && sends==1 && queries==1 && !starts && !model.opens);
	matches(hw);
	assert(hw.SetRotation(180)==B_NOT_SUPPORTED && hw.fRotation==0 && sends==1);
	if (is("rollback")) {
		failAllocation=1;
		assert(hw.SetRotation(90)==B_NO_MEMORY && hw.fRotation==0 && sends==2);
		matches(hw);
	}
	if (is("turn90") || is("turn270")) {
		assert(hw.SetRotation(is("turn90") ? 90:270)==B_OK && sends==2);
		matches(hw);
	}
	d.Optional();
	auto* c=d.fCompositor.p;
	assert(c && !starts && !model.opens);
	Window window(c,0,0,640,448);
	d.list.top=&window;
	window.card.fWindow=&window;
	paint(hw,window,*c,0xff783291);
	matches(hw);
	if (hw.fRotation) assert(last.width==448 && last.height==640);
	else assert(last.width==640 && last.height==448);
	const auto epoch=d.PendingCompositionEpoch();
	assert(epoch && !starts && !model.opens);
	hw.fFramePending=true;
	assert(!d.VerifyBoundComposition(epoch) && !starts && !model.opens);
	hw.fFramePending=false;
	if (is("probe")) fault=FailOpen;
	auto before=sends;
	model.audit=true;
#ifdef RAM_PANEL_BRIDGE
    const bool ok=control(d,true);
    const auto stop=[&](){return control(d,false);};
#else
    const bool ok=d.VerifyBoundComposition(epoch);
    const auto stop=[&](){return d.StopBoundComposition();};
#endif
	const bool refused=is("rejected") || is("cancelled") || is("bind")
		|| is("probe") || is("unknown") || is("stale");
	assert(ok!=refused && starts==1 && !d.PendingCompositionEpoch());
	assert(!d.VerifyBoundComposition(epoch) && starts==1);
	if (is("unknown")) {
		assert(!hw.fRamOutput.submit && !model.opens && sends==before);
		assert(!stop() && !hw.fRamOutput.submit && sends==before);
		puts("HOST_RAM_CARD case=unknown no_replay=1 no_proof=1 no_cpu_publish=1");
		return 0;
	}
	if (ok) {
		assert(hw.fFrameClient.traffic().verified==1 && state.phase==Online && hw.fRamOutput.submit);
		if (is("delayed")) assert(hw.SetRotation(90)==B_OK);
		if (is("retry")) {
			hw.back.data.back()=0xff412501;
			assert(hw.CopyBackToFront({H-1,W-1,H-1,W-1})==B_BUSY);
			assert(denied && hw.fRamRetryFull && sends==before);
		}
		paint(hw,window,*c,0xff025e93);
		assert(active==1+unsigned(is("delayed")) && sends==before+active);
		if (is("retry")) assert(last.width==H && last.height==W && !hw.fRamRetryFull);
		matches(hw);
		before=sends;
		if (hw.fRotation) assert(hw.fFrameClient.traffic().verified==2);
		if (is("stop")) {
			assert(!stop() && !hw.fRamOutput.submit && sends==before);
		}
	}
	if (is("lost")) {
		assert(!stop() && !hw.fRamOutput.submit && sends==before);
		puts("HOST_RAM_CARD case=lost stale_return=1 no_cpu_publish=1");
		return 0;
	}
	assert(stop() && d.StopBoundComposition());
	assert(hw.fRamOutput.submit && sends==before+1 && d.fCompositor.p==c);
	assert(last.width==H && last.height==W && !last.x && !last.y);
	if (is("rejected")) assert(state.phase==Cpu && state.completed==sends && !stops);
	else assert(state.phase==Returned && state.generation==42 && state.completed==1);
	matches(hw);
	paint(hw,window,*c,0xff13ac50);
	assert(sends==before+2 && starts==1);
	matches(hw);
	status_t result=-1;
	assert(hw.StopRamOutput(result) && result==B_OK);
	hw.front.mapped=nullptr;
	fixtureClose();
	printf("HOST_RAM_CARD case=%s angle=%d queries=%u starts=%u stops=%u publishes=%u "
		"online_copies=%u first=full after=full+partial console=HOST ioctl=MODEL GPU=NOT_RUN\n",
		mode,int(hw.fRotation),queries,starts,stops,sends,active);
}
