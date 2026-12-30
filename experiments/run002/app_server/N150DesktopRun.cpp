// SPDX-License-Identifier: MIT
// Ordinary Interface Kit client. No driver node, ioctl, role or mode switch.
#include <Application.h>
#ifdef __HAIKU__
#include <Alert.h>
#include <errno.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/wait.h>
extern "C" char** environ;
#endif
#include <Bitmap.h>
#include <OS.h>
#include <Region.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>
#include <stdlib.h>
#include <new>
#include <atomic>
#include <initializer_list>
#include "N150DesktopRun.h"
#include "N150FrameSampler.h"
#include "N150Qualification.h"

namespace {
using namespace n150_run;
using Mode=n150_render::FrameSampler::Mode;
constexpr unsigned limit=4096,checkSteps=16;
std::atomic<int> exitCode{1};

BRect rect(Area r)
{
	return BRect(r.x,r.y,r.x+r.w-1,r.y+r.h-1);
}

int64_t cpuTime(team_id team)
{
	team_usage_info t{};
	return team>=0 && get_team_usage_info(team,B_TEAM_USAGE_SELF,&t)==B_OK
		&& t.user_time>=0 && t.kernel_time>=0 ? t.user_time+t.kernel_time:-1;
}

team_id findServer()
{
	int32 index=0;
	team_info team{};
	team_id result=-1;
	while (get_next_team_info(&index,&team)==B_OK) {
		if (strcmp(team.name,"app_server")) continue;
		if (result!=-1) return -1;
		result=team.team;
	}
	return result;
}

Mode timing(BScreen& screen)
{
	display_mode mode{};
	if (!screen.IsValid() || screen.GetMode(&mode)!=B_OK
		|| screen.Frame()!=BRect(0,0,1919,1199)) return {};
	const auto& t=mode.timing;
	return {t.pixel_clock,t.h_total,t.v_total,t.h_display,t.v_display,
		(t.flags&B_TIMING_INTERLACED)!=0};
}

class RunView final : public BView {
public:
	RunView(BRect bounds,Scene dimensions,Mode mode,bool software,unsigned frames,bool check):
		BView(bounds,"N150 desktop",B_FOLLOW_NONE,B_WILL_DRAW|B_PULSE_NEEDED),
		scene(dimensions),original(mode),cpu(software),count(frames),checkView(check),
		reference(bounds,B_RGB32),capture(bounds,B_RGB32),server(findServer())
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}
	bool init(bool present=false) {
		for (const auto* image:{&reference,&capture}) {
			if (image->InitCheck()!=B_OK || !image->Bits()
				|| image->BytesPerRow()!=int(scene.w*4)
				|| image->BitsLength()<scene.w*scene.h*4) return false;
		}
		presentation=present;
		if (presentation) {
			if (!checkView || scene.w!=400 || scene.h!=256) return false;
			// Two PBO pairs, layers above, depth below. Keep the GL row
			// order so the digest has an unambiguous logical orientation.
			uint8_t row[128*4];
			for (unsigned i=0;i<scene.w*scene.h;++i) words()[i]=0xff202020;
			for (unsigned frame=0;frame<4;++frame) for (unsigned y=0;y<128;++y) {
				if (fread(row,1,sizeof(row),stdin)!=sizeof(row)) return false;
				auto* dst=words()+(y+128*(frame/2))*400+72+128*(frame%2);
				for (unsigned x=0;x<128;++x) {
					const auto* rgba=row+4*x;
					if (rgba[3]!=255) return false;
					dst[x]=0xff000000|(uint32_t(rgba[0])<<16)|(uint32_t(rgba[1])<<8)|rgba[2];
				}
			}
			return fgetc(stdin)==EOF && !ferror(stdin);
		}
		scene.seed(words());
		return true;
	}
	void Draw(BRect) override {
		if (next) { interrupted=true; return; }
		SetDrawingMode(B_OP_COPY);
		DrawBitmap(&reference);
		drawn=true;
	}
	void Pulse() override {
		if (done) return;
		if (interrupted) return stop("exposure");
		if (++pulses<=12) return;
		if (!drawn) {
			if (pulses>=180) stop("no initial draw");
			return;
		}
		if (presentation && pulses<48) return;
		if (checkView) {
			if (count!=checkSteps || samples>checkSteps) return stop("check sequence");
			return checkStep();
		}
		if (next==count) {
			if (++settle<5) return;
			return audit();
		}
		const auto op=scene.step(next);
		if (!next) before={cpuTime(B_CURRENT_TEAM),cpuTime(server)};
		auto& stamp=stamps[next];
		stamp.start=system_time();
		if (scene.w!=1920) {
			// Stay on the left half, leaving room for video and 3D windows.
			const int pos=next%320;
			const unsigned y=50+3*(pos<=160 ? pos:320-pos);
			Window()->MoveTo(0,y);
			if (Window()->Frame()!=rect({0,y,scene.w,scene.h})) return stop("move rejected");
			++moves;
		}
		if (cpu) {
			scene.cpu(words(),op);
			for (unsigned i=0;i<op.count;++i) {
				const BRect dst=rect(op.dst[i]);
				DrawBitmapAsync(&reference,dst,dst);
			}
		} else if (!drawStep(op)) return stop("bad batch");
		Sync();
		stamp.end=system_time();
		if (++next==count) after={cpuTime(B_CURRENT_TEAM),cpuTime(server)};
	}
private:
	bool drawStep(const Step& op) {
		if (op.kind==Step::Copy) {
			const auto& d=op.dst[0];
			CopyBits(rect({op.x,op.y,d.w,d.h}),rect(d));
		} else {
			SetHighColor((op.color>>16)&255,(op.color>>8)&255,op.color&255,255);
			if (op.kind==Step::Fill) FillRect(rect(op.dst[0]));
			else {
				BRegion region;
				for (unsigned i=0;i<op.count;++i) region.Include(rect(op.dst[i]));
				if (region.CountRects()!=int(op.count)) return false;
				FillRegion(&region);
			}
		}
		return true;
	}
	// BScreen::ReadBitmap is a separate ServerApp request. AS_SYNC on
	// ServerWindow must have completed before this call. On RenkuOS,
	// AS_READ_BITMAP flushes the compositor and reads logical pixels.
	bool read(BScreen& screen,BRect area,uint64_t& bad) {
		if (!screen.IsValid() || area.IntegerWidth()+1!=int(scene.w)
			|| area.IntegerHeight()+1!=int(scene.h) || !screen.Frame().Contains(area))
			return false;
		auto* const pixels=static_cast<uint32_t*>(capture.Bits());
		const auto* const expected=words();
		// Invert every expected pixel before each import. A stale tail
		// could otherwise match unchanged pixels from an earlier step.
		for (unsigned i=0;i<scene.w*scene.h;++i) pixels[i]=~expected[i];
		const auto beforeRead=system_time();
		if (screen.ReadBitmap(&capture,false,&area)!=B_OK) return false;
		if (checkView) readTimes[samples]=system_time()-beforeRead;
		bad=scene.mismatches(expected,pixels);
		return true;
	}
	void checkStep() {
		// Seed + 16 operations. Hold the image unchanged until app_server
		// has acknowledged it and the resulting pixels have been read.
		if (samples) {
			const auto op=scene.step(next);
			stamps[next].start=system_time();
			if (!drawStep(op)) return stop("bad batch");
			Sync();
			stamps[next].end=system_time();
			scene.cpu(words(),op);
			++next;
		} else Sync();
		BScreen screen(Window());
		if (!screen.IsValid()) return stop("screen lost");
		const auto area=Window()->Frame();
		const auto output=screen.Frame();
		if (samples && (area!=firstArea || output!=firstScreen)) return stop("window or screen changed");
		firstArea=area;
		firstScreen=output;
		uint64_t bad=0;
		if (!read(screen,area,bad)) return stop("readback");
		if (bad) return stop("pixel mismatch");
		const auto* pixels=static_cast<const uint32_t*>(capture.Bits());
		for (unsigned i=0;i<scene.w*scene.h;++i) {
			for (unsigned shift=0;shift<24;shift+=8) {
				digest^=(pixels[i]>>shift)&255;
				digest*=UINT64_C(1099511628211);
			}
		}
		if (presentation) {
			if (digest!=UINT64_C(0x36d826607d192e25)) return stop("GL input");
			printf("N150_GL_WINDOW w=400 h=256 copies=4 rgba_pixels=65536 rgb_pixels=102400 "
				"bad_rgb=0 bgr_fnv64=%016llx read_us=%lld upload=CPU scanout=UNMEASURED\n",
				(unsigned long long)digest,(long long)readTimes[0]);
			exitCode=0;
			return stop(nullptr);
		}
		++samples;
		if (next!=count) return;
		printf("TL18_VIEW_CHECK w=%u h=%u commands=%u samples=%u rgb_pixels=%u "
			"bad_rgb=0 bgr_fnv64=%016llx scanout=UNMEASURED\n",
			scene.w,scene.h,next,samples,samples*scene.w*scene.h,(unsigned long long)digest);
		printf("TL18_VIEW_TIMES screen=%ux%u sync_us=",unsigned(output.IntegerWidth()+1),
			unsigned(output.IntegerHeight()+1));
		for (unsigned i=0;i<next;++i)
			printf("%s%lld",i ? "/":"",(long long)(stamps[i].end-stamps[i].start));
		printf(" read_us=");
		for (unsigned i=0;i<samples;++i)
			printf("%s%lld",i ? "/":"",(long long)readTimes[i]);
		printf("\n");
		exitCode=0;
		stop(nullptr);
	}
	uint32_t* words() { return static_cast<uint32_t*>(reference.Bits()); }
	void stop(const char* reason) {
		if (reason) fprintf(stderr,"TL18_ABORT %s frame=%u\n",reason,next);
		done=true;
		Window()->PostMessage(B_QUIT_REQUESTED);
	}
	void audit() {
		BScreen screen(Window());
		if (!original.same(timing(screen))) return stop("output changed");
		if (!cpu) for (unsigned i=0;i<count;++i) scene.cpu(words(),scene.step(i));
		uint64_t bad=0;
		if (!read(screen,Window()->Frame(),bad)) return stop("readback");
		report(scene,cpu,count,original.interval(),stamps,before,after,bad,moves);
		exitCode=bad ? 1:0;
		stop(bad ? "pixel mismatch":nullptr);
	}
	Scene scene;
	Mode original;
	bool cpu;
	unsigned count;
	bool checkView,presentation=false;
	unsigned samples=0;
	uint64_t digest=UINT64_C(14695981039346656037);
	BRect firstArea,firstScreen;
	int64_t readTimes[checkSteps+1]{};
	BBitmap reference,capture;
	team_id server;
	Sample stamps[limit]{};
	Usage before{},after{};
	unsigned pulses=0,next=0,moves=0,settle=0;
	bool done=false,drawn=false,interrupted=false;
};

class Trigger final : public BView {
public:
	Trigger(BRect bounds,n150_qualification::Command& pending):
		BView(bounds,"N150 qualification",B_FOLLOW_NONE,B_WILL_DRAW|B_PULSE_NEEDED),
		command(pending) {}
	void Pulse() override {
		if (done) return;
		n150_qualification::Response answer{};
		const int status=command.poll(answer);
		if (!status) {
			// A normal opaque draw asks app_server to use its existing route.
			// The tool itself cannot request a role or open the render device.
			SetDrawingMode(B_OP_COPY);
			SetHighColor(30,80,100+(draws++%100),255);
			FillRect(BRect(0,0,191,95));
			Sync();
			return;
		}
		done=true;
		if (status>0) {
			printf("TL18_QUAL op=%u ok=%u completed=%llu elapsed_us=%lld gen=%llu client=%llu completed_before=%llu\n",
				answer.request.op,answer.ok,(unsigned long long)answer.completed,
				(long long)answer.elapsed,(unsigned long long)answer.generation,
				(unsigned long long)answer.client,(unsigned long long)answer.completed);
			if (answer.ok) exitCode=0;
		} else fprintf(stderr,"TL18_QUAL reply missing or invalid\n");
		Window()->PostMessage(B_QUIT_REQUESTED);
	}
private:
	n150_qualification::Command& command;
	bool done=false;
	unsigned draws=0;
};

#ifdef __HAIKU__
// Tracker often supplies no arguments. Use the actual image, never a
// basename match. A packaged --check-view or --qualify-* remains a client.
namespace suite {
constexpr const char* desktop="/boot/home/Desktop/N150 GPU Test";
constexpr const char* script="/boot/home/config/settings/N150-Run.sh";
constexpr const char* guard="/boot/home/config/settings/.N150-GPU-Test.lock";
constexpr const char* results="/boot/home/Desktop/N150-Results";
constexpr const char* summary="/boot/home/Desktop/N150-Results/SUMMARY.txt";
constexpr const char* zip="/boot/home/Desktop/N150-Results.zip";

bool requested(int argc,char** argv)
{
	if (argc==2) return !strcmp(argv[1],"--suite");
	if (argc!=1) return false;
	int32 index=0;
	image_info image{};
	while (get_next_image_info(B_CURRENT_TEAM,&index,&image)==B_OK)
		if (image.type==B_APP_IMAGE) return !strcmp(image.name,desktop);
	return false;
}

int notice(const char* body,bool confirm=false,bool error=false)
{
	auto* alert=new(std::nothrow) BAlert("N150 GPU Test",body,
		confirm ? "Отмена":"Закрыть",confirm ? "Запустить":nullptr,nullptr,
		B_WIDTH_AS_USUAL,error ? B_STOP_ALERT:B_INFO_ALERT);
	if (!alert) return -1;
	alert->SetShortcut(0,B_ESCAPE);
	return alert->Go();
}

// Do not consume the one-shot results directory in portrait mode.
// Only this GUI entry point requires the logical panel orientation.
// Keep --check-view usable on std VGA and never change RC2 settings.
bool readyScreen()
{
	BScreen screen;
	if (!screen.IsValid()) {
		notice("Экран пока недоступен. Дождитесь загрузки рабочего стола и снова откройте N150 GPU Test.",false,true);
		return false;
	}
	const BRect frame=screen.Frame();
	if (frame==BRect(0,0,1919,1199)) return true;
	notice(frame==BRect(0,0,1199,1919)
		? "Откройте настройки экрана (Preferences → Screen) и примените поворот на 90° в нужную сторону. "
			"Когда рабочий стол станет 1920×1200, снова откройте N150 GPU Test."
		: "Для испытаний нужен рабочий стол 1920×1200. Проверьте настройки экрана и снова откройте N150 GPU Test.",
		false,true);
	return false;
}

bool occupied()
{
	struct stat info{};
	for (const char* path:{results,zip})
		if (!lstat(path,&info) || errno!=ENOENT) return true;
	return false;
}

bool readSummary(char* text,size_t capacity)
{
	struct stat info{};
	if (lstat(results,&info) || !S_ISDIR(info.st_mode)
		|| lstat(summary,&info) || !S_ISREG(info.st_mode)
		|| info.st_size<=0 || uint64_t(info.st_size)>=capacity) return false;
	auto* file=fopen(summary,"rb");
	if (!file) return false;
	const size_t length=fread(text,1,capacity,file);
	const bool ok=length==size_t(info.st_size) && !ferror(file) && !memchr(text,0,length);
	if (fclose(file) || !ok) return false;
	text[length]=0;
	return true;
}

int report(int code,bool existing)
{
	char text[8192],message[9216],title[160];
	struct stat info{};
	const bool available=readSummary(text,sizeof(text));
	const bool archived=!lstat(zip,&info) && S_ISREG(info.st_mode) && info.st_size>0;
	if (existing) strcpy(title,"Обнаружены файлы прошлого запуска. Повторный запуск отменён.");
	else if (code) snprintf(title,sizeof(title),"Программа испытаний завершилась с кодом %d.",code);
	else strcpy(title,"Испытания N150 завершены.");
	snprintf(message,sizeof(message),"%s\n\n%s\n\n%s",title,
		available ? text:"Сводка N150-Results/SUMMARY.txt недоступна.",
		archived ? "Архив на рабочем столе — N150-Results.zip."
			: "На рабочем столе нет готового архива N150-Results.zip.");
	const int answer=notice(message,false,code || !available || !archived);
	if (existing) return 73;
	if (code) return code;
	return available && archived && answer>=0 ? 0:1;
}

int launch()
{
	// An atomic directory claim protects against a second Tracker launch
	// before the script has created any output. Leave all reports intact.
	if (mkdir(guard,0700)) {
		if (errno==EEXIST) return 75; // No extra window over a live pixel test.
		notice("Не удалось создать каталог блокировки в config/settings.",false,true);
		return 1;
	}
	struct Release { ~Release() { rmdir(guard); } } release;
	if (occupied()) return report(0,true);
	const char* shell=nullptr;
	for (const auto* path:{"/bin/bash","/system/bin/bash","/boot/system/bin/bash"})
		if (!access(path,X_OK)) { shell=path; break; }
	struct stat info{};
	if (!shell || lstat(script,&info) || !S_ISREG(info.st_mode) || access(script,R_OK)) {
		notice("Не найден Bash или недоступен файл N150-Run.sh в config/settings.",false,true);
		return 127;
	}
	if (!readyScreen()) return 75;
	const int start=notice("Запустить испытания графики Intel N150?\n\n"
		"Во время проверки не перемещайте окна и не пользуйтесь мышью и клавиатурой. "
		"Когда проверка закончится, откроется сводка. Архив появится на рабочем столе.",true);
	if (start!=1) return start==0 ? 130:1;
	if (occupied()) return report(0,true);
	if (!readyScreen()) return 75;
	char* args[]={const_cast<char*>(shell),const_cast<char*>(script),nullptr};
	pid_t child;
	if (posix_spawn(&child,shell,nullptr,nullptr,args,environ)!=0) {
		notice("Не удалось запустить N150-Run.sh через Bash.",false,true);
		return 127;
	}
	int status;
	pid_t waited;
	do waited=waitpid(child,&status,0); while (waited<0 && errno==EINTR);
	if (waited!=child) return report(1,false);
	return report(WIFEXITED(status) ? WEXITSTATUS(status):
		WIFSIGNALED(status) ? 128+WTERMSIG(status):1,false);
}

// BAlert owns its own window thread. Only this worker waits for the
// dialogs, child process and filesystem. No suite window covers the
// BView readback. The original app signature stays free for child tools.
class Application final : public BApplication {
public:
	explicit Application(status_t* init):
		BApplication("application/x-vnd.RenkuOS-N150GPUTest",init) {}
	void ReadyToRun() override {
		if (started) return;
		started=pthread_create(&worker,nullptr,runWorker,this)==0;
		if (!started) { Quit(); return; }
		SetPulseRate(150000);
	}
	void Pulse() override { if (finished.load()) Quit(); }
	bool QuitRequested() override { return finished.load(); }
	int execute() {
		Run();
		return started && !pthread_join(worker,nullptr) ? result:1;
	}
private:
	static void* runWorker(void* data) {
		auto* self=static_cast<Application*>(data);
		self->result=launch();
		self->finished.store(true);
		return nullptr;
	}
	pthread_t worker{};
	bool started=false;
	std::atomic<bool> finished{false};
	int result=1;
};

int run()
{
	status_t init=B_OK;
	Application app(&init);
	return init==B_OK && app.InitCheck()==B_OK ? app.execute():1;
}
} // namespace suite
#endif

int manual(uint32_t op)
{
	BApplication app("application/x-vnd.RenkuOS-N150DesktopRun");
	if (app.InitCheck()!=B_OK) return 1;
	n150_qualification::Command command;
	const BRect bounds(0,0,191,95);
	auto* window=new(std::nothrow) BWindow(bounds,"N150 Qualification",B_NO_BORDER_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL,B_NOT_RESIZABLE|B_NOT_ZOOMABLE|B_CLOSE_ON_ESCAPE|B_QUIT_ON_WINDOW_CLOSE);
	if (!window) return 1;
	auto* view=new(std::nothrow) Trigger(bounds,command);
	if (!view || !command.start(op)) {
		fprintf(stderr,"TL18_QUAL packaged client or mailbox unavailable\n");
		delete view;
		window->Quit();
		return 1;
	}
	window->AddChild(view);
	window->SetPulseRate(150000);
	window->Show();
	app.Run();
	return exitCode.load();
}
}

int main(int argc,char** argv)
{
#ifdef __HAIKU__
	if (suite::requested(argc,argv)) return suite::run();
#endif
	if (argc==2 && !strcmp(argv[1],"--qualify-main")) return manual(N150_FRAME_HEVC_MAIN);
	if (argc==2 && !strcmp(argv[1],"--qualify-main10")) return manual(N150_FRAME_HEVC_MAIN10);
	if (argc==2 && !strcmp(argv[1],"--qualify-vp9-0")) return manual(N150_FRAME_VP9_0);
	if (argc==2 && !strcmp(argv[1],"--qualify-vp9-2")) return manual(N150_FRAME_VP9_2);
	if (argc==2 && !strcmp(argv[1],"--finish-session")) return manual(N150_FRAME_FINISH);
	if (argc==2 && !strcmp(argv[1],"--qualify-vcs-ip")) return manual(N150_FRAME_VCS_IP);
	if (argc==2 && !strcmp(argv[1],"--qualify-vcs")) return manual(N150_FRAME_VCS_IDR);
	if (argc==2 && !strcmp(argv[1],"--qualify-rcs")) return manual(N150_FRAME_RCS_DRAW);
	const bool present=argc==2 && !strcmp(argv[1],"--present-gl");
	const bool check=present || (argc==2 && !strcmp(argv[1],"--check-view"));
	if (!check && (argc!=4 || (strcmp(argv[1],"--cpu") && strcmp(argv[1],"--server"))
		|| (strcmp(argv[2],"full") && strcmp(argv[2],"window")))) {
		fprintf(stderr,"usage: n150_desktop_run --cpu|--server full|window 480..4096 (multiple of 8)\n       n150_desktop_run --check-view|--present-gl|--qualify-vcs|--qualify-vcs-ip|--qualify-rcs|--qualify-main|--qualify-main10|--qualify-vp9-0|--qualify-vp9-2|--finish-session\n");
		return 2;
	}
	char* end=nullptr;
	const unsigned long count=check ? checkSteps:strtoul(argv[3],&end,10);
	if (!check && (*end || count<480 || count>limit || count%8)) return 2;
	// Only the pre-draw readiness checks may ask the QEMU harness to retry.
	if (check && findServer()<0) return 75;
	// The one-argument constructor can exit before InitCheck on failure.
	int32 init=B_OK;
	BApplication app("application/x-vnd.RenkuOS-N150DesktopRun",&init);
	if (init!=B_OK || app.InitCheck()!=B_OK) return check ? 75:1;
	BScreen screen;
	const auto mode=check ? Mode{}:timing(screen);
	Scene scene(!check && !strcmp(argv[2],"window"));
	unsigned x=0,y=0;
	if (check) {
		// Works on std VGA too. No mode setting, role or hardware probe.
		if (!screen.IsValid()) return 75;
		const auto frame=screen.Frame();
		if (!frame.Contains(BRect(0,0,639,479))) return 75;
		scene.w=400;
		scene.h=256;
		x=(frame.IntegerWidth()+1-scene.w)/2;
		y=(frame.IntegerHeight()+1-scene.h)/2;
	} else if (mode.interval()<1000 || mode.interval()>100000) return 1;
	const BRect bounds=rect({0,0,scene.w,scene.h});
	auto* window=new(std::nothrow) BWindow(rect({x,y,scene.w,scene.h}),"N150 Desktop Run",B_NO_BORDER_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL,B_NOT_RESIZABLE|B_NOT_ZOOMABLE|B_CLOSE_ON_ESCAPE|B_QUIT_ON_WINDOW_CLOSE);
	if (!window) return 1;
	auto* view=new(std::nothrow) RunView(bounds,scene,mode,!strcmp(argv[1],"--cpu"),count,check);
	if (!view || !view->init(present)) { delete view; window->Quit(); return 1; }
	window->AddChild(view);
	window->SetPulseRate(check ? 16667:mode.interval());
	window->Show();
	app.Run();
	return exitCode.load();
}
