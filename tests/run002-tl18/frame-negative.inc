// SPDX-License-Identifier: MIT
void rejectFrames()
{
	const auto openOne=[] {
		const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
		assert(fd>=0);
		return fd;
	};
	const auto send=[](int fd,n150_frame_command& q) {
		return ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q));
	};
	static uint8_t input[N150_FRAME_BYTES],output[N150_FRAME_BYTES];
	memset(output,0x6a,sizeof(output));
	for (unsigned op:{N150_FRAME_EXEC,N150_FRAME_REGIONS}) for (unsigned mode=0;mode<16;++mode) {
		const int fd=openOne();
		n150_frame_command q{};
		q.version=N150_FRAME_VERSION;
		q.operation=N150_FRAME_ACQUIRE;
		++team;
		assert(send(fd,q)<0 && lastStatus==B_NOT_ALLOWED);
		--team;
		assert(!send(fd,q) && q.client && q.generation);
		q.operation=op;
		q.submitted=q.count=1;
		q.input=uintptr_t(input);
		q.output=uintptr_t(output);
		q.rect[0]={0,0,20,20,0,0,0xff556677,N150_FRAME_FILL};
		switch (mode) {
			case 0: ++q.generation; break;
			case 1: ++q.client; break;
			case 2: ++q.submitted; break;
			case 3: ++q.completed; break;
			case 4: q.output=q.input+1; break;
			case 5: q.input=UINT64_MAX-2; break;
			case 6: q.output=uintptr_t(&q); break;
			case 7: q.rect[0].x=UINT32_MAX; break;
			case 8: q.rect[0].h=1201; break;
			case 9: q.count=2; q.rect[1]=q.rect[0]; break;
			case 10: q.rect[15].w=1; break;
			case 11: q.source=q.destination; break;
			case 12: q.verified=1; break;
			case 13: q.count=17; break;
			case 14: q.operation=N150_FRAME_ACQUIRE; break;
			case 15: {
				const int second=openOne();
				n150_frame_command r{};
				r.operation=N150_FRAME_ACQUIRE;
				r.version=N150_FRAME_VERSION;
				assert(!send(second,r) && q.client!=r.client && send(second,q)<0);
				assert(!close(second));
				q.client=r.client;
				break;
			}
		}
		assert(send(fd,q)<0);
		q={}; q.version=N150_FRAME_VERSION; q.operation=N150_FRAME_ACQUIRE;
		assert(send(fd,q)<0 && !close(fd));
	}
	for (auto b:output) assert(b==0x6a);
	puts("PASS full and regional frame ioctl each rejected 16 malformed/stale/overlapping requests and foreign team");
}

void longFrames()
{
	static uint32_t input[N150_FRAME_BYTES/4],output[N150_FRAME_BYTES/4];
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(fd>=0);
	n150_frame_command q{};
	q.version=N150_FRAME_VERSION;
	q.operation=N150_FRAME_ACQUIRE;
	assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))==0);
	q.input=uintptr_t(input);
	q.output=uintptr_t(output);
	q.count=1;
	q.operation=N150_FRAME_EXEC;
	for (unsigned i=1;i<=2049;++i) {
		q.verified=0;
		q.submitted=i;
		q.rect[0]={1,1,1919,1199,0,0,0,N150_FRAME_COPY};
		input[0]=i;
		input[1198*1920+1918]=~i;
		assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))==0);
		assert(q.verified && q.completed==i && output[1921]==i && output[0]==i
			&& output[1200*1920-1]==~i && !output[1920]);
		if (!(i%256) || i>2040) printf("frame series %u/2049\n",i);
	}
	assert(close(fd)==0);
	puts("PASS full frames 2049 one client crossed CSB tag rollover");
}

void finishClient()
{
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(fd>=0);
	n150_frame_command q{};
	q.version=N150_FRAME_VERSION;
	q.operation=N150_FRAME_ACQUIRE;
	assert(!ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q)));
	auto frame=q;
	static uint32_t src[N150_FRAME_BYTES/4],dst[N150_FRAME_BYTES/4];
	frame.operation=N150_FRAME_REGIONS;
	frame.submitted=1;
	frame.count=1;
	frame.input=uintptr_t(src);
	frame.output=uintptr_t(dst);
	frame.rect[0]={0,0,20,20,0,0,0xff556677,N150_FRAME_FILL};
	assert(!ioctl(fd,N150_FRAME_CONTROL,&frame,sizeof(frame)) && frame.verified && frame.completed==1);
	q.operation=N150_FRAME_FINISH;
	q.completed=frame.completed;
	assert(!ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q)) && q.verified);
	q.verified=0;
	assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))<0 && !q.verified);
	assert(!close(fd));
}

#ifdef N150_TEST_DRAWING
// The same small shifted copy must leave user gaps untouched for REGIONS
// and replace the entire image for EXEC, even after a regional result.
void alternateCapture(unsigned corrupt)
{
	static uint32_t input[N150_FRAME_BYTES/4],output[N150_FRAME_BYTES/4];
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(fd>=0);
	n150_frame_command q{};
	q.version=N150_FRAME_VERSION;
	q.operation=N150_FRAME_ACQUIRE;
	assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))==0);
	q.input=uintptr_t(input);
	q.output=uintptr_t(output);
	q.count=1;
	q.rect[0]={1711,1165,209,35,111,6,0,N150_FRAME_COPY};
	if (corrupt) {
		memset(output,0xba,sizeof(output));
		q.operation=corrupt==3 ? N150_FRAME_EXEC:N150_FRAME_REGIONS;
		if (corrupt==2) q.rect[0]={1,1,1919,1199,0,0,0,N150_FRAME_COPY};
		q.submitted=1;
		assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))<0 && lastStatus==B_BUSY);
		assert(!q.verified && !q.completed);
		assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))<0 && lastStatus==B_NOT_ALLOWED);
		for (auto pixel:output) assert(pixel==0xbabababa);
		assert(close(fd)==0);
		return;
	}
	for (unsigned op:{N150_FRAME_EXEC,N150_FRAME_REGIONS,N150_FRAME_EXEC}) {
		q.operation=op;
		q.verified=0;
		q.submitted=q.completed+1;
		for (unsigned i=0;i<1920*1200;++i) {
			input[i]=0x12340000u+unsigned(q.submitted)+i;
			output[i]=0xdeadbeef;
		}
		assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))==0);
		assert(q.verified && q.completed==q.submitted);
		for (unsigned y=0;y<1200;++y) for (unsigned x=0;x<1920;++x) {
			const auto at=y*1920+x;
			const auto expected=x>=1711 && y>=1165 ? input[(y-1165+6)*1920+x-1711+111]
				:op==N150_FRAME_EXEC ? input[at]:0xdeadbeef;
			assert(output[at]==expected);
		}
	}
	assert(close(fd)==0);
}
#endif

#if defined(N150_TEST_IRIS_OWNER) || defined(N150_TEST_MEDIA_OWNER)
// A valid desktop request denied by the reserved private service must
// preserve the acquired file, generation and next BCS sequence number.
void reservedClient(unsigned op)
{
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(fd>=0);
	const auto send=[fd](n150_frame_command& q) {
		return ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q));
	};
	n150_frame_command acquired{};
	acquired.version=N150_FRAME_VERSION;
	acquired.operation=N150_FRAME_ACQUIRE;
	assert(!send(acquired));
	static uint32_t src[N150_FRAME_BYTES/4],dst[N150_FRAME_BYTES/4];
	for (unsigned i=0;i<2;++i) {
		auto q=acquired;
		q.operation=op;
		q.completed=i;
		auto expected=q;
		expected.operation=N150_FRAME_NOT_STARTED;
		assert(!send(q) && !q.verified && !memcmp(&q,&expected,sizeof(q)));
		q=acquired;
		q.operation=N150_FRAME_REGIONS;
		q.input=uintptr_t(src);
		q.output=uintptr_t(dst);
		q.completed=i;
		q.submitted=i+1;
		q.count=1;
		q.rect[0]={0,0,32,8,0,0,0xff556677u+i,N150_FRAME_FILL};
		assert(!send(q) && q.verified && q.completed==i+1
			&& dst[0]==0xff556677u+i && dst[31]==dst[0] && !dst[32]);
	}
	auto bad=acquired;
	bad.operation=op;
	bad.completed=1; // stale
	assert(send(bad)<0 && lastStatus==B_BAD_VALUE);
	bad.completed=2;
	assert(send(bad)<0 && lastStatus==B_NOT_ALLOWED);
	assert(close(fd)==0);
}
#endif

#ifdef N150_TEST_NO_POLICY
void dormantFile()
{
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(fd>=0);
	static uint32_t input[N150_FRAME_BYTES/4],output[N150_FRAME_BYTES/4];
	n150_frame_command base{};
	base.version=N150_FRAME_VERSION;
	base.operation=N150_FRAME_ACQUIRE;
	assert(!ioctl(fd,N150_FRAME_CONTROL,&base,sizeof(base)));
	for (unsigned n=1;n<=3;++n) {
		auto frame=base;
		frame.input=uintptr_t(input);
		frame.output=uintptr_t(output);
		frame.count=1;
		frame.operation=N150_FRAME_REGIONS;
		frame.submitted=n;
		frame.rect[0]={0,0,20,20,0,0,0xff556677,N150_FRAME_FILL};
		assert(!ioctl(fd,N150_FRAME_CONTROL,&frame,sizeof(frame)));
		assert(frame.verified && frame.completed==n);
		base.completed=n;
		if (n==3) break;
		auto q=base;
		q.operation=n==1 ? N150_FRAME_RCS_DRAW:N150_FRAME_VCS_IP;
		assert(!ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q)));
		assert(!q.verified && q.operation==N150_FRAME_NOT_STARTED);
	}
	assert(!close(fd));
}
void coldClients()
{
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(fd>=0);
	n150_frame_command q{};
	q.version=N150_FRAME_VERSION;
	q.operation=N150_FRAME_ACQUIRE;
	assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))==0);
	for (auto op:{N150_FRAME_RCS_DRAW,N150_FRAME_VCS_IP}) {
		q.operation=op;
		auto expected=q;
		expected.operation=N150_FRAME_NOT_STARTED;
		assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))==0);
		assert(!q.verified && !memcmp(&q,&expected,sizeof(q)));
	}
	q.operation=N150_FRAME_VCS_IP;
	assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))<0 && !q.verified);
	assert(!close(fd));
}
status_t qualificationClient(unsigned op)
{
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(fd>=0);
	n150_frame_command q{};
	q.version=N150_FRAME_VERSION;
	q.operation=N150_FRAME_ACQUIRE;
	assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))==0);
	q.operation=op;
	assert(ioctl(fd,N150_FRAME_CONTROL,&q,sizeof(q))<0 && !q.verified);
	const auto rc=lastStatus;
	assert(!close(fd));
	return rc;
}
#endif
