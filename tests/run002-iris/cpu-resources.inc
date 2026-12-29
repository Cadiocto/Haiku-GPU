// SPDX-License-Identifier: MIT
// Optional Linux-only differential run against two isolated Mesa processes.
// The files are private to the no-op job and never installed or executed.
namespace {
struct CpuResources {
	const char* dir=getenv("N150_IRIS_CPU_DIR");
	uint8_t reference[65536]{0x5a};
	[[gnu::noinline]] void read(const char* item,void* out,size_t bytes) const {
		char path[1024];
		const int n=snprintf(path,sizeof(path),"%s/%s",dir,item);
		assert(n>0 && size_t(n)<sizeof(path));
		FILE* input=fopen(path,"rb");
		assert(input && fread(out,1,bytes,input)==bytes && fgetc(input)==EOF
			&& !ferror(input) && !fclose(input));
	}
	void init() {
		if (dir) read("reference",reference,sizeof(reference));
	}
	[[gnu::noinline]] void supply(unsigned slot,const Binding* bos,unsigned length) const {
		if (!dir) {
			memcpy(file[694],reference,sizeof(reference));
			return;
		}
		uint8_t batch[768]{};
		assert(length<=sizeof(batch));
		read(slot?"batch1":"batch0",batch,length);
		assert(!memcmp(batch,bos[0].storage,length));
		if (!slot) return;
		for (unsigned id:{2,4,5,6,7}) {
			const auto& b=bos[id];
			assert(!b.writable);
			char name[]="state/0";
			name[6]=char('0'+id);
			read(name,const_cast<void*>(b.storage),b.bytes);
		}
		assert(bos[5].storage!=reference && bos[5].bytes==sizeof(reference)
			&& !memcmp(bos[5].storage,reference,sizeof(reference)));
	}
} cpuResources;
}
