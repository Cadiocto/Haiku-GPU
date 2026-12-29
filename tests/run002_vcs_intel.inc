// SPDX-License-Identifier: MIT
// Field-by-field construction using the pinned Intel Gen12 MFX definitions.
#include "mhw_vdbox_mfx_hwcmd_g12_X.h"
static void checkAddressPackets(const renku_vld_part* parts,unsigned count,
	const AvcLayout& l,const uint32_t* words,bool inter=false)
{
	using HW=mhw_vdbox_mfx_g12_X;
	using L=AvcLayout;
	const auto* pic=reinterpret_cast<const uint8_t*>(parts[0].address);
	unsigned w=16*(1+pic[612]+256*pic[613]),h=16*(1+pic[614]+256*pic[615]);
	assert(w==l.width && h==l.height);
	bool deblock=false;
	for (unsigned i=0;i<count;++i)
		deblock|=reinterpret_cast<const uint8_t*>(parts[2+2*i].address)[22]!=1;
	HW::MFX_PIPE_MODE_SELECT_CMD mode;
	mode.DW1.StandardSelect=mode.STANDARD_SELECT_AVC;
	mode.DW1.PreDeblockingOutputEnablePredeblockoutenable=!deblock;
	mode.DW1.PostDeblockingOutputEnablePostdeblockoutenable=deblock;
	mode.DW1.DecoderShortFormatMode=1;
	assert(!memcmp(&mode,words+1,sizeof(mode)));
	HW::MFX_SURFACE_STATE_CMD surface;
	surface.DW2.Width=w-1;
	surface.DW2.Height=h-1;
	surface.DW3.TileWalk=surface.TILE_WALK_YMAJOR;
	surface.DW3.TiledSurface=1;
	surface.DW3.SurfacePitch=((w+127)/128)*128-1;
	surface.DW3.InterleaveChroma=1;
	surface.DW3.SurfaceFormat=surface.SURFACE_FORMAT_PLANAR_4208;
	surface.DW4.YOffsetForUCb=((h+31)/32)*32;
	surface.DW5.YOffsetForVCr=surface.DW4.YOffsetForUCb;
	assert(!memcmp(&surface,words+7,sizeof(surface)));
	HW::MFX_PIPE_BUF_ADDR_STATE_CMD pipe;
	if (deblock) {
		pipe.DW4.PostDeblockingDestinationAddress=l.bo[L::Output].va>>6;
		pipe.DW6.MemoryObjectControlState=6;
	} else {
		pipe.DW1.PreDeblockingDestinationAddress=l.bo[L::Output].va>>6;
		pipe.DW3.MemoryObjectControlState=6;
	}
	pipe.DW13.IntraRowStoreScratchBufferBaseAddress=l.bo[L::Intra].va>>6;
	pipe.DW16.DeblockingFilterRowStoreScratchBaseAddress=l.bo[L::Deblock].va>>6;
	pipe.DW15.MemoryObjectControlState=6;
	pipe.DW18.MemoryObjectControlState=6;
	pipe.DW51.MemoryObjectControlState=6;
	for (auto& ref:pipe.Refpicbaseaddr) ref.DW0_1.Value[0]=l.bo[L::Output].va;
	if (inter) pipe.Refpicbaseaddr[0].DW0_1.Value[0]=l.referenceVa;
	const auto* p=words+7+surface.dwSize;
	assert(!memcmp(&pipe,p,sizeof(pipe)));
	p+=pipe.dwSize;
	HW::MFX_IND_OBJ_BASE_ADDR_STATE_CMD indirect;
	indirect.DW1.MfxIndirectBitstreamObjectBaseAddressDecoderAndStitchModes=l.bo[L::Nal].va>>12;
	indirect.DW3.MemoryObjectControlState=6;
	unsigned size=0;
	for (unsigned i=0;i<count;++i) size+=parts[3+i*2].bytes;
	indirect.DW4.MfxIndirectBitstreamObjectAccessUpperBoundDecoderAndStitchModes=
		(l.bo[L::Nal].va>>12)+(size+4095)/4096;
	assert(!memcmp(&indirect,p,sizeof(indirect)));
	p+=indirect.dwSize;
	HW::MFX_BSP_BUF_BASE_ADDR_STATE_CMD bsp;
	bsp.DW1.BsdMpcRowStoreScratchBufferBaseAddressReadWrite=l.bo[L::Bsd].va>>6;
	bsp.DW3.MemoryObjectControlState=6;
	bsp.DW4.MprRowStoreScratchBufferBaseAddressReadWriteDecoderOnly=l.bo[L::Mpr].va>>6;
	bsp.DW6.MemoryObjectControlState=6;
	assert(!memcmp(&bsp,p,sizeof(bsp)));
	p+=bsp.dwSize;
	HW::MFD_AVC_PICID_STATE_CMD id;
	id.DW1.PictureidRemappingDisable=1;
	assert(!memcmp(&id,p,sizeof(id)));
	p+=id.dwSize+HW::MFX_AVC_IMG_STATE_CMD::dwSize+4*HW::MFX_QM_STATE_CMD::dwSize;
	HW::MFX_AVC_DIRECTMODE_STATE_CMD mv;
	for (auto& ref:mv.DirectMvBufferBaseAddress) ref.DW0_1.Value[0]=l.bo[L::DummyMv].va;
	mv.DW33.MemoryObjectControlState=6;
	mv.DirectMvBufferBaseAddressForWrite[0].DW0_1.Value[0]=l.bo[L::Mv].va;
	mv.DW36.MemoryObjectControlState=6;
	if (inter) {
		mv.DirectMvBufferBaseAddress[0].DW0_1.Value[0]=l.referenceMvVa;
		memcpy(&mv.PocList[0],pic+48,8);
	}
	memcpy(&mv.PocList[32],pic+12,8);
	assert(!memcmp(&mv,p,sizeof(mv)));
	assert(p+mv.dwSize==words+AvcBatch::slices);
}
