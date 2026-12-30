// SPDX-License-Identifier: MIT
// One serialized Gen12LP picture. Each AVP tile gets its own complete
// single-pipe state as in Mesa ANV anv_av1_decode_video_tile. Only the
// last tile issues the implicit flush and ordered 64-bit completion write.
#pragma once
#include "Gen12Av1Wa.h"

namespace n150_tiles {
struct Gen12TileJob {
	using R=Gen12TileResources;
	struct History {
		DecodeTicket ticket{};
		uint8_t hints[7]{};
		bool inter=false;
	};
	struct Projection {
		uint32_t words[15]{};
		bool configure(const Gen12TilePicture& picture,const DecodeTicket& t,
			const History (&past)[R::slots])
		{
			if (picture.pictureWords!=51 || (picture.refs && picture.refs!=7)) return false;
			memset(words,0,sizeof(words));
			words[0]=0x7192000d;
			if (!picture.refs) return true;
			const auto* pic=picture.picture;
			const bool enabled=pic[6]&(1<<7);
			if (enabled && !(pic[2]&(1<<9))) return false;
			const History* refs[7]{};
			for (unsigned i=0;i<7;++i) {
				const auto& ref=picture.ref[i];
				const DecodeTicket key{t.owner,t.context,t.epoch,ref.sequence,ref.target};
				if (!ref.sequence || ref.sequence>=t.sequence || ref.target==t.target) return false;
				for (const auto& saved:past) if (saved.ticket.same(key)) refs[i]=&saved;
				if (!refs[i]) return false;
				for (unsigned k=0;k<7;++k)
					words[1+2*i+k/4]|=uint32_t(refs[i]->hints[k])<<(8*(k%4));
			}
			if (!enabled) return true;
			// A maximum of three motion field candidates. LAST occupies
			// its own slot unless its ALTREF was the current GOLDEN.
			unsigned mask=0,budget=2;
			if (refs[0]->inter && refs[0]->hints[6]!=picture.ref[3].hint) mask=1;
			for (unsigned i=4;i<7 && budget;++i) {
				if (refs[i]->inter && (pic[6]&(1u<<(9+i)))) {
					mask|=1u<<i;
					--budget;
				}
			}
			if (budget && refs[1]->inter) mask|=2;
			words[2]|=mask<<24;
			return true;
		}
	};
	static constexpr unsigned endWords=11;
	static constexpr unsigned av1State=4+4+3+8+9*5+188+6+51+15+8*4+15+9;
	static_assert((av1State*maxTiles+endWords+Gen12Av1Wa::words)*4<=R::batchBytes);
	static unsigned image(const Gen12TilePackets& p,const R& resources,const Projection& projection,
		uint64_t serial,bool disablePrefetch,uint32_t* batch,unsigned capacity,bool verify)
	{
		const auto& pic=p.state;
		const auto& filter=p.tiles.filter;
		const bool av1=pic.pictureWords==51;
		const unsigned tiles=av1 ? p.tiles.used/9:1;
		if (!serial || !batch || uintptr_t(batch)%4 || capacity>R::batchBytes/4
			|| p.modeWords!=(av1 ? 8u:9u) || p.surfaces!=(pic.refs ? (av1 ? 9u:4u):1u)
			|| p.indirectWords!=(av1 ? 6u:29u) || resources.words!=(av1 ? 188u:121u)
			|| (av1 ? (!tiles || tiles>maxTiles || p.tiles.used!=tiles*9 || disablePrefetch
				|| (pic.segmentCount!=1 && pic.segmentCount!=8) || filter.used!=15
				// Single-pipe AV1, no picture error report (DW1 bit 3),
				// no report ID (DW3). mode[0] is the preceding MFX_WAIT.
				|| p.mode[1]!=0x71800004 || p.mode[2]!=(2u<<5) || p.mode[4]
				|| projection.words[0]!=0x7192000d || !Gen12Av1Wa::valid(resources))
				: (pic.pictureWords!=12 || p.tiles.used!=3 || pic.segmentCount
					|| (filter.used!=8 && filter.used!=64)))) return 0;
		const unsigned common=p.modeWords+5*p.surfaces+resources.words+p.indirectWords
			+pic.pictureWords+filter.used;
		const unsigned size=(av1 ? (11+common+15+pic.segmentCount*4+9)*tiles+Gen12Av1Wa::words
			: 10+common+3)+endWords;
		if (size>capacity) return 0;
		unsigned cursor=0;
		bool same=true;
		const auto put=[&](uint32_t value) {
			if (cursor>=size) { same=false; return; }
			if (verify) same&=static_cast<const volatile uint32_t*>(batch)[cursor]==value;
			else batch[cursor]=value;
			++cursor;
		};
		const auto block=[&](const uint32_t* v,unsigned n) {
			for (unsigned j=0;j<n;++j) put(v[j]);
		};
		// A batch contains a complete frame. Its CONTEXT can have been
		// powered down since any earlier LOAD. Do not elide the prologue
		// on inter pictures or infer initialization from a prior receipt.
		if (av1) Gen12Av1Wa::emit(resources,put);
		for (unsigned i=0;i<tiles;++i) {
			if (av1) {
				for (unsigned n=0;n<2;++n) { put(0x0e800000); put(0x03000100); }
				put(0x13000082); put(0); put(0); put(0);
				put(0x718a0001);
			} else {
				put(0x13000083); put(0); put(0); put(0); put(0);
				put(0x0e800000); put(0x03000100);
				put(0x738a0001);
			}
			put(1); put(0);
			for (unsigned n=0;n<p.modeWords;++n)
				put(p.mode[n]|((disablePrefetch && n==2) ? 1u<<18:0));
			for (unsigned n=0;n<p.surfaces;++n) block(p.surface[n],5);
			block(resources.pipe,resources.words);
			block(p.indirect,p.indirectWords);
			if (av1) {
				block(pic.picture,51);
				block(projection.words,15);
				for (unsigned j=0;j<pic.segmentCount;++j) block(pic.segments[j],4);
				block(filter.words,15);
				block(p.tiles.words+9*i,9);
			} else {
				block(filter.words,filter.used);
				block(pic.picture,12);
				block(p.tiles.words,3);
			}
		}
		put(av1 ? 0x718a0001:0x738a0001); put(0); put(4);
		put(0x77800000); put(av1 ? 0x100030:0x10011);
		put(0x13004083); put(R::stampVa); put(0);
		put(uint32_t(serial)); put(uint32_t(serial>>32)); put(0x05000000);
		if (!same || cursor!=size) return 0;
		// The entire remainder is mapped read-only, including all prefetch
		// and alignment padding. Never tolerate a second command stream.
		for (;cursor<capacity;++cursor) {
			if (verify) {
				if (static_cast<const volatile uint32_t*>(batch)[cursor]) return 0;
			} else batch[cursor]=0;
		}
		return size;
	}
};
}
