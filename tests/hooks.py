#!/usr/bin/env python3
"""Compile the real fixed-mode hooks with fake OS calls on a Linux host."""
from pathlib import Path
import tempfile, subprocess, re
base=Path(__file__).resolve().parents[1]
src=(base/'src/add-ons/accelerants/intel_extreme/N150.cpp').read_text()
hooks=re.findall(r'case (B_\w+):',src)
mock=r'''
#include <cassert>
#include <cstring>
#include <cstddef>
#include <sys/types.h>
using status_t=int; using area_id=int; using sem_id=int; using uint32=unsigned;
enum {B_OK=0,B_BUSY=-1,B_ERROR=-2,B_BAD_DATA=-3,B_BAD_VALUE=-4,
 B_PATH_NAME_LENGTH=1024, B_RGB32=8, B_ACCELERANT_VERSION=1,
 INTEL_GET_DEVICE_NAME=40, O_RDWR=2,B_DEVICE_OP_CODES_END=50};
struct display_timing {unsigned h_display,v_display,pixel_clock;};
struct display_mode {unsigned virtual_width,virtual_height,space,h_display_start,v_display_start; display_timing timing;};
struct frame_buffer_config {void* frame_buffer;void* frame_buffer_dma;unsigned bytes_per_row;};
struct accelerant_device_info {unsigned version;char name[32],chipset[32];unsigned memory;};
struct area_info {void* address;size_t size;};
static unsigned stride=4800; static size_t bytes=4800*1920;
static int deleted,closed,fail;
static int compute_display_timing(int,int,int,bool,display_timing* t){*t={1200,1920,150000};return fail==1?-1:0;}
static int get_area_info(int, area_info* p){*p={&stride,bytes};return fail==3?-1:0;}
static int delete_area(int id){assert(id==7);++deleted;return 0;}
static int close(int fd){assert(fd==10);++closed;return 0;}
static int open(const char*,int){return 10;}
static int ioctl(int,int op,void* data,size_t){
 if(op==INTEL_GET_DEVICE_NAME){strcpy((char*)data,"graphics/intel_extreme_000200");return 0;}
 *(n150_mapping*)data={7,stride};return fail==2?-1:0;
}
'''
tests=r'''
int main(){
 assert(panel_count()==0);
 for(fail=1;fail<=3;fail++) assert(panel_init(4)!=0 && panel_count()==0);
 assert(deleted==1);fail=0;
 bytes--;assert(panel_init(4)!=0);bytes++;
 stride=4096;assert(panel_init(4)!=0);
 stride=5120;bytes=stride*1920;
 assert(panel_init(4)==0 && panel_count()==1 && panel_init(4)==B_BUSY);
 display_mode mode={};assert(panel_mode(&mode)==0);
 assert(mode.virtual_width==1200 && mode.virtual_height==1920);
 frame_buffer_config cfg={};assert(panel_config(&cfg)==0 && cfg.bytes_per_row==5120);
 for(int i=0;i<1000;i++)assert(panel_set(&mode)==0);
 mode.virtual_width=1024;assert(panel_set(&mode)!=0);
 panel_mode(&mode);mode.v_display_start=1;assert(panel_set(&mode)!=0);
 panel_mode(&mode);mode.timing.pixel_clock++;assert(panel_set(&mode)!=0);
 assert(panel_count()==1 && deleted==3);
 char name[1024];panel_clone_info(name);panel_uninit();assert(closed==0 && deleted==4);
 assert(panel_clone(name)==0);panel_uninit();panel_uninit();assert(closed==1 && deleted==5);
 assert(panel_config(&cfg)!=0 && panel_count()==0);
}
'''
header=(base/'headers/private/graphics/intel_extreme/N150Panel.h').read_text()
code=mock.replace('static int ioctl', header+'\nstatic int ioctl')+'\nenum {'+','.join(hooks)+'};\n'+re.sub(r'^#include .*$', '',src, flags=re.M)+tests
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'hooks.cpp';p.write_text(code)
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(p),'-o',d+'/hooks'],check=True)
 subprocess.run([d+'/hooks'],check=True)
print('PASS: fixed mode, bounds, 1000 repeats, failures, clone and cleanup (mock OS)')
