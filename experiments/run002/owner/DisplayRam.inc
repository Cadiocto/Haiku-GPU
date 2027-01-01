// SPDX-License-Identifier: MIT
// Staged only into the RAM candidate. All state including image scratch is
// protected by gLock. The file cookie alone never identifies the publisher.
struct RamApplication {
    team_id team;
    int32_t image;
    int64_t started;
};

static bool ramPath(const char* path)
{
    return !strcmp(path,"/system/servers/app_server")
        || !strcmp(path,"/boot/system/servers/app_server");
}

static bool ramApplication(RamApplication& result,const RamApplication* prior)
{
    const auto team=team_get_current_team_id();
    team_info info{};
    if (team<=0 || team==B_SYSTEM_TEAM || (prior && prior->team!=team)
        || get_team_info(team,&info)!=B_OK || info.team!=team || info.start_time<=0
        || (prior && prior->started!=info.start_time)
        || info.image_count<1 || info.image_count>512
        || !memchr(info.args,0,sizeof(info.args)) || !ramPath(info.args)) return false;
    static image_info app;
    int32 cookie=0;
    for (int32 i=0;i<info.image_count;++i) {
        if (get_next_image_info(team,&cookie,&app)!=B_OK) return false;
        if (app.type!=B_APP_IMAGE) continue;
        if (app.id<=0 || !app.text || app.text_size<=0
            || !memchr(app.name,0,sizeof(app.name)) || !ramPath(app.name)) return false;
        if (prior) return app.id==prior->image;
        struct stat st{};
        if (vfs_read_stat(-1,app.name,false,&st,true)!=B_OK || !S_ISREG(st.st_mode)
            || !(st.st_mode&0111) || st.st_dev!=app.device || st.st_ino!=app.node)
            return false;
        result={team,app.id,info.start_time};
        return true;
    }
    return false;
}

struct RamPublisher {
    RamApplication app{};
    n150_cpu_binding binding{};
    n150_panel::State state{};
    int32_t source=-1, clone=-1;
    void* address=nullptr;
    bool paused=false, started=false, draining=false;
    bool firstOnline=false, returnedDirty=false;
};
static RamPublisher sCpu;
static uint64_t sGeneration=0;

static bool attachedRam(intel_info* p)
{
    return p && p->open_count>0 && sPublisher && sBoundOwner && !sRetained
        && sPanel && !sPanel->retained && p->panel_area==sPanel->area
        && p->panel_stride==4800 && sBoundOwner->ram_open && sBoundOwner->ram_pause
        && sBoundOwner->ram_publish && sBoundOwner->ram_resume && sBoundOwner->ram_close;
}

static bool mappedRam()
{
    area_info area{};
    return sCpu.source>=0 && sCpu.clone>=0 && sCpu.clone!=sCpu.source
        && sCpu.clone!=sPanel->area && sCpu.address
        && get_area_info(sCpu.clone,&area)==B_OK && area.area==sCpu.clone
        && area.address==sCpu.address && area.size==4800*1920 && area.lock==B_FULL_LOCK
        && area.team==sCpu.app.team && (area.protection&(B_READ_AREA|B_WRITE_AREA))
            ==(B_READ_AREA|B_WRITE_AREA);
}

static status_t stopRam()
{
    auto& p=sCpu;
    if (!p.paused) return B_NOT_ALLOWED;
    p.draining=true;
    if (p.started) {
        p.state.stopStatus=panelTrace("ram_stop",sDesktop->stop(sPublisher));
        if (p.state.stopStatus!=B_OK) return p.state.stopStatus;
        p.started=false;
    }
    if (sDesktop) {
        if (put_module(RENKU_N150_RENDER_SERVICE)!=B_OK) {
            sRetained=sPanel->retained=true;
            return B_BUSY;
        }
        sDesktop=nullptr;
    }
    // Even cancellation before TAKE needs a new full frame.
    if (sGeneration==UINT64_MAX) return B_BUSY;
    p.state.resumeStatus=panelTrace("ram_resume",
        sBoundOwner->ram_resume(p.binding,sGeneration+1));
    if (p.state.resumeStatus!=B_OK) return p.state.resumeStatus;
    p.state.generation=p.binding.generation=++sGeneration;
    p.state.completed=0;
    p.state.phase=n150_panel::Returned;
    p.paused=p.draining=false;
    return B_OK;
}

static bool releaseRam()
{
    if (sCpu.source<0) return true;
    if (sCpu.paused && stopRam()!=B_OK) return false;
    // The application may already have deleted the clone. Revoke on the
    // retained source, never delete an area by a stale user area number.
    if (vm_change_clones_to_null_areas(sCpu.source)!=B_OK
        || sBoundOwner->ram_close(sCpu.binding)!=B_OK) return false;
    sCpu={};
    return true;
}

static status_t cloneOwnedPanel(intel_info* info,void* buffer,size_t length)
{
    mutex_lock(&gLock);
    const auto rc=[&]() -> status_t {
        if (!attachedRam(info) || !buffer || length!=sizeof(n150_mapping)
            || sCpu.source>=0 || sGeneration>=UINT64_MAX-1
            || !ramApplication(sCpu.app,nullptr)) return B_NOT_ALLOWED;
        auto& p=sCpu;
        p.binding={sPublisher,++sGeneration,sPanel->area,p.app.team};
        auto result=sBoundOwner->ram_open(p.binding,&p.source);
        if (result!=B_OK) return result;
        p.clone=vm_clone_area(B_CURRENT_TEAM,"N150 app_server RAM",&p.address,
            B_ANY_ADDRESS,B_READ_AREA|B_WRITE_AREA,0,p.source,true);
        if (p.clone<0) result=p.clone;
        else if (!mappedRam()) result=B_BAD_DATA;
        else {
            n150_mapping map{};
            map.area=p.clone;
            map.stride=4800;
            result=user_memcpy(buffer,&map,sizeof(map));
        }
        p.state={n150_panel::Version,n150_panel::Cpu,p.binding.generation,0,result,
            B_NOT_ALLOWED,B_NOT_ALLOWED,B_NOT_ALLOWED,B_NOT_ALLOWED,0};
        panelTrace("ram_clone",result);
        if (result!=B_OK && !releaseRam()) sRetained=sPanel->retained=true;
        return result;
    }();
    mutex_unlock(&gLock);
    return rc;
}

static status_t startRam()
{
    auto& p=sCpu;
    n150_session_tag prefix;
    if (p.state.phase!=n150_panel::Cpu || p.paused || sExerciseChecked
        || !p.state.completed || sDesktop || sPanel->nativeBcs
        || !n150_session_prefix(prefix) || !n150_session_matches(prefix))
        return B_NOT_ALLOWED;
    const auto paused=sBoundOwner->ram_pause(p.binding);
    if (paused!=B_OK) return paused;
    p.paused=sExerciseChecked=true;
    n150_render_service_info* service=nullptr;
    auto rc=get_module(RENKU_N150_RENDER_SERVICE,reinterpret_cast<module_info**>(&service));
    if (rc==B_OK) {
        sDesktop=service;
        rc=service && service->start && service->cloned && service->stop
            && n150_session_matches(prefix) ? service->start(sPublisher):B_NOT_SUPPORTED;
        p.started=rc==B_OK;
    }
    p.state.startStatus=panelTrace("ram_start",rc);
    if (p.started) {
        RamApplication app{};
        rc=mappedRam() && ramApplication(app,&p.app) && n150_session_matches(prefix)
            ? service->cloned(sPublisher):B_NOT_ALLOWED;
        p.state.bindStatus=panelTrace("ram_bind",rc);
        if (rc==B_OK) {
            p.state.phase=n150_panel::Online;
            return B_OK;
        }
    }
    // A refused bind still requires the render owner's STOP. A failed
    // startup cannot resume without independently proven owner release.
    return stopRam()==B_OK ? rc:B_BUSY;
}

// Only four proof points per successful session, after the console has
// acknowledged its stores. Frame counters are independent of BLT counters.
// No pixel values or addresses are included. Display timing is unmeasured.
static void recordRamFrame(const n150_panel::Request& q)
{
    auto& p=sCpu;
    const bool full=!q.x && !q.y && q.width==1200 && q.height==1920;
    const char* stage=nullptr;
    if (p.state.phase==n150_panel::Cpu && q.sequence==1 && full)
        stage="boot";
    if (p.state.phase==n150_panel::Online && !p.firstOnline) {
        stage="active";
        p.firstOnline=true;
    }
    if (p.state.phase==n150_panel::Returned) {
        if (q.sequence==1 && full) stage="full";
        else if (q.sequence>1 && !full && !p.returnedDirty) {
            stage="dirty";
            p.returnedDirty=true;
        }
    }
    if (!stage) return;
    n150_session_tag prefix;
    if (!n150_session_prefix(prefix)) return;
    dprintf("N150_RAM_FRAME %spublisher=%llu generation=%llu seq=%llu stage=%s "
        "x=%u y=%u w=%u h=%u pixels=%u CPU=1 end\n",prefix,
        (unsigned long long)p.binding.publisher,(unsigned long long)q.generation,
        (unsigned long long)q.sequence,stage,q.x,q.y,q.width,q.height,q.width*q.height);
}

static status_t ramControl(intel_info* info,uint32 op,void* buffer,size_t length)
{
    mutex_lock(&gLock);
    const auto rc=[&]() -> status_t {
        auto& p=sCpu;
        RamApplication app{};
        if (!buffer || !attachedRam(info) || !mappedRam()
            || p.binding.publisher!=sPublisher || p.binding.panel!=sPanel->area
            || p.state.cloneStatus!=B_OK || !ramApplication(app,&p.app)
            || (p.draining && op!=n150_panel::Stop)) return B_NOT_ALLOWED;
        if (op==n150_panel::Query) {
            if (length!=sizeof(p.state)) return B_BAD_VALUE;
            return user_memcpy(buffer,&p.state,sizeof(p.state));
        }
        n150_panel::Request q{};
        if (length!=sizeof(q)) return B_BAD_VALUE;
        if (user_memcpy(&q,buffer,sizeof(q))!=B_OK) return B_BAD_ADDRESS;
        if (q.generation!=p.binding.generation) return B_NOT_ALLOWED;
        if (op==n150_panel::Publish) {
            if (!q.sequence || q.sequence!=p.state.completed+1) return B_BAD_VALUE;
            const n150_cpu_update u{p.binding,q.sequence,1,{{q.x,q.y,q.width,q.height}}};
            const auto result=sBoundOwner->ram_publish(u);
            if (result==B_OK) {
                p.state.completed=q.sequence;
                recordRamFrame(q);
            }
            return result;
        }
        if (q.sequence!=p.state.completed || q.x || q.y || q.width || q.height)
            return B_BAD_VALUE;
        if (op==n150_panel::Start) return startRam();
        if (op==n150_panel::Stop) return stopRam();
        return B_BAD_VALUE;
    }();
    mutex_unlock(&gLock);
    return rc;
}
