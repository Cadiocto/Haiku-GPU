// SPDX-License-Identifier: MIT
// Report files only. No link to the Interface Kit benchmark or device APIs.
#include "N150SuiteArchive.h"
#include "N150SuiteStats.h"

namespace {
using namespace n150_suite_stats;
constexpr char cpuLog[]="/boot/home/Desktop/N150-Results/cpu.log";
constexpr char serverLog[]="/boot/home/Desktop/N150-Results/server.log";

// Independent opens of the same new file, both kept by the launcher.
// Remove its name before the first GL call. Never include RGBA in the ZIP.
// BFS may still report one link on an unlinked, open vnode.
bool windowStream(off_t expected)
{
	struct stat out{},in{},entry{};
	if (fstat(8,&out) || fstat(9,&in) || !S_ISREG(out.st_mode)
		|| !n150_archive::detail::same(out,in) || out.st_size!=expected
		|| in.st_size!=expected || lseek(8,0,SEEK_CUR)!=expected
		|| lseek(9,0,SEEK_CUR)!=0) return false;
	if (expected) return true;
	const char* path="/boot/home/Desktop/N150-Results/.iris-rgba";
	return out.st_nlink==1 && !(out.st_mode&0077) && !lstat(path,&entry)
		&& n150_archive::detail::same(out,entry) && !unlink(path);
}

// Separate from N150_STATS so its single-record protocol remains stable.
bool pacingLine(const Result& r)
{
	return printf("N150_PACING route=%s count=%u period_us=%llu longest_late_gap_run=%u "
		"sync_us=%llu/%llu/%llu gap_us=%llu/%llu/%llu copy_us=%llu/%llu/%llu "
		"fill_us=%llu/%llu/%llu batch_us=%llu/%llu/%llu ranks=50/95/99 scanout=UNMEASURED\n",
		r.route,r.count,r.period,r.longest,r.all.p50,r.all.p95,r.all.p99,
		r.returns.p50,r.returns.p95,r.returns.p99,r.copy.p50,r.copy.p95,r.copy.p99,
		r.fill.p50,r.fill.p95,r.fill.p99,r.batch.p50,r.batch.p95,r.batch.p99)>0
		&& printf("N150_SYNC route=%s max_us=%llu max_gap_us=%llu "
			"first_n=32 first_us=%llu/%llu/%llu/%llu steady_n=%u steady_us=%llu/%llu/%llu/%llu "
			"ranks=50/95/99/max scanout=UNMEASURED\n",r.route,r.maxSync,r.maxGap,
			r.initial.p50,r.initial.p95,r.initial.p99,r.maxInitial,r.count-32,
			r.steady.p50,r.steady.p95,r.steady.p99,r.maxSteady)>0;
}

bool pacing()
{
	Result cpu{},view{};
	Times sync{},readback{};
	if (!window(cpuLog,cpu) || strcmp(cpu.route,"cpu_bitmap") || cpu.count!=480
		|| !window(serverLog,view) || strcmp(view.route,"view") || view.count!=480
		|| cpu.period!=view.period || cpu.begin+cpu.duration>=view.begin) return false;
	const auto screen=[&](FILE* file) {
		Input in(file);
		auto group=[&](unsigned n,Times& times) {
			U values[17],total=0;
			for (unsigned i=0;i<n;++i) {
				if ((i && !in.take("/")) || !in.number(values[i])
					|| values[i]>60000000-total) return false;
				total+=values[i];
			}
			times=distribution(values,n);
			return true;
		};
		return in.take("TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 rgb_pixels=1740800 "
				"bad_rgb=0 bgr_fnv64=971b60326d5a6d41 scanout=UNMEASURED\n"
				"TL18_VIEW_TIMES screen=1920x1200 sync_us=")
			&& group(16,sync) && in.take(" read_us=") && group(17,readback)
			&& in.take("\n") && in.next==EOF;
	};
	return readLog("/boot/home/Desktop/N150-Results/view.log",screen)
		&& pacingLine(cpu) && pacingLine(view)
		&& printf("N150_SCREEN logical=1920x1200 sample=400x256 sync_n=16 read_n=17 "
			"sync_us=%llu/%llu/%llu read_us=%llu/%llu/%llu ranks=50/95/99 "
			"rgb32_read_B=6963200 bad_rgb=0 scanout=UNMEASURED\n",sync.p50,sync.p95,
			sync.p99,readback.p50,readback.p95,readback.p99)>0 && !fflush(stdout);
}

// The compositor records frame_total, frame_clock, frame_layers and
// frame_front in one callback. The front epoch is the display mapping.
// It is distinct from the FrameClient generation and the kernel sequence.
struct Snapshot {
	U gen,client,src,dst,submitted,complete,controls,issued,verified,fills,copies,batches;
	U pixels,upload,readback,commit,requests,declined,invalid,offline;
	U at,angle,layerRequests,layers,layerPixels,gather;
	U elapsed,maximum;
	U epoch,accepted,failed,empty,fallback,written,partial,n,first,last;
	Times cost,gap,transfer;
	U horizontal,vertical,kHz,milliHz,stamp[120],maxGap;
	unsigned index,late,longest,consecutive;

	bool total(Input& in) {
		auto field=[&](const char* name,U& value) { return in.take(name) && in.number(value); };
		return field(" gen=",gen) && field(" client=",client) && field(" src=",src)
			&& field(" dst=",dst) && field(" submit=",submitted) && field(" complete=",complete)
			&& field(" ctl=",controls) && field(" exec=",issued) && field(" verified=",verified)
			&& field(" fill=",fills) && field(" copy=",copies) && field(" batch=",batches)
			&& field(" pixels=",pixels) && field(" upload_B=",upload) && field(" read_B=",readback)
			&& field(" commit_B=",commit) && field(" requests=",requests)
			&& field(" declined=",declined) && field(" invalid=",invalid) && field(" offline=",offline)
			&& in.take(" failed=0\n");
	}
	bool timing(Input& in) {
		return in.take(" sampled=") && in.exact(verified) && in.take(" total_us=")
			&& in.number(elapsed) && in.take(" n=") && in.exact(std::min(verified,120ULL))
			&& in.take(" p50_us=") && in.number(transfer.p50)
			&& in.take(" p95_us=") && in.number(transfer.p95)
			&& in.take(" p99_us=") && in.number(transfer.p99)
			&& in.take(" max_us=") && in.number(maximum) && in.take("\n")
			&& transfer.p50<=transfer.p95 && transfer.p95<=transfer.p99
			&& transfer.p99<=maximum && maximum<=elapsed;
	}
	bool clock(Input& in) {
		return in.take(" at_us=") && in.number(at) && in.take(" angle=") && in.number(angle)
			&& in.take(" requests=") && in.exact(requests)
			&& in.take(" complete=") && in.exact(complete) && in.take("\n");
	}
	bool layer(Input& in) {
		return in.take(" requests=") && in.number(layerRequests) && in.take(" verified=")
			&& in.number(layers) && in.take(" pixels=") && in.number(layerPixels)
			&& in.take(" gather_B=") && in.number(gather) && in.take(" complete=")
			&& in.exact(complete) && in.take("\n");
	}
	bool front(Input& in) {
		auto ranks=[&](Times& t) {
			return in.number(t.p50) && in.take("/") && in.number(t.p95) && in.take("/")
				&& in.number(t.p99) && t.p50<=t.p95 && t.p95<=t.p99;
		};
		return in.take(" at_us=") && in.exact(at) && in.take(" epoch=") && in.number(epoch)
			&& in.take(" angle=") && in.exact(angle) && in.take(" accepted=") && in.number(accepted)
			&& in.take(" failed=") && in.number(failed) && in.take(" empty=") && in.number(empty)
			&& in.take(" fallback=") && in.number(fallback) && in.take(" pixels=") && in.number(written)
			&& in.take(" partial=") && in.number(partial) && in.take(" n=") && in.number(n)
			&& in.take(" first_us=") && in.number(first) && in.take(" last_us=") && in.number(last)
			&& in.take(" cost_us=") && ranks(cost) && in.take(" gap_us=") && ranks(gap) && in.take("\n");
	}
	bool mode(Input& in,U period) {
		if (!in.take("at_us=") || !in.exact(at) || !in.take(" epoch=") || !in.exact(epoch)
			|| !in.take(" angle=") || !in.exact(angle)
			|| !in.take(" panel=1200x1920 logical=1920x1200 pitch_B=4800 rgb32=1 flip=0 "
				"active=1200x1920 totals=") || !in.number(horizontal) || !in.take("x")
			|| !in.number(vertical) || !in.take(" kHz=") || !in.number(kHz)
			|| !in.take(" interlaced=0 scanout=UNMEASURED\n")
			|| horizontal<1200 || horizontal>UINT16_MAX || vertical<1920 || vertical>UINT16_MAX
			|| !kHz || kHz>UINT32_MAX) return false;
		const U total=horizontal*vertical;
		milliHz=(kHz*1000000+total/2)/total;
		index=1;
		late=longest=consecutive=0;
		maxGap=0;
		stamp[0]=first;
		return (total*1000+kHz/2)/kHz==period;
	}
	bool intervals(Input& in,U period) {
		if (index>=n || !in.take("at_us=") || !in.exact(at)
			|| !in.take(" first=") || !in.exact(index) || !in.take(" us=")) return false;
		for (unsigned i=0;i<16 && index<n;++i,++index) {
			U delay;
			if ((i && !in.take("/")) || !in.number(delay) || delay>last-stamp[index-1])
				return false;
			stamp[index]=stamp[index-1]+delay;
			if (delay>period+period/2) {
				++late;
				longest=std::max(longest,++consecutive);
			} else consecutive=0;
			maxGap=std::max(maxGap,delay);
		}
		return in.take("\n");
	}
	bool ranks() const {
		if (n<=1) return gap.p99==0;
		if (index!=n || stamp[n-1]!=last) return false;
		U data[119];
		for (unsigned i=1;i<n;++i) data[i-1]=stamp[i]-stamp[i-1];
		const auto measured=distribution(data,unsigned(n-1));
		return gap.p50==measured.p50 && gap.p95==measured.p95 && gap.p99==measured.p99;
	}
	bool valid() const {
		return gen && client && client<=UINT32_MAX && src==((client+1)<<32)-2 && dst==src+1
			&& submitted==complete && complete==verified && verified<=issued && issued<=controls
			&& fills+copies<=verified && batches==verified-fills-copies && requests==verified+declined
			&& pixels>=verified && pixels<=INT64_MAX/4 && commit==4*pixels && readback==commit
			&& !(upload%4) && upload<=readback && 4*copies<=upload && 4*fills<=readback-upload
			&& layerRequests<=requests && layers<=layerRequests
			&& layers<=verified && layers<=layerPixels && layerPixels<=pixels && !(gather%4)
			&& epoch && (angle==90 || angle==270) && n==std::min(accepted,120ULL) && elapsed<=at
			&& written>=accepted && written<=INT64_MAX/4 && first<=last && last<=at
			&& cost.p99<=last && gap.p99<=last-first && (n || (!last && !written))
			&& (n>=2 || first==last);
	}
	bool follows(const Snapshot& p) const {
		if (accepted<p.accepted || horizontal!=p.horizontal || vertical!=p.vertical
			|| kHz!=p.kHz) return false;
		// If two ring snapshots overlap, every common timestamp is immutable.
		const U start=accepted-n;
		const U oldStart=p.accepted-p.n;
		for (U i=start;i<p.accepted;++i)
			if (stamp[i-start]!=p.stamp[i-oldStart]) return false;
		if (p.accepted<accepted && start<=p.accepted && stamp[p.accepted-start]<p.at)
			return false;
		return gen==p.gen && client==p.client && epoch==p.epoch && angle==p.angle && at>p.at
			&& complete>=p.complete && controls>=p.controls && issued>=p.issued && elapsed>=p.elapsed
			&& elapsed-p.elapsed<=at-p.at && (complete-p.complete<120 || maximum<=elapsed-p.elapsed)
			&& fills>=p.fills && copies>=p.copies && batches>=p.batches && declined>=p.declined
			&& invalid>=p.invalid && offline>=p.offline && upload>=p.upload && pixels>=p.pixels
			&& pixels-p.pixels>=complete-p.complete && upload-p.upload<=commit-p.commit
			&& layerRequests>=p.layerRequests && layers>=p.layers && layerPixels>=p.layerPixels
			&& layers-p.layers<=layerRequests-p.layerRequests && layers-p.layers<=complete-p.complete
			&& layerPixels-p.layerPixels>=layers-p.layers
			&& layerPixels-p.layerPixels<=pixels-p.pixels && gather>=p.gather
			&& failed>=p.failed && empty>=p.empty && fallback>=p.fallback && partial>=p.partial
			&& accepted>=p.accepted && written>=p.written && written-p.written>=accepted-p.accepted
			&& first>=p.first && last>=p.last
			&& (accepted!=p.accepted || (written==p.written && first==p.first && last==p.last))
			&& (accepted-p.accepted<120 || first>=p.at);
	}
};

bool traffic()
{
	Result view{};
	if (!window(serverLog,view) || strcmp(view.route,"view") || view.count!=480) return false;
	Snapshot start{},end{};
	unsigned count=0;
	const auto frames=[&](FILE* file) {
		Input in(file);
		Snapshot current{};
		enum { Idle,Total,Timing,Clock,Layers,Front,Mode } stage=Idle;
		U previous=0;
		while (in.next!=EOF) {
			if (in.take("app_server TL18 frame_")) {
				if (in.next=='t') {
					in.take("t");
					if (stage==Idle && in.take("otal") && current.total(in)) stage=Total;
					else if (stage==Total && in.take("iming") && current.timing(in)) stage=Timing;
					else return false;
					continue;
				}
				if (in.next=='c') {
					if (stage!=Timing || !in.take("clock") || !current.clock(in)
						|| current.at<=previous) return false;
					previous=current.at;
					stage=current.at>=view.begin && current.at<=view.begin+view.duration ? Clock:Idle;
					continue;
				}
				if (in.next=='l' && previous>=view.begin && previous<=view.begin+view.duration) {
					if (stage!=Clock || !in.take("layers") || !current.layer(in)) return false;
					stage=Layers;
					continue;
				}
				if (in.next=='f' && previous>=view.begin && previous<=view.begin+view.duration) {
					if (stage!=Layers || !in.take("front") || !current.front(in) || !current.valid())
						return false;
					stage=Front;
					continue;
				}
				if (previous>=view.begin && previous<=view.begin+view.duration
					&& (in.next=='m' || in.next=='i')) {
					const bool display=in.next=='m';
					if (display && in.take("mode ")) {
						if (stage!=Front || !current.mode(in,view.period)) return false;
						stage=Mode;
					} else if (!display && in.take("intervals ")) {
						if (stage!=Mode || !current.intervals(in,view.period)) return false;
					} else {
						// e.g. frame_moves, outside the interval protocol
						while (in.next>=32 && in.next<=126) in.next=fgetc(file);
						if (!in.take("\n")) return false;
						continue;
					}
					if (current.index>=current.n) {
						if (!current.ranks() || (count && !current.follows(end))) return false;
						if (!count) start=current;
						++count;
						end=current;
						stage=Idle;
					}
					continue;
				}
			}
			while (in.next>=32 && in.next<=126) in.next=fgetc(file);
			if (!in.take("\n")) return false;
		}
		return stage==Idle;
	};
	// Never attribute a rolling window containing pre-benchmark activity
	// to this run. Deltas span only the time between the two snapshots.
	if (!readLog("/boot/home/Desktop/N150-Results/desktop.log",frames) || count<2
		|| end.accepted-start.accepted<120 || end.first<start.at || end.complete-start.complete<120)
		return false;
	return printf("N150_COPIES scope=app_server gen=%llu client=%llu seq=%llu/%llu snapshots=%u "
			"span_us=%llu upload_B=%llu read_B=%llu commit_B=%llu layer_gather_B=%llu "
			"front_store_B=%llu declined=%llu client_total_us=%llu client_last_120_us=%llu/%llu/%llu "
			"ranks=50/95/99\n",end.gen,end.client,start.complete,end.complete,count,
			end.at-start.at,end.upload-start.upload,end.readback-start.readback,end.commit-start.commit,
			end.gather-start.gather,4*(end.written-start.written),end.declined-start.declined,
			end.elapsed-start.elapsed,end.transfer.p50,end.transfer.p95,end.transfer.p99)>0
		&& printf("N150_FRONT epoch=%llu angle=%llu accepted=%llu failed=%llu fallback=%llu empty=%llu "
			"partial_px=%llu recent_n=120 cost_us=%llu/%llu/%llu gap_us=%llu/%llu/%llu "
			"ranks=50/95/99 scanout=UNMEASURED\n",end.epoch,end.angle,end.accepted-start.accepted,
			end.failed-start.failed,end.fallback-start.fallback,end.empty-start.empty,
			end.partial-start.partial,end.cost.p50,end.cost.p95,end.cost.p99,
			end.gap.p50,end.gap.p95,end.gap.p99)>0
		&& printf("N150_MODE epoch=%llu angle=%llu panel=1200x1920 logical=1920x1200 "
			"pitch_B=4800 rgb32=1 totals=%llux%llu kHz=%llu nominal_mHz=%llu "
			"period_us=%llu refresh=UNMEASURED scanout=UNMEASURED\n",end.epoch,end.angle,
			end.horizontal,end.vertical,end.kHz,end.milliHz,view.period)>0
		&& printf("N150_DELIVERY scope=CPU_ROTATED_STORES recent_n=120 first_us=%llu last_us=%llu "
			"max_gap_us=%llu late_gaps=%u longest_late_gap_run=%u scanout=UNMEASURED\n",
			end.first,end.last,end.maxGap,end.late,end.longest)>0 && !fflush(stdout);
}
}

int main(int argc,char** argv)
{
	if (argc!=2) return 2;
	if (!strcmp(argv[1],"pbo-begin")) return windowStream(0) ? 0:1;
	if (!strcmp(argv[1],"pbo-pair")) return windowStream(131072) ? 0:1;
	if (!strcmp(argv[1],"pbo-both")) return windowStream(262144) ? 0:1;
	if (!strcmp(argv[1],"archive"))
		return n150_archive::save("/boot/home/Desktop/N150-Results",
			"/boot/home/Desktop/N150-Results.zip");
	if (!strcmp(argv[1],"cpu")) return n150SuiteStats(cpuLog);
	if (!strcmp(argv[1],"server")) return n150SuiteStats(serverLog);
	if (!strcmp(argv[1],"pacing")) return pacing() ? 0:1;
	if (!strcmp(argv[1],"traffic")) return traffic() ? 0:1;
	return 2;
}
