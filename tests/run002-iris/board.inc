// SPDX-License-Identifier: MIT
// Kernel-only directory fixture, distinct from the user render file.
using VideoIssuer=n150_media::NativeMediaIssuer;
NativeIrisIssuer boardIris,coldIris;
VideoIssuer boardMedia,coldMedia;
using Registry=NativeBoardAuthorities<boardIris,boardMedia>;
using Empty=NativeBoardAuthorities<coldIris,coldMedia>;
Registry registry;
Empty empty;
auto registration=Registry::registration<registry>();
auto render=Registry::iris();
auto media=Registry::media();
int policyCalls=0,policyPuts=0;
status_t policyStatus=B_ENTRY_NOT_FOUND;
bool corrupt=false;
void boardTest()
{
	using namespace n150_media;
	auto other=Empty::registration<empty>();
	assert(!strcmp(registration.info.name,RENKU_BOARD_QUALIFICATION));
	assert(registration.info.flags==B_KEEP_LOADED && registration.version==1
		&& registration.size==sizeof(registration) && registration.info.ops(B_MODULE_INIT)==B_OK);
	assert(other.start(0)==B_BAD_VALUE && other.start(7)==B_OK && other.start(7)==B_BUSY);
	assert(!other.iris(7) && !other.media(7) && Empty::iris().info.ops(B_MODULE_INIT)==B_ENTRY_NOT_FOUND
		&& Empty::media().info.ops(B_MODULE_INIT)==B_ENTRY_NOT_FOUND);
	assert(!strcmp(render.info.name,RENKU_BOARD_IRIS) && !strcmp(media.info.name,RENKU_BOARD_MEDIA));
	assert(!render.info.flags && !media.info.flags && !registration.iris(7) && !registration.media(7));
	assert(render.info.ops(B_MODULE_INIT)==B_ENTRY_NOT_FOUND && media.info.ops(B_MODULE_INIT)==B_ENTRY_NOT_FOUND);
	static uint8_t bytes[65536]{};
	static uint32_t pixels[1024]{};
	for (unsigned y=0;y<32;y++)
		for (unsigned x=0;x<32;x++)
			pixels[y*32+x]=(y>=4 && y<28 && x>=y && x<28) ? kRcsColor:kRcsPoison;
	RenderQualification q{0x46d48086,0x80391e50,0,9,{9,1,8,0x300,0,0,1,1},true,true,pixels};
	assert(q.valid() && !registration.stageIris(q,bytes));
	memcpy(bytes,iris_control::bytes,sizeof(iris_control::bytes));
	for (int i=0;i<8;i++) {
		auto bad=q;
		switch (i) {
			case 0: ++bad.pci; break;
			case 1: ++bad.revision; break;
			case 2: ++bad.subsystem; break;
			case 3: bad.stop.serial=0; break;
			case 4: ++bad.measuredEpoch; break;
			case 5: bad.loaded=false; break;
			case 6: bad.returned=false; break;
			case 7: pixels[0]^=1; break;
		}
		assert(!registration.stageIris(bad,bytes));
	}
	pixels[0]^=1;
	assert(registration.stageIris(q,bytes) && !registration.stageIris(q,bytes));
	bytes[65535]=1;
	constexpr uint32_t mask=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
	VideoIssuer::Results sample{0x46d48086,0x80391e50,0,mask,mask,mask,mask,mask,mask};
	assert(!registration.stageMedia(mask|RENKU_AV1_MAIN,0,sample));
	sample.stop=RENKU_HEVC_MAIN;
	assert(!registration.stageMedia(mask,0,sample));
	sample.stop=mask;
	assert(!other.stageMedia(mask,0,sample));
	assert(registration.stageMedia(mask,0,sample) && !registration.stageMedia(mask,0,sample));
	assert(!registration.iris(7) && !registration.media(7));
	assert(render.info.ops(B_MODULE_INIT)==B_ENTRY_NOT_FOUND && media.info.ops(B_MODULE_INIT)==B_ENTRY_NOT_FOUND);
	assert(registration.start(client.publisher)==B_OK && registration.start(7)==B_BUSY);
	assert(!registration.stageMedia(mask,0,sample) && !registration.iris(8) && !registration.media(8));
	assert(registration.iris(7)==&boardIris && registration.media(7)==&boardMedia);
	const char* name=nullptr;
	RcsIrisAuthority* reader=nullptr;
	auto take=[&]{ return acquireAuthority(RENKU_IRIS_AUTHORITY,RENKU_BOARD_IRIS,name,reader); };
	policyStatus=B_BUSY;
	assert(take()==B_BUSY && !reader && !name && policyCalls==1);
	policyStatus=B_ENTRY_NOT_FOUND;
	corrupt=true;
	assert(take()==B_BAD_DATA && !reader && !name && policyCalls==2);
	corrupt=false;
	assert(take()==B_OK && reader==&render && !strcmp(name,RENKU_BOARD_IRIS) && policyCalls==4);
	assert(take()==B_BAD_VALUE && policyCalls==4);
	RcsIrisProgram shader{};
	assert(reader->reference(7,shader) && shader.bytes[65535]==0);
	RcsIrisPeerPolicy renderPolicy{};
	assert(!reader->authorize(7,client.team,client.epoch,client.serial,renderPolicy));
	capture(boardIris);
	assert(boardIris.delegate(client,pci,inventory(),attest,issued()));
	assert(reader->authorize(7,client.team,client.epoch,client.serial,renderPolicy));
	assert(put_module(name)==B_OK && policyPuts==1);
	name=nullptr;
	MediaAuthority* worker=nullptr;
	assert(acquireAuthority(RENKU_MEDIA_AUTHORITY,RENKU_BOARD_MEDIA,name,worker)==B_OK);
	assert(worker==&media && !strcmp(name,RENKU_BOARD_MEDIA) && policyCalls==6);
	MediaReference reference{};
	assert(!worker->reference(8,reference) && worker->reference(7,reference));
	assert(reference.publisher==7 && reference.profiles==mask && !reference.disablePrefetch);
	MediaPermission permission{};
	assert(!worker->authorize(7,55,71,17,permission));
	assert(boardMedia.delegate(7,55,71,17,mask,1920,1088));
	assert(!worker->authorize(7,56,71,17,permission) && worker->authorize(7,55,71,17,permission));
	assert(worker->pin(permission,RENKU_HEVC_MAIN));
	assert(!boardMedia.revoke(17) && !boardMedia.drained());
	assert(worker->unpin(permission,RENKU_HEVC_MAIN) && boardMedia.drained());
	assert(put_module(name)==B_OK && policyPuts==2);
	assert(!worker->authorize(7,55,71,17,permission));
	puts("PASS native board registry, absent and ready issuers, exact platform paths, measured GL and VD0 policy model, GPU=NOT_RUN");
}
