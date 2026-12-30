// SPDX-License-Identifier: MIT
// Gen12 single-pipe VLD buffer sizes and PIPE_BUF_ADDR_STATE. No internal
// row-store cache, MMC, film grain, auxiliary surface or shared VA mapping.
#pragma once
#include "Gen12TileProgram.h"
#include "RenderAvcBatch.h"

namespace n150_tiles {
struct Gen12TileResources {
	using L=n150_media::AvcLayout;
	using Pool=n150_media::AvcMemory;
	static constexpr unsigned page=4096,slots=9,none=UINT32_MAX,maxSpans=64;
	static constexpr unsigned batchVa=0x201000,stampVa=0x240000,batchBytes=48*page;
	static_assert(batchVa+batchBytes+page<=stampVa && stampVa+page<Gen12TilePackets::base);
	struct Span { unsigned va,id,offset,bytes; bool write; };
	Span spans[maxSpans]{};
	uint32_t pipe[188]{};
	unsigned count=0,words=0,tables=0,slot=0,entropy=0,segments=0;
	uint64_t root=0;
	unsigned batchOffset=0,updateTile=Av1Cdf::noUpdate;
	static unsigned round(unsigned n) { return (n+4095)&~4095u; }

	// The owner resolves the reference identities to resident slots. The
	// physical output pool holds 8 outstanding references and one writer.
	// VP9 alternates its two temporal MV buffers, independently of target
	// order. AV1 retains one MV image per reference and per destination.
	bool layout(const Pool& pool,unsigned tree,unsigned destination,const unsigned (&refs)[7],
		const Gen12TilePackets& p,bool av1,bool ten,unsigned width,unsigned height,uint64_t serial)
	{
		count=words=batchOffset=0;
		updateTile=Av1Cdf::noUpdate;
		const auto& pt=pool.object[L::Tables];
		if (!serial || tree>=3 || destination>=slots || !width || !height || width>3840 || height>2160
			|| pt.writable || pt.bytes%(3*page) || pool.pat>3
			|| p.state.pictureWords!=(av1 ? 51u:12u)
			|| (p.state.refs && p.state.refs!=(av1 ? 7u:3u))
			|| p.pitch!=((width*(ten ? 2:1)+127)&~127u) || p.uvRows!=((height+63)&~63u)
			|| p.surfaceBytes!=p.pitch*p.uvRows*3/2 || !p.packed || p.packed>L::maxNal
			|| p.mapped!=p.allocation(p.packed) || p.indirect[1]!=p.base
			|| p.indirect[3]!=6 || p.indirect[4]!=p.base+p.mapped-page) return false;
		slot=destination;
		tables=pt.bytes/(3*page);
		if (tables<9 || tables>130) return false;
		root=pt.iova+tree*(pt.bytes/3);
		const bool big=av1 && (p.state.picture[2]&(1<<7));
		const unsigned sb=big ? 128:64;
		const unsigned x=(width+sb-1)/sb,y=(height+sb-1)/sb;
		const unsigned mv=round(x*y*64*(av1 ? (big ? 16:4):9));
		const unsigned seg=round(x*y*64*(av1 ? (big ? 8:2):1));
		const unsigned image=round(p.surfaceBytes);
		const unsigned curMv=av1 ? slot:unsigned(serial&1);
		if (image>pool.object[L::Output].bytes/slots || mv>pool.object[L::Mv].bytes/(av1 ? slots:2))
			return false;
		const auto bitstream=add(pool,L::Nal,0,p.mapped,false);
		const auto decoded=add(pool,L::Output,image*slot,image,true);
		const auto current=add(pool,L::Mv,mv*curMv,mv,true);
		const auto dummy=add(pool,L::DummyMv,0,image,false);
		const auto zeroMv=add(pool,L::DummyMv,image,mv,false);
		if (bitstream!=p.base || !decoded || !current || !dummy || !zeroMv) return false;

		memset(pipe,0,sizeof(pipe));
		pipe[0]=av1 ? 0x718200ba:0x73820077;
		address(av1 ? 18:1,decoded);
		address(av1 ? 56:31,current);
		pipe[av1 ? 17:53]=pipe[av1 ? 55:82]=6;
		for (unsigned i=0;i<8;++i) {
			uint32_t surface=dummy,temporal=zeroMv;
			const unsigned k=av1 ? i-1:i;
			if (k<p.state.refs) {
				if (refs[k]>=slots || refs[k]==slot) return false;
				surface=add(pool,L::Output,image*refs[k],image,false);
				if (av1) temporal=add(pool,L::Mv,mv*refs[k],mv,false);
			}
			if (!av1 && !i && (p.state.picture[2]&(1<<10)))
				temporal=add(pool,L::Mv,mv*(curMv^1),mv,false);
			if (!surface || !temporal) return false;
			pipe[(av1 ? 1:37)+2*i]=surface;
			pipe[(av1 ? 39:66)+2*i]=temporal;
		}

		// Read-only dummy input, initialization and all writable scratch
		// are disjoint, even on a key frame with no active references.
		unsigned tail=slots*image;
		const auto scratch=[&](unsigned dw,unsigned n) {
			const auto va=add(pool,L::Output,tail,round(n),true);
			if (!va) return false;
			tail+=round(n);
			address(dw,va);
			return true;
		};
		entropy=count;
		if (av1) {
			if (!p.tiles.used || p.tiles.used%9 || p.tiles.used>maxTiles*9) return false;
			// Gen12 programs the backward-adaptation address only if a
			// single tile can update the context. No destination mapping
			// or write permission is needed for a disabled update.
			for (unsigned k=0;k<p.tiles.used;k+=9) {
				const auto flags=p.tiles.words[k+4];
				if (flags>>31) continue;
				if ((flags&(1u<<30)) || updateTile!=Av1Cdf::noUpdate) return false;
				updateTile=k/9;
			}
			// Wa_1508208842, five disjoint allocations preceding entropy.
			// Keep the immutable CDF and padded bitstream off the writable
			// output pages, including when there are seven resident refs.
			const auto init=image+mv+round(sizeof(Av1Table))+seg;
			if (!add(pool,L::DummyMv,init,round(sizeof(Av1Table)),false)
				|| !add(pool,L::DummyMv,init+round(sizeof(Av1Table)),2*page,false))
				return false;
			const auto extra=[&](unsigned n) {
				if (!add(pool,L::Output,tail,n,true)) return false;
				tail+=n;
				return true;
			};
			if (!extra(2*page) || !extra(page) || !extra(round(sizeof(Av1Table)))) return false;
			entropy=count;
			const auto cdf=add(pool,L::DummyMv,image+mv,round(sizeof(Av1Table)),false);
			if (!cdf || (updateTile!=Av1Cdf::noUpdate && !scratch(30,sizeof(Av1Table)))) return false;
			address(27,cdf);
			const auto zeros=add(pool,L::DummyMv,image+mv+round(sizeof(Av1Table)),seg,false);
			segments=count;
			if (!zeros || !scratch(36,seg)) return false;
			address(33,zeros);
			const unsigned cols=1+((p.tiles.words[5]>>12)&1023);
			const unsigned tiles=p.tiles.used/9;
			if (tiles>maxTiles || cols>tiles || tiles%cols) return false;
			// GetAv1BufferSize, Intel Gen12 24.4.4. Use frame width as
			// the row-store upper bound even for non-uniform tiles.
			const unsigned scale=big ? 2:1,depth=ten ? 2:1;
			const unsigned luma=big ? (ten ? 21:17):(ten ? 11:9);
			const unsigned chroma=big ? (ten ? 5:4):3;
			const unsigned edge=(ten ? 10:8)*scale;
			const unsigned c=(big ? (ten ? 5:4):(ten ? 3:2));
			const unsigned super=(ten ? 29:22)*scale;
			const unsigned lrY=big ? (ten ? 22:17):(ten ? 11:9);
			const unsigned lrUV=big ? (ten ? 12:9):(ten ? 6:5);
			// The pinned driver adds MOS_PAGE_SIZE before converting
			// cache lines into bytes. Keep its conservative over-allocation.
			constexpr unsigned pad=4096;
			const unsigned rows[]={
				2*scale*x,2*scale*x,2*scale*depth*x,2*scale*depth*x,4*scale*x,4*scale*x,
				y+1+pad,cols*7,cols*5,cols*5,
				luma*x,chroma*x,chroma*x,luma*x,chroma*x,chroma*x,
				edge*y,c*y,c*y,edge*x+depth,edge*x+depth,edge*y+depth+pad,
				cols,y+1+pad,tiles,
				super*(y+1)+pad,edge*(y+1)+pad,edge*(y+1)+pad,
				lrY*y+2+pad,lrUV*y+1+pad,lrUV*y+1+pad};
			static_assert(sizeof(rows)/sizeof(rows[0])==31);
			for (unsigned i=0;i<31;++i) {
				const unsigned dw=i<20 ? 62+3*i:i==20 ? 128:137+3*(i-21);
				if (!scratch(dw,rows[i]*64)) return false;
			}
			if (!scratch(176,64) || !scratch(179,64)) return false;
		} else {
			if (!scratch(83,sizeof(Vp9Table))) return false;
			segments=count;
			// VP9 segmentation has stream lifetime. Use a fixed region,
			// independent of frame order, tile grid or reference changes.
			if (!scratch(86,seg)) return false;
			const unsigned factor=ten ? 2:1;
			const unsigned blocks[]={x*18*factor,x*18*factor,y*17*factor,x*5,x*5,y*5,x,x};
			for (unsigned i=0;i<8;++i) if (!scratch(i<6 ? 4+3*i:89+3*(i-6),blocks[i]*64))
				return false;
		}
		words=av1 ? 188:121;
		return true;
	}

	// The existing AVC batch allocation is too small to hold 127 AVP
	// prologues. Carve a disjoint, device-read-only tail from the sealed
	// HCP dummy BO. The status stamp has a separate, writable page.
	bool job(const Pool& pool)
	{
		const auto& b=pool.object[L::DummyMv];
		const auto& s=pool.object[L::Stamp];
		if (!words || !count || b.bytes<=batchBytes || b.bytes%page || b.writable
			|| !s.writable || s.bytes!=page || !n150_copy::validDmaPage(s.iova)) return false;
		const unsigned offset=b.bytes-batchBytes;
		for (unsigned i=0;i<count;++i)
			if (spans[i].id==L::Stamp || (spans[i].id==L::DummyMv
				&& spans[i].offset+spans[i].bytes>offset)) return false;
		batchOffset=offset;
		return true;
	}

	// All private mappings are page-aligned. Each unoccupied leaf and
	// upper-level alias resolves to a read-only scratch cascade. No BO
	// outside the borrowed prefix, GGTT address or arbitrary PTE is used.
	bool image(const Pool& pool,bool verify) const
	{
		using namespace n150_copy;
		const auto& pt=pool.object[L::Tables];
		if (!words || !count || !pt.cpu || !validDmaPage(root) || root<pt.iova || tables<9
			|| tables>130 || pt.bytes!=tables*3*page || root-pt.iova>=pt.bytes
			|| (root-pt.iova)%(tables*page) || pool.pat>3) return false;
		auto* mem=reinterpret_cast<uint64_t*>(pt.cpu+(root-pt.iova));
		const auto link=[&](unsigned n) { return (root+n*page)|3; };
		const auto scratch=leafEntry(root+6*page,pool.pat,false);
		// Traverse each upper level once. Keeping the page kind out of
		// the inner loop avoids a compiler-generated PIC jump table with
		// a loop-carried index (native build 139). Each write and each
		// independent volatile check still visits exactly tables * 512 slots.
		const auto entry=[&](unsigned i,unsigned k,uint64_t value) {
			const auto index=i*512+k;
			if (verify) return static_cast<const volatile uint64_t*>(mem)[index]==value;
			mem[index]=value;
			return true;
		};
		for (unsigned k=0;k<512;++k)
			if (!entry(0,k,link(k ? 3:1))) return false;
		for (unsigned k=0;k<512;++k)
			if (!entry(1,k,link(k ? 4:2))) return false;
		const unsigned first=batchOffset ? 1:2;
		for (unsigned k=0;k<512;++k)
			if (!entry(2,k,link(k>=first && k+6<tables ? k+6:5))) return false;
		for (unsigned i=3;i<=4;++i)
			for (unsigned k=0;k<512;++k)
				if (!entry(i,k,link(i+1))) return false;
		for (unsigned k=0;k<512;++k)
			if (!entry(5,k,scratch)) return false;
		for (unsigned k=0;k<512;++k)
			if (!entry(6,k,0)) return false;
		for (unsigned k=0;k<512;++k) {
			uint64_t v=scratch;
			if (batchOffset) {
				const auto va=0x200000+k*page;
				if (va>=batchVa && va<batchVa+batchBytes)
					v=leafEntry(pool.object[L::DummyMv].iova+batchOffset+va-batchVa,pool.pat,false);
				if (va==stampVa) v=leafEntry(pool.object[L::Stamp].iova,pool.pat,true);
			}
			if (!entry(7,k,v)) return false;
		}
		unsigned at=0;
		for (unsigned i=8;i<tables;++i) {
			for (unsigned k=0;k<512;++k) {
				uint64_t v=scratch;
				const auto va=((i-6)<<21)+k*page;
				while (at<count && va>=spans[at].va+spans[at].bytes) ++at;
				if (at<count && va>=spans[at].va) {
					const auto& m=spans[at];
					v=leafEntry(pool.object[m.id].iova+m.offset+va-m.va,pool.pat,m.write);
				}
				if (!entry(i,k,v)) return false;
			}
		}
		return true;
	}
private:
	void address(unsigned i,uint32_t va) { pipe[i]=va; pipe[i+2]=6; }
	unsigned add(const Pool& pool,unsigned id,unsigned offset,unsigned bytes,bool write)
	{
		const auto& a=pool.object[id];
		if (count>=maxSpans || !bytes || ((bytes|offset)&4095) || (write && !a.writable)
			|| bytes>a.bytes || offset>a.bytes-bytes || !n150_copy::validDmaPage(a.iova)
			|| a.iova>n150_copy::kVaLimit-a.bytes) return 0;
		for (unsigned i=0;i<count;++i) {
			const auto& m=spans[i];
			if (id!=m.id || offset>=m.offset+m.bytes || m.offset>=offset+bytes) continue;
			if (m.offset==offset && m.bytes==bytes && !write && !m.write) return m.va;
			return 0;
		}
		const auto va=count ? spans[count-1].va+spans[count-1].bytes+page:Gen12TilePackets::base;
		if (uint64_t(va)+bytes+page>(uint64_t(tables)-6)*0x200000) return 0;
		spans[count++]={va,id,offset,bytes,write};
		return va;
	}
};
}
