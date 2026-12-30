# SPDX-License-Identifier: MIT
"""Adapt the simulated machine and module loader only. Build the production driver unchanged."""
from pathlib import Path
import runpy,sys
out=Path(sys.argv[1])
m=Path('tests/run002-m2')
splice=runpy.run_path(str(m/'model.py'))['splice']
p=Path('tests/run002-panel/panel.cpp').read_text()
p=splice(p,'#include "NativeDisplayOwner.h"','''#include "NativeDisplayOwner.h"
#include "NativeRenderService.h"
static n150_render_service_info* provider;''')
p=splice(p,'    else std::abort();\n    ++refs;', '''    else if (!strcmp(n,RENKU_N150_RENDER_SERVICE)) {
        assert(provider && !starts++ && !clones && reserved);
        *out=&provider->info;
    } else std::abort();
    ++refs;''')
p=splice(p,'BRIDGE int panelOpen(','''BRIDGE void connectDesktop(n150_render_service_info* service) { provider=service; }
BRIDGE void handoffDesktop() {
    n150_mapping d{};
    assert(held && !clones && n150_gate::canClone(17) && !n150_gate::canClone(9));
    assert(device_ioctl(published,N150_CLONE_PANEL,&d,sizeof d)==B_OK);
    assert(d.area==30 && d.stride==4800 && client!=primary && held && clones==1);
    client[words-1]^=1;
}
BRIDGE int stopDisplay() { return device_free(published); }
BRIDGE int panelOpen(''')
p=splice(p,'assert(held && panelLive && !clones && !n150_gate::canClone(17));','assert(held && panelLive);')
(out/'panel.cpp').write_text(p)
p=(m/'client.cpp').read_text()
p=splice(p,'int m2Client()','''
#if defined(N150_TEST_IRIS_OWNER) || defined(N150_TEST_NO_POLICY)
#include "NativeRcsProvider.h"
#include "RenderMediaAbi.h"
#include "RenderMediaVld.h"
int privateIrisOpen(bool correct)
{
    using namespace n150_copy::rcs_file;
    assert(team==53);
    team=correct ? 54:55;
    const auto fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
    if (fd>=0) {
        Device d{};
        assert(hooks->control(sessions[fd-kFd],Info,&d,0)==B_OK
            && d.id==0x46d4 && d.file[0] && !d.file[1]);
    }
    team=53;
    return fd;
}
#endif
#ifdef N150_TEST_IRIS_OWNER
void testIrisOpens()
{
    using namespace n150_copy::rcs_file;
    extern bool allowTestIris;
    assert(team==53 && !allowTestIris);
    allowTestIris=true;
    team=55;
    assert(open(RENKU_N150_RENDER_DEVICE,O_RDWR)<0);
    team=54;
    int fd[6]{};
    uint32_t previous=0;
    for (auto& f:fd) {
        f=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
        assert(f>=0);
        Device d{};
        assert(hooks->control(sessions[f-kFd],Info,&d,0)==B_OK && d.id==0x46d4);
        assert(d.file[0]>previous && !d.file[1]);
        previous=d.file[0];
    }
    assert(open(RENKU_N150_RENDER_DEVICE,O_RDWR)<0 && lastStatus==B_BUSY);
    void* session=sessions[fd[0]-kFd];
    assert(hooks->control(session,N150_FRAME_CONTROL,nullptr,0)==B_NOT_ALLOWED);
    assert(hooks->control(session,N150_RENDER_CONTROL,nullptr,0)==B_NOT_ALLOWED);
    assert(hooks->control(session,RENKU_N150_MEDIA_QUERY,nullptr,0)==B_NOT_ALLOWED);
    assert(hooks->control(session,RENKU_N150_MEDIA_VLD,nullptr,0)==B_NOT_ALLOWED);
    Device d{};
    allowTestIris=false;
    assert(hooks->control(session,Info,&d,0)==B_NOT_ALLOWED);
    allowTestIris=true;
    team=53;
    assert(hooks->control(session,Info,&d,0)==B_NOT_ALLOWED);
    const int display=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
    assert(display>=0 && close(display)==0);
    for (auto f:fd) assert(close(f)==0);
    allowTestIris=false;
    extern bool allowTestVideo;
    allowTestVideo=true;
    team=55;
    int video=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
    assert(video>=0);
    auto* player=sessions[video-kFd];
    renku_n150_media_caps caps{};
    caps.version=RENKU_N150_MEDIA_VERSION;
    caps.size=sizeof(caps);
    assert(hooks->control(player,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))==B_OK);
    assert(!caps.capabilities && !caps.codecs);
    assert(hooks->control(player,RENKU_N150_MEDIA_VLD,nullptr,0)==B_BAD_VALUE);
    assert(hooks->control(player,N150_FRAME_CONTROL,nullptr,0)==B_NOT_ALLOWED);
    assert(hooks->control(player,N150_RENDER_CONTROL,nullptr,0)==B_NOT_ALLOWED);
    assert(hooks->control(player,Info,&d,0)==B_NOT_ALLOWED);
    team=54;
    allowTestIris=true;
    assert(hooks->control(player,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))==B_NOT_ALLOWED);
    int first=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
    int second=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
    assert(first>=0 && second>=0 && first!=second);
    assert(hooks->control(sessions[first-kFd],Info,&d,0)==B_OK);
    assert(hooks->control(sessions[first-kFd],RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))==B_NOT_ALLOWED);
    assert(hooks->control(sessions[second-kFd],RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))==B_OK);
    assert(hooks->control(sessions[second-kFd],Info,&d,0)==B_NOT_ALLOWED);
    team=55;
    allowTestVideo=false;
    assert(hooks->control(player,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))==B_NOT_ALLOWED);
    allowTestVideo=true;
    assert(hooks->control(player,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))==B_NOT_ALLOWED);
    team=53;
    assert(close(video)==0 && close(first)==0 && close(second)==0);
    allowTestIris=allowTestVideo=false;
    puts("PASS VLD worker, two distinct GL and VLD files, revoked grant, no BCS or scanout, codecs=0");
    puts("PASS 6 scoped Iris opens, room for desktop, other team, revocation and final VFS free, GPU=NOT_RUN");
}
#endif
void desktopClient()
{
    ++team;
#ifdef N150_TEST_NO_POLICY
    void* before[8]{};
    for (unsigned i=0;i<8;i++) before[i]=sessions[i];
    lastStatus=B_OK;
    const int refused=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
    assert(refused<0 && lastStatus==B_NOT_ALLOWED);
    for (unsigned i=0;i<8;i++) assert(before[i]==sessions[i]);
    puts("PASS desktop foreign open B_NOT_ALLOWED, no file published, GPU=NOT_RUN");
#else
    assert(open(RENKU_N150_RENDER_DEVICE,O_RDWR)<0);
#endif
    --team;
    char name[]="n150-render-client",option[]="--batch";
    char* args[]={name,option,nullptr};
    assert(stockRenderClient(2,args)==0);
    const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
    assert(fd>=0 && queryState(fd)==N150_RENDER_BACKEND_READY);
#ifdef N150_DESKTOP_RCS
    uint64_t info[6]{};
    assert(hooks->control(sessions[fd-kFd],0x803064f9u,info,0)==B_NOT_SUPPORTED);
    ++team;
    assert(hooks->control(sessions[fd-kFd],0x803064f9u,info,0)==B_NOT_ALLOWED);
    --team;
#endif
    uint64_t handle=0;
    assert(surface(fd,64,32,handle));
    ++team;
    uint8_t bytes[8192]{};
    assert(!transfer(fd,N150_RENDER_READ,handle,bytes) && lastStatus==B_NOT_ALLOWED);
    --team;
    assert(close(fd)==0);
    const int other=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
    assert(other>=0 && !transfer(other,N150_RENDER_READ,handle,bytes) && lastStatus==B_ENTRY_NOT_FOUND);
    assert(close(other)==0);
}
int m2Client()''')
(out/'client.cpp').write_text(p)
s=(out/'model.cpp').read_text()
s=splice(s,'fputs(line,stdout);','''#ifdef N150_TEST_NO_POLICY
    if (strstr(line,"N150_RCS_COLD_")==line) {
        extern void coldObservation(const char*);
        coldObservation(line);
    }
#endif
    fputs(line,stdout);''')
s=splice(s,'static int32_t runService();','''#include "NativeEarlyStop.h"
extern "C" void connectDesktop(n150_render_service_info*);
extern "C" void handoffDesktop();
extern "C" int stopDisplay();
void desktopClient();
static int32_t runService() { abort(); }''')
s=splice(s,'#include "verdict.inc"','#include "desktop-verdict.inc"')
s=splice(s,'#include "entry.inc"','#include "desktop-entry.inc"')
(out/'model.cpp').write_text(s)
(out/'desktop-entry.inc').write_text('static int runCases'+(m/'entry.inc').read_text().split('static int runCases',1)[1])
s=splice(s,'#include "mock.h"','''#include "mock.h"
#ifdef N150_TEST_IRIS_OWNER
#include "NativeRcsGrant.h"
#endif
#ifdef N150_TEST_MEDIA_OWNER
#include "NativeVcsGrant.h"
#endif''')
s=splice(s,'status_t get_module(const char* name,module_info** out)\n{','''status_t get_module(const char* name,module_info** out)
{
#ifdef N150_TEST_NO_POLICY
    extern bool boardIrisModule(const char*,module_info**,status_t&);
    status_t boardStatus;
    if (boardIrisModule(name,out,boardStatus)) return boardStatus;
#endif
#ifdef N150_DESKTOP_LIVE_PORTS
    if (!strcmp(name,"generic/n150_platform_46d4_contract/qualification/v1")
        || !strcmp(name,"generic/n150_platform_46d4_contract/iris_authority/v1")
        || !strcmp(name,"generic/n150_platform_46d4_contract/media_authority/v1"))
        return B_ENTRY_NOT_FOUND;
#endif
#ifdef N150_TEST_NO_POLICY
    extern bool qualificationModule(const char*,module_info**);
    if (qualificationModule(name,out)) return B_OK;
    if (!strcmp(name,"generic/n150_offscreen_review/iris_authority/v1")
        || !strcmp(name,"generic/n150_offscreen_review/media_authority/v1"))
        return B_ENTRY_NOT_FOUND;
#endif
#ifdef N150_TEST_IRIS_OWNER
    extern bool irisModule(const char*,module_info**,status_t&);
    status_t status;
    if (irisModule(name,out,status)) return status;
#endif
#ifdef N150_TEST_MEDIA_OWNER
    extern bool mediaModule(const char*,module_info**,status_t&);
    status_t status;
    if (mediaModule(name,out,status)) return status;
#endif''')
s=splice(s,'const void* get_boot_item(const char* name,size_t* size)\n{','''const void* get_boot_item(const char* name,size_t* size)
{
#ifdef N150_TEST_NO_POLICY
    extern const void* qualificationGrant(const char*,size_t*);
    if (const auto* grant=qualificationGrant(name,size)) return grant;
    extern bool missingVideoGrant(const char*);
    if (missingVideoGrant(name)) { *size=0; return nullptr; }
#endif
#ifdef N150_TEST_IRIS_OWNER
    extern const void* irisGrant(size_t*);
    if (!strcmp(name,RENKU_RCS_GRANT_ITEM)) return irisGrant(size);
#endif
#ifdef N150_TEST_MEDIA_OWNER
    extern const void* mediaGrant(size_t*);
    if (!strcmp(name,RENKU_VCS_GRANT_ITEM)) return mediaGrant(size);
#endif''')
s=splice(s,'namespace ctl15 {','#include "frame-memory.inc"\nnamespace ctl15 {')
s=splice(s,'area_id create_area(const char*,void** out,unsigned,size_t n,unsigned lock,unsigned)',
         'area_id create_area(const char* label,void** out,unsigned,size_t n,unsigned lock,unsigned)')
s=splice(s,'assert(lock==B_FULL_LOCK && f.power);','''assert(lock==B_FULL_LOCK && f.power);
#ifdef N150_DESKTOP_RCS
#ifdef N150_DESKTOP_IRIS
	if (!strcmp(label,"N150 Iris private VM")) {
		assert(!f.active && f.dataLive && !f.slLive);
		const unsigned i=frameMock::nExtra-frameMock::peers;
		const unsigned count[]={128,2048,3072};
		assert(i<3 && n==count[i]*4096);
		return frameMock::reserve(out,n,false);
	}
#endif
	if (!strcmp(label,"N150 desktop RCS") || !strcmp(label,"N150 VCS private")) {
		assert(!f.active && f.dataLive && !f.slLive);
		return frameMock::reserve(out,n,!strcmp(label,"N150 desktop RCS"));
	}
#endif
	if (!strcmp(label,"N150 detached frame") || !strcmp(label,"N150 CPU frame verification")) {
		assert(!f.active && f.dataLive && !f.slLive);
		return frameMock::make(out,n,strstr(label,"CPU")!=nullptr);
	}''')
s=splice(s,'status_t delete_area(area_id id)\n{','''status_t delete_area(area_id id)
{
	if (id>=60 && id<=63) {
		auto& p=frameMock::mem[id-60];
		assert(p && !f.active && !f.slLive && f.dataLive && ggttClear==ggttSet);
		free(p);
		p=nullptr;
		return B_OK;
	}''')
s=splice(s,'assert(n==4096 && count==1);','''assert(n && !(n%4096) && n<=128*4096 && count==1);
	uint64_t pa=0;
#ifdef N150_DESKTOP_RCS
	if (frameMock::mapped(ptr,pa)) {
		// Pre-seal pin or recheck of an existing pin while the same
		// second-level image is attached. Allocations stay pre-seal only.
		assert(f.dataLive && bool(f.active)==bool(f.slLive));
		for (size_t off=4096;off<n;off+=4096) {
			uint64_t page=0;
			assert(f.active && pa>=frameMock::peerPhysical(1)
				&& pa<frameMock::peerPhysical(frameMock::peers)
				&& frameMock::mapped(static_cast<const uint8_t*>(ptr)+off,page) && page==pa+off);
		}
		*out={pa,n};
		return B_OK;
	}
#endif
	assert(n==4096);
	if (frameMock::find(ptr,n,pa)<3) {
		assert(!f.active && f.dataLive);
		*out={pa,n};
		return B_OK;
	}''')
s=splice(s,'bool syncPinnedVtdTables(void* p,size_t pages)','''#if defined(N150_TEST_MEDIA_OWNER) || defined(N150_TEST_NO_POLICY)
static bool mediaSync(void* p,size_t pages)
{
	uint64_t pa=0;
	if (frameMock::mapped(p,pa)) {
		assert(f.active && f.slLive && peerWindow && pages && pages<=128);
		for (unsigned i=1;i<frameMock::peers;++i) {
			const auto off=pa-frameMock::peerPhysical(i);
			if (off<frameMock::length[i]) {
				assert(pages*4096<=frameMock::length[i]-off);
				return true;
			}
		}
		assert(false);
	}
	return false;
}
#endif
bool syncPinnedFrame(void* p,size_t pages)
{
	uint64_t pa=0;
#if defined(N150_TEST_MEDIA_OWNER) || defined(N150_TEST_NO_POLICY)
	if (mediaSync(p,pages)) return true;
#endif
	const unsigned slot=frameMock::find(p,pages*4096,pa);
	assert((slot==1 || slot==2) && pages && pages<=128 && f.active && f.slLive);
	return true;
}
bool syncPinnedVtdTables(void* p,size_t pages)''')
s=splice(s,'assert(p==f.sl && f.slLive && pages==f.nTables);','''uint64_t pa=0;
#if defined(N150_TEST_MEDIA_OWNER) || defined(N150_TEST_NO_POLICY)
	if (mediaSync(p,pages)) return true;
#endif
	if (frameMock::find(p,pages*4096,pa)<3) {
		assert(p==frameMock::mem[0] && pages==kFrameTables && f.active && f.slLive);
		return true;
	}
	assert(p==f.sl && f.slLive && pages==f.nTables);''')
s=splice(s,'if ((iova&4095) || iova<va || iova>=va+jobs*4096) return nullptr;', '''if ((iova&4095) || iova>=kVaLimit) return nullptr;
		if (iova<va || iova>=va+jobs*4096) return frameMock::translate(f.leaf(iova),write);''')
(out/'model.cpp').write_text(s)
s=splice(s,'if (id>=60 && id<=63)', '''
#ifdef N150_DESKTOP_RCS
	if (id>=70 && unsigned(id)<70+frameMock::extraCount) {
		auto& p=frameMock::extra[id-70];
		assert(p && !f.active && !f.slLive && f.dataLive && ggttClear==ggttSet);
		free(p);
		p=nullptr;
		return B_OK;
	}
#endif
	if (id>=60 && id<=63)''')
s=splice(s,'#include "single.inc"','#include "frame-packet.inc"\n#include "single.inc"')
(out/'model.cpp').write_text(s)
single=splice((m/'single.inc').read_text(),'Packet16 parsed{};', '''if (p[4]==0x03000000) {
			assert(root!=va && !(root&4095) && (f.leaf(root)&4095)==1);
			executeFrame(job,root,packet);
			continue;
		}
		assert(root==va);
		Packet16 parsed{};''')
(out/'single.inc').write_text(single)
p=splice(p,'assert(fd>=kFd && fd<kFd+8 && sessions[fd-kFd] && op==N150_RENDER_CONTROL);','''assert(fd>=kFd && fd<kFd+8 && sessions[fd-kFd]);
	if (op==N150_FRAME_CONTROL) {
		va_list ap;
		va_start(ap,op);
		auto* q=va_arg(ap,n150_frame_command*);
		const size_t n=va_arg(ap,size_t);
		va_end(ap);
		lastStatus=hooks->control(sessions[fd-kFd],op,q,n);
		return lastStatus==B_OK ? 0:-1;
	}
	assert(op==N150_RENDER_CONTROL);''')
(out/'client.cpp').write_text(p+'\n#include "frame-negative.inc"\n')

with (out/'client.cpp').open('a') as f:
    f.write('''
#ifdef N150_TEST_MEDIA_OWNER
#include "media-client.inc"
#endif
#ifdef N150_DESKTOP_RCS
#include <vm/vm.h>
// No provider is registered for the combined negative test.
area_id vm_clone_area(team_id,const char*,void**,unsigned,unsigned,unsigned,area_id,bool) { abort(); }
status_t get_area_info(area_id,area_info*) { abort(); }
status_t vm_change_clones_to_null_areas(area_id) { abort(); }
status_t vm_delete_area(team_id,area_id,bool) { abort(); }
#endif
''')

s=splice(s,'uint32_t regs[0x1e0000/4]{};', 'alignas(4096) uint32_t regs[0x1e0000/4]{};')
s=splice(s,'else if (!strcmp(name,RENKU_N150_PLATFORM_CONTRACT)) *out=modules[0];',
         '''else if (!strcmp(name,RENKU_N150_PEER_CONTROL)) {
		*out=modules[3];
		return B_OK;
	}
	else if (!strcmp(name,RENKU_N150_PLATFORM_CONTRACT)) *out=modules[0];''')
s=splice(s,'status_t put_module(const char* name)\n{','''status_t put_module(const char* name)
{
#ifdef N150_TEST_IRIS_OWNER
    extern bool irisModule(const char*,module_info**,status_t&);
    status_t status;
    if (irisModule(name,nullptr,status)) return status;
#endif
#ifdef N150_TEST_MEDIA_OWNER
    extern bool mediaModule(const char*,module_info**,status_t&);
    status_t status;
    if (mediaModule(name,nullptr,status)) return status;
#endif
	#ifdef N150_TEST_NO_POLICY
    extern bool boardIrisModule(const char*,module_info**,status_t&);
    status_t boardStatus;
    if (boardIrisModule(name,nullptr,boardStatus)) return boardStatus;
    extern bool qualificationModule(const char*,module_info**);
    if (qualificationModule(name,nullptr)) return B_OK;
#endif
	if (!strcmp(name,RENKU_N150_PEER_CONTROL)) return B_OK;''')
(out/'model.cpp').write_text(s)
# Intermediate STOP under the same active VT-d root is distinct from the
# final park at which the model injects withdrawal and cleanup faults.
s=splice(s,'alignas(4096) uint32_t regs[0x1e0000/4]{};',
         'static unsigned peerStops=0;\nstatic bool peerWindow=false;\nalignas(4096) uint32_t regs[0x1e0000/4]{};')
s=splice(s,'*out=modules[3];','assert(!peerWindow && !ringTest::stopped && !ggttClear && f.active); peerWindow=true; *out=modules[3];')
s=splice(s,'if (!strcmp(name,RENKU_N150_PEER_CONTROL)) return B_OK;',
         '''if (!strcmp(name,RENKU_N150_PEER_CONTROL)) {
		assert(peerWindow && !ringTest::stopped && !ggttClear && f.active
			&& (reg(0x2209c)&0x300)==0x200);
		peerWindow=false;
		return B_OK;
	}''')
s=splice(s,'if (b==0x22000 && (mode&0x100) && publications',
         '''if (b==0x22000 && (mode&0x100) && peerWindow) {
				assert(publications && !ggttClear && reg(0x22080)!=0x24000);
				++peerStops;
			}
			if (b==0x22000 && (mode&0x100) && publications && !peerWindow''')
(out/'model.cpp').write_text(s)
s=splice(s,'reg(0x913c)=1; reg(0x9140)=','reg(0x9134)=0; reg(0x9138)=1; reg(0x913c)=1; reg(0x9140)=')
(out/'model.cpp').write_text(s)

with (out/'model.cpp').open('a') as f:
    f.write('''
#ifdef N150_DESKTOP_IRIS
void checkVideoMap(uint64_t bus) {
	assert(f.active && f.slLive && !(bus&4095) && !f.leaf(bus-4096));
	for (unsigned i=1;i<frameMock::peers;++i) {
		for (unsigned j=0;j<frameMock::length[i];j+=4096,bus+=4096) {
			const auto write=i>=frameMock::output && (i+1!=frameMock::peers || j!=0);
			assert(f.leaf(bus)==((frameMock::peerPhysical(i)+j)|(write ? 3u:1u)));
		}
		assert(!f.leaf(bus));
		bus+=4096;
	}
}
void checkIrisMap(uint64_t bus) {
	assert(f.active && f.slLive && !(bus&4095) && !f.leaf(bus-4096));
	for (unsigned i=frameMock::peers;i<frameMock::extraCount;++i) {
		const auto access=i+1==frameMock::extraCount ? 3u:1u;
		for (unsigned j=0;j<frameMock::length[i];j+=4096,bus+=4096)
			assert(f.leaf(bus)==((frameMock::peerPhysical(i)+j)|access));
		assert(!f.leaf(bus));
		bus+=4096;
	}
}
#endif
''')
