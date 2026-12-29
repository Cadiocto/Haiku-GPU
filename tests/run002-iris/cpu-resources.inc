// SPDX-License-Identifier: MIT
// Optional Linux-only differential run against two isolated Mesa processes.
// The files are private to the no-op job and never installed or executed.
namespace {
struct CpuResources {
	const bool full=getenv("N150_IRIS_FULL_INPUTS")!=nullptr;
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
		assert(!full || dir);
		if (dir) read("reference",reference,sizeof(reference));
	}
	[[gnu::noinline]] [[gnu::noinline]] void importJob(const Job& j) const {
		assert(full && dir && (j.generation==20 || j.generation==21));
		const char* sub=j.generation==20?"seed0":"state";
		assert(j.count==(j.slot?9u:4u));
		for (unsigned i=0;i<j.count;++i) {
			const auto& b=j.objects[i];
			char name[32];
			if (j.slot && i && !b.writable)
				snprintf(name,sizeof(name),"%s/%u",sub,i);
			else snprintf(name,sizeof(name),"%s/%u%u",sub,j.slot,i);
			read(name,const_cast<void*>(b.storage),b.bytes);
		}
		if (j.slot) {
			const auto& code=j.objects[5];
			assert(code.bytes==sizeof(reference) && !memcmp(code.storage,reference,sizeof(reference)));
			const auto* words=static_cast<const uint32_t*>(j.objects[3].storage);
			assert(j.objects[3].bytes==16384);
			for (unsigned i=0;i<3072;++i) assert(words[i]==(j.generation==20?0u:65536u)+i);
		}
	}
	void supply(unsigned slot,const Binding* bos,unsigned length) const {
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
