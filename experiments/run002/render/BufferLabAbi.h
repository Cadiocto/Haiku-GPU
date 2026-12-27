// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_BUFFER_LAB_ABI_H
#define RENKU_RUN002_BUFFER_LAB_ABI_H
#include <stdint.h>
#include <stddef.h>
#define RENKU_N150_BUFFER_LAB "/dev/misc/n150_buffer_lab"
enum : uint32_t {
	N150_LAB_VERSION=1, N150_LAB_CONTROL=0x4e150001, N150_LAB_CHUNK=4096,
	N150_LAB_MAX_BYTES=16384
};
enum : uint32_t {
	N150_LAB_QUERY=0,N150_LAB_ALLOC=1,N150_LAB_WRITE=2,N150_LAB_READ=3,N150_LAB_FREE=4
};
struct n150_buffer_lab {
	uint32_t version, op, size, offset;
	uint64_t handle;
	uint32_t capabilities,reserved;
	uint8_t bytes[N150_LAB_CHUNK];
};
static_assert(sizeof(n150_buffer_lab)==4128 && offsetof(n150_buffer_lab,handle)==16
	&& offsetof(n150_buffer_lab,capabilities)==24 && offsetof(n150_buffer_lab,bytes)==32);
// Separate fixed-layout ABI so existing version-1 command clients remain
// compatible. This maps CPU staging only, not a DRM GEM mmap or DMA buffer.
// CPU_UNMAP takes the exact successful CPU_MAP reply. It revokes the
// view while retaining the BO and its data for another mapping or FREE.
enum : uint32_t {
	N150_LAB_CPU_MAP=0x4e150002, N150_LAB_CPU_UNMAP=0x4e150003, N150_LAB_MAP_VERSION=1
};
struct n150_buffer_cpu_map {
	uint32_t version,flags;
	uint64_t handle,address;
	int32_t area;
	uint32_t length,reserved,padding;
};
static_assert(sizeof(n150_buffer_cpu_map)==40 && offsetof(n150_buffer_cpu_map,handle)==8
	&& offsetof(n150_buffer_cpu_map,address)==16 && offsetof(n150_buffer_cpu_map,area)==24
	&& offsetof(n150_buffer_cpu_map,length)==28);

// CPU-only producer/consumer handoff in one open and team. Publish the exact
// CPU_MAP reply with serial=0. On success no writer or unmap can invalidate
// the read lease until RELEASE gets that reply including its nonzero serial.
// The owner must close only after all consumers stop reading.
enum : uint32_t {
	N150_LAB_CPU_PUBLISH=0x4e150004, N150_LAB_CPU_RELEASE=0x4e150005
};
struct n150_buffer_cpu_lease {
	n150_buffer_cpu_map view;
	uint64_t serial;
};
static_assert(sizeof(n150_buffer_cpu_lease)==48 && offsetof(n150_buffer_cpu_lease,serial)==40);
// CPU-only snapshot of three vec4 vertices in an existing published BO.
// This interface never takes a user pointer as its data source. The handle
// and lease generation authorize an exact read under the per-open lock.
enum : uint32_t {
	N150_LAB_CPU_VERTEX=0x4e150006, N150_LAB_VERTEX_VERSION=1
};
struct n150_buffer_cpu_vertex {
	uint32_t version,offset;
	uint64_t handle,serial;
	uint32_t words[12];
};
static_assert(sizeof(n150_buffer_cpu_vertex)==72
	&& offsetof(n150_buffer_cpu_vertex,handle)==8
	&& offsetof(n150_buffer_cpu_vertex,serial)==16
	&& offsetof(n150_buffer_cpu_vertex,words)==24);
#endif
