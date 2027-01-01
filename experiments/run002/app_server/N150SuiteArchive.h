// SPDX-License-Identifier: MIT
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// A single completed Live run, without a zip executable or libz.
// ZIP32 STORE, ASCII member names, fixed DOS date (1980-01-01).
namespace n150_archive {
namespace detail {

struct File {
	int fd;
	explicit File(int n=-1) : fd(n) {}
	File(const File&)=delete;
	File& operator=(const File&)=delete;
	~File() { if (fd>=0) close(fd); }
	bool finish() {
		const int n=fd;
		fd=-1;
		return close(n)==0;
	}
};

inline bool component(const char* p)
{
	return *p && strcmp(p,".") && strcmp(p,"..") && strlen(p)<=NAME_MAX;
}

// O_NOFOLLOW on the last component alone would still follow parent links.
inline int directory(const char* path,size_t length)
{
	if (!length || length>=PATH_MAX || *path!='/') return -1;
	constexpr int flags=O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC;
	int fd=open("/",flags);
	for (size_t pos=1;fd>=0 && pos<length;) {
		const size_t start=pos;
		while (pos<length && path[pos]!='/') ++pos;
		const size_t n=pos-start;
		char part[NAME_MAX+1];
		int next=-1;
		if (n<=NAME_MAX) {
			memcpy(part,path+start,n);
			part[n]=0;
			if (component(part)) next=openat(fd,part,flags);
		}
		close(fd);
		fd=next;
		++pos;
	}
	return fd;
}

inline bool same(const struct stat& a,const struct stat& b)
{
	return a.st_dev==b.st_dev && a.st_ino==b.st_ino;
}

inline bool matches(const struct stat& a,const struct stat& b)
{
	return same(a,b) && S_ISREG(b.st_mode) && b.st_nlink==1 && a.st_size==b.st_size
		&& a.st_mtim.tv_sec==b.st_mtim.tv_sec && a.st_mtim.tv_nsec==b.st_mtim.tv_nsec
		&& a.st_ctim.tv_sec==b.st_ctim.tv_sec && a.st_ctim.tv_nsec==b.st_ctim.tv_nsec;
}

struct Member {
	const char* name;
	const char* leaf;
	int parent;
	struct stat source;
	uint32_t offset,crc;
};

inline void word(uint8_t* b,uint16_t v)
{
	b[0]=uint8_t(v);
	b[1]=uint8_t(v>>8);
}

inline void dword(uint8_t* b,uint32_t v)
{
	word(b,uint16_t(v));
	word(b+2,uint16_t(v>>16));
}

inline bool emit(int fd,const void* data,size_t n)
{
	return write(fd,data,n)==ssize_t(n);
}

inline bool header(int out,const Member& item,bool central,uint32_t& pos)
{
	uint8_t buf[46]{};
	dword(buf,central?0x02014b50:0x04034b50);
	if (central) {
		word(buf+4,20);
		dword(buf+42,item.offset);
	}
	uint8_t* fields=buf+(central?6:4);
	const size_t length=strlen(item.name);
	word(fields,20);
	word(fields+8,33);
	dword(fields+10,item.crc);
	dword(fields+14,uint32_t(item.source.st_size));
	dword(fields+18,uint32_t(item.source.st_size));
	word(fields+22,uint16_t(length));
	const size_t bytes=central?46:30;
	pos+=uint32_t(bytes+length);
	return emit(out,buf,bytes) && emit(out,item.name,length);
}

inline bool append(int out,Member& item,uint32_t& pos,const uint32_t* table)
{
	File input(openat(item.parent,item.leaf,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK));
	struct stat st{};
	item.offset=pos;
	if (input.fd<0 || fstat(input.fd,&st) || !matches(item.source,st)
		|| !header(out,item,false,pos)) return false;
	uint8_t buf[16384];
	uint32_t crc=0xffffffffu;
	for (uint32_t left=uint32_t(st.st_size);left;) {
		const uint32_t n=left>sizeof(buf)?sizeof(buf):left;
		if (read(input.fd,buf,n)!=ssize_t(n) || !emit(out,buf,n)) return false;
		for (uint32_t i=0;i<n;++i) crc=table[(crc^buf[i])&255]^(crc>>8);
		left-=n;
		pos+=n;
	}
	if (read(input.fd,buf,1)!=0 || fstat(input.fd,&st) || !matches(item.source,st)
		|| !input.finish()) return false;
	item.crc=~crc;
	dword(buf,item.crc);
	return pwrite(out,buf,4,item.offset+14)==4;
}

inline bool archive(int out,Member* files,unsigned count)
{
	uint32_t table[256];
	for (unsigned i=0;i<256;++i) {
		uint32_t c=i;
		for (unsigned bit=0;bit<8;++bit) c=(c>>1)^((c&1)?0xedb88320u:0);
		table[i]=c;
	}
	uint32_t pos=0;
	for (unsigned i=0;i<count;++i)
		if (!append(out,files[i],pos,table)) return false;
	const uint32_t start=pos;
	for (unsigned i=0;i<count;++i) {
		const auto& item=files[i];
		struct stat st{};
		if (fstatat(item.parent,item.leaf,&st,AT_SYMLINK_NOFOLLOW) || !matches(item.source,st)
			|| !header(out,item,true,pos)) return false;
	}
	uint8_t end[22]{};
	dword(end,0x06054b50);
	word(end+8,uint16_t(count));
	word(end+10,uint16_t(count));
	dword(end+12,pos-start);
	dword(end+16,start);
	struct stat st{};
	return emit(out,end,sizeof(end)) && fsync(out)==0 && fstat(out,&st)==0
		&& st.st_nlink==1 && st.st_size==off_t(pos+sizeof(end));
}

} // namespace detail

inline int save(const char* root,const char* dest)
{
	using namespace detail;
	static constexpr const char* names[]={
		"SUMMARY.txt","BUILD.txt","RESULTS.tsv",
		"RENKU-N150-EARLY.txt","RENKU-N150-RUN002.txt","RENKU-N150-ROUTE.txt",
		"activate.log","restore.log","returnview.log","keepactive.log","keepback.log",
		"metrics.txt","protocol.txt","kernel.log","before.log","desktop.log","after.log",
		"view.log","cpu.log","server.log","rcs.log","vcs.log","resume.log","return.log",
		"loader.log","compute.log","draw.log","texture.log","triangle.log","blend.log","depth.log","present.log","av.log","av24.log","av30.log","av60.log","reference.log","video.log","mixed.log","mixed-kernel.log","finish.log","final.log",
		"main.log","mainback.log","ten.log","tenback.log","mainclip.log","tenclip.log","hcp-kernel.log",
		"vpzero.log","vpzeroback.log","vptwo.log","vptwoback.log","vpclip.log","deepclip.log",
		"vldready.log","vld-start.log","vld60.log","vldback.log","vld-kernel.log",
		"video/SUMMARY.txt","video/player.log","video/window.log","video/h264-ip.log",
		"video/hevc-main.log","video/hevc-main10.log","video/vp9-8.log","video/vp9-10.log",
		"video/av1-8.log","video/av1-10.log"
	};
	if (!root || !dest || *dest!='/' || dest[1]=='/' || strlen(dest)>=PATH_MAX) return 1;
	const char* leaf=strrchr(dest,'/')+1;
	if (!component(leaf)) return 1;
	File source(directory(root,strlen(root)));
	File target(directory(dest,leaf==dest+1?1:size_t(leaf-dest-1)));
	if (source.fd<0 || target.fd<0) return 1;
	File video(openat(source.fd,"video",O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW));
	if (video.fd<0 && errno!=ENOENT) return 1;
	struct stat parent{};
	if (fstat(target.fd,&parent)) return 1;

	// Bound both RAM-disk use and ZIP32 offsets before creating output.
	Member files[sizeof(names)/sizeof(names[0])]{};
	unsigned count=0;
	uint64_t total=0;
	for (unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i) {
		Member& item=files[count];
		item.name=names[i];
		const char* slash=strchr(item.name,'/');
		item.parent=slash?video.fd:source.fd;
		item.leaf=slash?slash+1:item.name;
		if (item.parent<0) continue;
		if (!strcmp(leaf,item.leaf)) {
			struct stat dir{};
			if (fstat(item.parent,&dir) || same(parent,dir)) return 1;
		}
		if (fstatat(item.parent,item.leaf,&item.source,AT_SYMLINK_NOFOLLOW)) {
			if (i>=2 && errno==ENOENT) continue;
			return 1;
		}
		const auto& st=item.source;
		if (!S_ISREG(st.st_mode) || st.st_nlink!=1 || st.st_size<0 || st.st_size>32*1024*1024)
			return 1;
		total+=uint64_t(st.st_size);
		if (total>128*1024*1024) return 1;
		++count;
	}
	File output(openat(target.fd,leaf,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600));
	if (output.fd<0) return 1;
	struct stat made{},current{};
	const bool created=fstat(output.fd,&made)==0 && S_ISREG(made.st_mode);
	const bool ok=created && archive(output.fd,files,count);
	const bool closed=output.finish();
	if (!created || fstatat(target.fd,leaf,&current,AT_SYMLINK_NOFOLLOW) || !same(made,current))
		return 1;
	if (ok && closed) return 0;
	unlinkat(target.fd,leaf,0);
	return 1;
}
}
