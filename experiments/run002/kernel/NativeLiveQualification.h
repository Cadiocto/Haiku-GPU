// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_LIVE_QUALIFICATION_H
#define RENKU_RUN002_NATIVE_LIVE_QUALIFICATION_H
#include <stdint.h>
#include <string.h>
namespace n150_copy {
// One manually requested turn per engine. No call to start until the same
// display file has completed the first verified BCS frame after each turn.
class LiveQualification {
public:
	enum : unsigned { Render=1,Video=2 };
	bool plan(uint64_t publisher,unsigned mask) {
		if (fPublisher || !publisher || !mask || (mask&~3u)) return false;
		fPublisher=publisher;
		fPlan=mask;
		return true;
	}
	bool pending() const { return fPlan && !fSealed; }
	bool planned(unsigned engine) const { return pending() && (engine&fPlan); }
	bool begin(uint64_t publisher,uint64_t epoch,uint32_t file,uint64_t done,unsigned engine) {
		if (!planned(engine) || (engine!=Render && engine!=Video) || fCurrent
			|| (engine==Video && planned(Render) && !(fTried&Render))
			|| (fTried&engine) || !epoch || !file || !done || done==UINT64_MAX
			|| publisher!=fPublisher || (fFile && (fFile!=file || fEpoch!=epoch || done<=fBefore)))
			return false;
		fEpoch=epoch; fFile=file; fBefore=done; fCurrent=engine;
		return true;
	}
	bool finish(bool safe,bool staged) {
		if (!fCurrent || (fTried&fCurrent)) return false;
		if (!safe) { fSealed=true; return false; }
		fTried|=fCurrent;
		if (staged) fStaged|=fCurrent;
		return true;
	}
	bool resume(uint64_t publisher,uint64_t epoch,uint32_t file,uint64_t done) {
		if (!pending() || !fCurrent || !(fTried&fCurrent) || fFile!=file) return false;
		if (publisher!=fPublisher || epoch!=fEpoch || done!=fBefore+1) {
			fSealed=true;
			return false;
		}
		fCurrent=0;
		if (fPlan!=fTried) return false;
		fSealed=true;
		return true;
	}
	unsigned ready() const { return fSealed && !fCurrent ? fStaged:0; }
	uint32_t file() const { return fFile; }
private:
	uint64_t fPublisher=0,fEpoch=0,fBefore=0;
	uint32_t fFile=0;
	unsigned fPlan=0,fTried=0,fCurrent=0,fStaged=0;
	bool fSealed=false;
};

struct LiveRecipient {
	int32_t team=0,image=0;
	int64_t started=0;
	unsigned role=0;
	static unsigned roleOf(const char* args,const char* imagePath) {
		if (!args || !imagePath) return 0;
		const auto matches=[&](const char* path) {
			const auto n=strlen(path);
			return !strcmp(path,imagePath) && !strncmp(args,path,n)
				&& (!args[n] || args[n]==' ');
		};
		if (matches("/boot/system/data/n150-va/iris-client")) return LiveQualification::Render;
		if (matches("/boot/system/data/n150-va/n150-va-direct")) return LiveQualification::Video;
		return 0;
	}
	bool same(const LiveRecipient& o) const {
		return role && role==o.role && team>0 && team==o.team && image>0
			&& image==o.image && started>0 && started==o.started;
	}
};
}
#endif
