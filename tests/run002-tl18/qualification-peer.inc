// SPDX-License-Identifier: MIT
// Combined desktop without external file authorities. The two fixed
// engine tests must still be able to request their own GGTT windows.
// The only possible outcome of the model grants is a clean refusal.
namespace {
unsigned renderCalls=0,videoCalls=0,privateRefs=0;
}
const void* qualificationGrant(const char* name,size_t* bytes)
{
	static n150_rcs_grant render{1,sizeof(render),
		[](uint64_t e,uint64_t until,n150_rcs_ticket*) {
			assert(e==sEpoch && until && sOwner->peerHeld(e,1));
			++renderCalls;
			return false;
		},
		[](const n150_rcs_ticket*,bool){ abort(); return false; },
		[](const n150_rcs_ticket*,unsigned,uint64_t*,bool){ abort(); return false; },
		[](const n150_rcs_ticket*,unsigned,uint64_t){ abort(); return false; },
		[](const n150_rcs_ticket*,bool){ abort(); return false; },
		[](const n150_rcs_ticket*){ abort(); return false; }};
	static n150_vcs_grant video{1,sizeof(video),
		[](uint64_t e,uint64_t until,n150_vcs_ticket*) {
			assert(e==sEpoch && until && sOwner->peerHeld(e,2) && privateRefs==1);
			++videoCalls;
			return false;
		},
		[](const n150_vcs_ticket*,uint64_t){ abort(); return false; },
		[](const n150_vcs_ticket*,uint64_t){ abort(); return false; },
		[](const n150_vcs_ticket*){ abort(); return false; }};
	if (!strcmp(name,RENKU_RCS_GRANT_ITEM)) { *bytes=sizeof(render); return &render; }
	if (!strcmp(name,RENKU_VCS_GRANT_ITEM)) { *bytes=sizeof(video); return &video; }
	return nullptr;
}

bool qualificationModule(const char* name,module_info** out)
{
	if (strcmp(name,RENKU_N150_VCS_IDR)) return false;
	auto& info=gN150VideoEngine.info;
	if (out) {
		assert(!privateRefs++ && info.ops(B_MODULE_INIT)==B_OK);
		*out=&info;
	} else {
		assert(privateRefs--==1 && info.ops(B_MODULE_UNINIT)==B_OK);
	}
	return true;
}

static void testQualification()
{
	extern status_t qualificationClient(unsigned);
	extern void coldClients();
	// Cold Legacy must not make a second independent qualification
	// unreachable. EL_STATUS=0 in RCS Execlists is a separate refusal.
	for (unsigned rcsMode:{0u,8u}) {
		const auto pid=fork();
		assert(pid>=0);
		if (!pid) {
			for (unsigned i:{1u,2u}) {
				auto* page=sOwner->pausePeer(sEpoch,i);
				assert(page);
				page[0x29c/4]=i==1 ? rcsMode:0;
				page[0x234/4]=i==1 ? 0:1;
				assert(sOwner->resumePeer(sEpoch,i));
			}
			coldClients();
			assert(!renderCalls && !videoCalls && !privateRefs && !sOwner->paused() && !sQuarantined);
			extern void desktopClient();
			desktopClient();
			_exit(0);
		}
		int status=0;
		assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	puts("PASS two cold peer refusals on one desktop file, no grant, BCS restored, GPU=NOT_RUN");
	for (auto video:{N150_FRAME_VCS_IDR,N150_FRAME_VCS_IP}) {
		const auto pid=fork();
		assert(pid>=0);
		if (!pid) {
			for (unsigned i:{1u,2u}) {
				auto* page=sOwner->pausePeer(sEpoch,i);
				assert(page);
				page[0x29c/4]=8;
				page[0x234/4]=1;
				assert(sOwner->resumePeer(sEpoch,i));
			}
			for (auto op:{N150_FRAME_RCS_DRAW,video}) {
				const auto rc=qualificationClient(op);
				fprintf(stderr,"qualify op=%u rc=%d r=%u v=%u paused=%u lost=%u refs=%u\n",unsigned(op),int(rc),renderCalls,videoCalls,unsigned(sOwner->paused()),unsigned(sQuarantined),privateRefs);
				assert(rc!=B_OK && !sOwner->paused() && !sQuarantined && !privateRefs);
			}
			assert(renderCalls==1 && videoCalls==1);
			extern void desktopClient();
			desktopClient();
			_exit(0);
		}
		int status=0;
		assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	puts("PASS desktop v7 fixed RCS and AVC IDR or IP, grant denied, BCS restored, GPU=NOT_RUN");
}
