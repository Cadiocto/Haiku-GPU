// SPDX-License-Identifier: MIT
// Cooperative local port fixture. Sender identity comes from the queue,
// independently of the payload.
#pragma once
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <cassert>
#include <cstdint>
#include <cstdlib>
using int32=int32_t;
using port_id=int;
using team_id=int;
enum { B_RELATIVE_TIMEOUT=8,B_APP_IMAGE=1 };
struct port_info { port_id port; team_id team; char name[32]; int capacity,queue_count; };
struct port_message_info { size_t size; uid_t sender; team_id sender_team; };
struct fs_info { dev_t dev; char fsh_name[32]; };
struct image_info { dev_t device; ino_t node; void* text; int text_size,type; };
namespace porttest {
inline int self=11;
inline int64_t tick=0;
inline int invalid=0;
struct Channel {
	port_info port{};
	port_message_info message{};
	int code=0;
	uint8_t data[64]{};
};
inline Channel ports[8];
inline bool live(int id) { return id>0 && id<8 && ports[id].port.team>0; }
}
inline int testPid() { return porttest::self; }
inline int testStat(const char* path,struct stat* s) {
	s->st_dev=6;
	s->st_ino=strstr(path,"app_server") ? 21:11;
	s->st_mode=(porttest::invalid==2 ? S_IFLNK:S_IFREG)|0555;
	if (porttest::invalid==3) s->st_mode|=0020;
	s->st_uid=porttest::invalid==4 ? 1:0;
	return 0;
}
#define getpid testPid
#define lstat testStat
inline int fs_stat_dev(dev_t d,fs_info* f) {
	f->dev=d;
	strcpy(f->fsh_name,porttest::invalid==1 ? "bfs":"packagefs");
	return 0;
}
inline int get_next_image_info(team_id team,int32* i,image_info* img) {
	if ((*i)++) return -1;
	img->device=porttest::invalid==5 ? 7:6;
	img->node=team+(porttest::invalid==6 ? 1:0);
	img->type=porttest::invalid==7 ? 2:B_APP_IMAGE;
	img->text=img;
	img->text_size=4;
	return 0;
}
inline int find_port(const char* name) {
	for (auto& c:porttest::ports) if (c.port.team && !strcmp(name,c.port.name)) return c.port.port;
	return -1;
}
inline int create_port(int count,const char* name) {
	for (int i=1;i<8;++i) if (!porttest::live(i)) {
		auto& c=porttest::ports[i];
		c.port={i,getpid(),{},count,0};
		strcpy(c.port.name,name);
		return i;
	}
	return -1;
}
inline int delete_port(int id) { porttest::ports[id]={}; return 0; }
inline int get_port_info(int id,port_info* p) {
	if (!porttest::live(id)) return -1;
	*p=porttest::ports[id].port;
	return 0;
}
inline int port_count(int id) { return porttest::live(id) ? porttest::ports[id].port.queue_count:-1; }
inline int get_port_message_info_etc(int id,port_message_info* p,int,int64_t) {
	if (port_count(id)!=1) return -1;
	*p=porttest::ports[id].message;
	return 0;
}
inline int write_port_etc(int id,int code,const void* bytes,size_t size,int,int64_t) {
	if (port_count(id)!=0 || size>64) return -1;
	auto& c=porttest::ports[id];
	c.message={size,geteuid(),getpid()};
	c.port.queue_count=1;
	c.code=code;
	memcpy(c.data,bytes,size);
	return 0;
}
inline ssize_t read_port_etc(int id,int* code,void* data,size_t n,int,int64_t) {
	if (port_count(id)!=1) return -1;
	auto& c=porttest::ports[id];
	c.port.queue_count=0;
	*code=c.code;
	if (n>c.message.size) n=c.message.size;
	memcpy(data,c.data,n);
	return n;
}
