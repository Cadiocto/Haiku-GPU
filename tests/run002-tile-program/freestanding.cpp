// SPDX-License-Identifier: MIT
#include "Gen12TileProgram.h"
using namespace n150_tiles;
using CopyIn=bool (*)(void*,uint64_t,unsigned);
bool stageFrame(Gen12TileProgram& p,const DecodeTicket& ticket,const renku_vld_request& q,
	uint8_t* data,unsigned capacity,CopyIn copy)
{
	return copy && p.stage(ticket,q,data,capacity,copy);
}
bool finishFrame(Gen12TileProgram& p,const DecodeTicket& ticket,bool idle,bool ok,
	unsigned tile,const Av1Table* a,const Vp9Table* v)
{
	return p.retire(ticket,idle,ok,tile,a,v);
}
