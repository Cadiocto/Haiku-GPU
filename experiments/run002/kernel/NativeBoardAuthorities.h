// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_BOARD_AUTHORITIES_H
#define RENKU_RUN002_NATIVE_BOARD_AUTHORITIES_H
#include "NativeAuthorityPath.h"
#include "NativeIrisIssuer.h"
#include "NativeMediaIssuer.h"

namespace n150_copy {
// Kernel-to-kernel binding only. The independent board owner holds the
// qualification module from before display startup through the last put.
// Do not fill it from a user log or infer a capability from PCI identity.
// The offline result is not a live lease. No park cookie is carried into
// a new boot. Fresh platform measurements and team authorization are still
// required by the issuer on the currently owned, isolated file.
struct RenderQualification {
	uint32_t pci,subsystem,revision;
	uint64_t measuredEpoch;
	RcsParkReturn stop;
	bool loaded,returned;
	const uint32_t (&pixels)[1024];
	bool valid() const {
		return pci==0x46d48086 && subsystem==0x80391e50 && revision==0
			&& loaded && returned && stop.valid(measuredEpoch)
			&& rcs_detail::matchesPicture(pixels);
	}
};

struct BoardRegistration {
	module_info info;
	uint32_t version,size;
	// Stage real evidence before start. Live may reserve private pools
	// first and seal later after the manual probes and exact BCS return.
	bool (*stageIris)(const RenderQualification&,const uint8_t (&)[65536]);
	bool (*stageMedia)(uint32_t,uint32_t,const n150_media::NativeMediaIssuer::Results&);
	status_t (*start)(uint64_t);
	NativeIrisIssuer* (*iris)(uint64_t);
	n150_media::NativeMediaIssuer* (*media)(uint64_t);
};

template<NativeIrisIssuer& Iris,n150_media::NativeMediaIssuer& Media>
class NativeBoardAuthorities {
	using Video=n150_media::NativeMediaIssuer;
	enum : uint32_t { Cold, Writing, Sealed, Lost };
	uint32_t fState=Cold;
	uint64_t fPublisher=0;
	uint8_t fProgram[65536]{};
	bool fRender=false;
	n150_media::MediaReference fBoard{};
	Video::Results fResults{};
	bool enter()
	{
		uint32_t current=Cold;
		return __atomic_compare_exchange_n(&fState,&current,Writing,false,
			__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
	}
	void leave(uint32_t state) { __atomic_store_n(&fState,state,__ATOMIC_RELEASE); }
	bool sealed(uint64_t publisher) const
	{
		return publisher && __atomic_load_n(&fState,__ATOMIC_ACQUIRE)==Sealed
			&& publisher==fPublisher;
	}
	status_t start(uint64_t publisher)
	{
		if (!publisher) return B_BAD_VALUE;
		if (!enter()) return B_BUSY;
		fPublisher=publisher;
		fBoard.publisher=publisher;
		const bool ok=(!fRender || Iris.qualify(publisher,fProgram))
			&& (!fBoard.profiles || Media.qualify(fBoard,fResults));
		if (fRender) memset(fProgram,0,sizeof(fProgram));
		leave(ok ? Sealed:Lost);
		return ok ? B_OK:B_BAD_DATA;
	}
	static status_t registrationOps(int32_t op,...)
	{
		return op==B_MODULE_INIT || op==B_MODULE_UNINIT ? B_OK:B_BAD_VALUE;
	}
public:
	NativeBoardAuthorities()=default;
	NativeBoardAuthorities(const NativeBoardAuthorities&)=delete;
	NativeBoardAuthorities& operator=(const NativeBoardAuthorities&)=delete;

	template<NativeBoardAuthorities& Bank>
	static constexpr BoardRegistration registration()
	{
		return {{RENKU_BOARD_QUALIFICATION,B_KEEP_LOADED,registrationOps},1,sizeof(BoardRegistration),
			[](const RenderQualification& r,const uint8_t (&program)[65536]) {
				if (!r.valid() || !Bank.enter()) return false;
				const bool available=!Bank.fRender;
				if (available) {
					memcpy(Bank.fProgram,program,sizeof(program));
					Bank.fRender=iris_control::matches(Bank.fProgram);
					if (!Bank.fRender) memset(Bank.fProgram,0,sizeof(program));
				}
				const bool ok=available && Bank.fRender;
				Bank.leave(Cold);
				return ok;
			},
			[](uint32_t profiles,uint32_t disablePrefetch,const Video::Results& r) {
				const n150_media::MediaReference ref{0,profiles,disablePrefetch};
				const auto snapshot=r;
				if (!Video::qualifiedProfiles(ref,snapshot) || !Bank.enter()) return false;
				const bool ok=!Bank.fBoard.profiles;
				if (ok) { Bank.fBoard=ref; Bank.fResults=snapshot; }
				Bank.leave(Cold);
				return ok;
			},
			[](uint64_t publisher) { return Bank.start(publisher); },
			[](uint64_t p) { return Bank.sealed(p) && Bank.fRender ? &Iris:nullptr; },
			[](uint64_t p) { return Bank.sealed(p) && Bank.fBoard.profiles ? &Media:nullptr; }};
	}
	static constexpr RcsIrisAuthority iris()
	{
		auto table=NativeIrisIssuer::table<Iris>();
		table.info.name=RENKU_BOARD_IRIS;
		return table;
	}
	static constexpr n150_media::MediaAuthority media()
	{
		auto table=Video::table<Media>();
		table.info.name=RENKU_BOARD_MEDIA;
		return table;
	}
};
}
#endif
