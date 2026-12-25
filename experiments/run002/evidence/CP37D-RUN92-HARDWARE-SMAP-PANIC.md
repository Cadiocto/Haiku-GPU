## 2026-12-26 · уточнение CP37-D

За последней CI #92 последовала SMAP PANIC на устройстве. После локального исправления есть [результаты хоста](CP37D-SMAP-HOST-2026-12-26.md). Допуск к BCS0 остаётся закрытым из-за возможной записи консоли GOP. Новых нативных или физических данных нет. Указания по прежним загрузкам ниже относятся к истории.

---

# Owner Physical Run #92 — SMAP panic evidence and next task

Date received: 2026-12-25. This document contains the redacted textual engineering record only. Original photograph, proof files and diagnostic ZIPs remain in the private owner handoff ZIP and are not published to GitHub.

## Owner physical Run #92 — evidence record · 2026-12-25

- Private evidence: owner-supplied KDL photograph; original photo, readable copy, proof files and diagnostic ZIPs remain in the private MASTER HANDOFF ZIP. No photo or raw dump is published to GitHub.
- Visible fault: `SMAP violation user-mapped address ... touched from kernel ...`; exception `0xe`, error code `0x1`; thread `app_server`, CPU 2.
- Visible call chain: `n150_display_owner::picture` → `n150_platform_46d4_contract::park` → `NativeTranslatedDma::parkForCachePolicy` → `NativeCachePolicy::quiesce` → `NativeCachePolicy::open` → `NativeCopySession::start` → `launch` → candidate `device_open`.
- ELF proof: diagnostics #84/#90 match 2/8 stack frames, #92 matches 8/8; five `n150_offscreen_review` frames share bias `0x8076b000`. At `picture+0xeb`, instruction `mov (%rcx),%ecx` reads `src[i]`; the destination write follows at `0xee5`; the compare branch reads at `0xf00`. This is strong #92 module attribution, not proof of ISO/USB hash.
- Source path: `N150Panel.inc` uses `map_physical_memory(..., B_ANY_KERNEL_ADDRESS | B_WRITE_COMBINING_MEMORY, B_READ_AREA | B_WRITE_AREA, ...)`; the app clone uses `vm_clone_area(..., B_READ_AREA | B_WRITE_AREA, ..., info->panel_area, true)`. `DisplayPublisher.inc` passes `panel_area` to attach; `NativeDisplayOwner.cpp` stores it as `sArea`; `picture()` obtains `area_info.address` and directly dereferences it.
- Pinned RenkuOS source `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`: `vm.cpp::fix_protection()` adds kernel permissions without clearing the supplied user permissions; x86-64 `PutPageTableEntryInTable()` sets `X86_64_PTE_USER` for `B_USER_PROTECTION`; `arch_int.cpp` diagnoses a present kernel page fault with SMAP on and AC clear. For fully wired device-cache areas, `vm_clone_area()` propagates the source memory type to the clone. This is a strong source-level explanation, not a captured live PTE.
- Ordering: `Platform46d4::park()` calls `picture(..., false)` before `sEngines.begin()`; `NativeCachePolicy::quiesce()` invokes park before cache-table snapshot/programming. The stack is still inside `NativeCachePolicy::open()`; table snapshot/programming is not shown to have been reached. The normal paired `verifyOperation()` / BCS submit occurs after successful session start; the photograph does not establish a submit or completion.
- Run #92 state: automatic exercise path entered; SMAP panic in initial picture snapshot / quiesce. BCS submit/result, DMA final state, cleanup, restoration, retirement, final comparison and quarantine are UNKNOWN / NOT ESTABLISHED. Do not infer them from Run #66.
- Confidence: binary identity high (8/8); failing instruction direct; mapping-permission explanation high-confidence source correlation; live PTE, CR2, precise mapping base, runtime area lifetime, written-USB digest and post-panic hardware state are unobserved.

### Physical history (only preserved evidence; do not infer missing fields)

| Attempt | Owner evidence | Established result | Missing / limit |
|---|---|---|---|
| R17 | Historical report | Hardware acceptance FAILED | Do not repeat |
| #19 | Historical report | Double Fault in `probe()`; distinct kernel-stack issue | Not the Run #92 SMAP fault; do not repeat |
| #30 | Owner photos/report | Desktop reached; candidate execution NOT_RUN; blocker_code 6 | Desktop does not prove acceleration |
| #31 | Owner report in journals | Automatic route reached candidate exercise; `-2147483633`; journal points at prior EFI inventory / prior-root reservation | No accepted DMA/submit/data result |
| #63 | Owner photo report | `LARGE_PAGE_UNSUPPORTED/prior_tree_decode/-2147483632`; cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE | No GPU command |
| #66 | Owner photo report | `MEMORY_POLICY_REJECTED/acquire_policy/-2147483633`; cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE; prior/selected AW=2 | No raw MOCS/PAT/L3CC; inner cause unknown |
| #84 | Owner report in delivery/architecture journals, associated with #84 qualification | 8086:46D4/subsystem 1E50:8039; DMAR 2 DRHD + 1 RMRR, AW39; BAR maps and owner held; stable MOCS3 samples `0x31`; PAT0–3 all `0x03`; L3CC pair `0x00170013`; `MEMORY_POLICY_REJECTED/acquire_policy/-2147483633`; cleanup 0; DMA NOT_STARTED; submission NONE; verification NONE | Full V4 `reason/item` and written-USB hash absent |
| #85–#89 | CI/host/model | Table lifecycle source and synthetic tests evolved; attempts failed in test/harness/static checks | No additional physical result is preserved |
| #90 | #90 ISO artifact/source | Offline stages 0–6 passed | No owner physical attempt proven by reviewed materials |
| #91 | Failed source run | Stage4 failed: `NativeMmioPage.h` omitted from disposable staging; no ISO | No physical attempt |
| #92 | Owner KDL photograph | SMAP panic; 8/8 stack compatibility with #92 ELF set | No written-USB hash or final hardware report; DMA/submit/cleanup/restore unknown |

### Run #84 cache-policy evidence and #85–#90 changes

Run #84's stable live samples differ from the Gen12 i915 reference profile recorded in the architecture assessment: i915 source profile uses MOCS3 `0x05`, PAT `[3,1,2,0,3,3,3,3]`, and L3CC pair1 `0x00100030`; the owner photo showed MOCS3 `0x31`, PAT0–3 `0x03`, L3CC pair `0x00170013`. The available record does not preserve the full V4 reason/item, so MOCS3 mismatch is a strong candidate based on the original predicate order, not a proven enum/reason. Host mocks model many rejection cases (owner/epoch/BAR, VM descriptors, map failure/null mapping, mismatches, instability, no common PAT, post-sample owner loss and cleanup quarantine); they are not physical observations. Run #85 added a 64-MOCS/8-PAT/32-L3CC snapshot/program/readback/restore lifecycle and all-engine park under owner/forcewake; production-path host evidence passed later in Run #90 Stage1. No physical table initialization is proven by Run #92: the stack reaches picture during quiesce before table snapshot/programming.

### The one next task (not executed in this handoff)

Build a host-side production-path regression for the panel-area permission split before proposing a driver edit.

Inspect `N150Panel.inc`, `DisplayPublisher.inc`, `NativeDisplayOwner.cpp/.h`, `NativeScanout.cpp/.h`, `DisplayOwnerState.h`, and pinned RenkuOS `vm.cpp`, `X86PagingMethod64Bit.cpp`, `X86VMTranslationMap64Bit.cpp`, `arch_int.cpp`. Prove a supervisor-only kernel reader mapping and legal app_server shared view of the same physical framebuffer, identical WC memory type, exact 4800×1920 bounds/alignment, both picture(false) and picture(true), stable backing/lifetime, lease/revocation and quarantine on partial failure. Stop before a patch if pinned VM semantics cannot preserve the required alias/cache/lifetime contract, if the fixture does not exercise the production mapping boundary, or if any proposed change disables SMAP, drops a snapshot/compare, weakens VT-d/DMA/retirement/restore/quarantine. Any future hardware attempt needs a new one-image Owner authorization and verified ISO hash.

