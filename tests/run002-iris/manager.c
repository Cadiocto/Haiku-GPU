// SPDX-License-Identifier: MIT
// Execute the staged cache function. Every fd has the same devfs st_rdev.
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>

enum { INTEL_PLATFORM_CHV=1 };
struct intel_device_info { int ver,platform; };
struct iris_bufmgr { int fd; bool bo_reuse; };
static struct iris_bufmgr* head;
static struct iris_bufmgr objects[3];
static bool locked;
static unsigned count;
static int global_bufmgr_list_mutex;
static int description[7],version,platform;
static int fake_stat(int fd,struct stat* st) { st->st_rdev=0; return fd<0 ? -1:0; }
#define fstat fake_stat
static void simple_mtx_lock(int* lock) { assert(!locked && lock); locked=true; }
static void simple_mtx_unlock(int* lock) { assert(locked && lock); locked=false; }
#define WARN_ONCE(...) ((void)0)
#define list_for_each_entry(type, iter, list, link) for (type* iter=head;iter;iter=NULL)
#define list_addtail(link, list) ((void)0)
static int os_same_file_description(int a,int b) {
	if (!description[a] || !description[b]) return -1;
	return description[a]!=description[b];
}
static struct iris_bufmgr* iris_bufmgr_ref(struct iris_bufmgr* b) { return b; }
static bool intel_get_device_info_from_fd(int fd,struct intel_device_info* d,int min,int max) {
	assert(fd>=0 && min==8 && max==-1);
	d->platform=platform;
	d->ver=version;
	return description[fd]!=0;
}
static struct iris_bufmgr* iris_bufmgr_create(struct intel_device_info* d,int fd,bool reuse) {
	assert(locked && d->ver==12 && count<3);
	objects[count]=(struct iris_bufmgr){fd,reuse};
	return &objects[count++];
}
#include "manager.inc"
int main(void)
{
	description[1]=description[2]=88;
	description[3]=89;
	version=12;
	head=iris_bufmgr_get_for_fd(1,true);
	assert(head && !locked && count==1);
	assert(iris_bufmgr_get_for_fd(2,true)==head && !locked && count==1);
	assert(iris_bufmgr_get_for_fd(3,true)!=head && !locked && count==2);
	assert(!iris_bufmgr_get_for_fd(4,true) && !locked);
	version=7;
	assert(!iris_bufmgr_get_for_fd(3,true) && !locked);
	version=8;
	assert(!iris_bufmgr_get_for_fd(3,true) && !locked);
	version=12;
	platform=INTEL_PLATFORM_CHV;
	assert(!iris_bufmgr_get_for_fd(3,true) && !locked);
	platform=0;
	assert(iris_bufmgr_get_for_fd(3,true)!=head && !locked && count==3);
	puts("PASS Iris bufmgr repeated opens, duplicates, unknown IDs, 4 unlock paths, GPU=NOT_RUN");
}
