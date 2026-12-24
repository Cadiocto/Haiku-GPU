# Run68 — NativeCachePolicy V4 diagnostic design and branch coverage

## Run66 failure boundary

The owner-run Run66 report is MEMORY_POLICY_REJECTED, acquire_policy, B_NOT_ALLOWED, cleanup 0. Source order is translated DMA acquire → forcewake → powered/exclusive BCS0 check → NativeCachePolicy::open → NativeGpuMmio::open. The last call was not reached. No DMA transition or GPU submission was performed. The exact cache-policy predicate is not available from V1/V2/V3 and remains UNKNOWN.

## Mapping model

The driver maps two separate 4 KiB BAR pages with B_UNCACHED_MEMORY and B_KERNEL_READ_AREA:

- BAR+0x4000: global MOCS and private PAT table. Because they share one page, mapping/VM-conflict diagnostics are one MOCS/PAT reason, not separate fictitious operations.
- BAR+0xb000: L3CC/MOCS pair page.

Both page descriptors are checked with pinned RenkuOS vm_lookup_page() and State()!=PAGE_STATE_UNUSED. The two regions are mapped read-only UC. The live path samples MOCS3, PAT0..PAT3 and L3CC register index1 twice. It selects a shared UC PAT index and validates the same fixed profile as before. No write operation was introduced.

## V4 structure

- Separate ioctl RENKU_N150_READ_PLATFORM_V4 and separate read-only platform-report module.
- V4 embeds unchanged V3, then version/size, CachePolicyDiagnostic (104 bytes) and two reserved words. V4 size is 248 bytes because the embedded V3 has 8-byte alignment; static offsets are compile-time asserted. V1/V2/V3 remain 64/112/128 bytes.
- Bounded evidence includes valid flags, reason/stage/item, signed native status, two map statuses, cleanup status and first cleanup error, owner state, sample stability, selected PAT, VM state values, and exactly two samples of MOCS3/PAT0..3/L3CC pair.
- It does not publish BAR physical addresses, PFNs, DMA addresses, page-table pointers, or arbitrary MMIO dumps.

## Reason model

Distinct codes now exist for:

- session busy; invalid epoch; missing owner callback; owner not held; BAR base/alignment/size/range;
- VM descriptor conflict at the MOCS/PAT page or L3CC page;
- owner lost before mapping either page, after either mapping, before samples, and after samples;
- MOCS/PAT map failure/null and L3CC map failure/null;
- invalid live epoch/state, null MOCS/PAT view and null L3CC view;
- MOCS3 mismatch/instability, PAT0 mismatch/instability, L3CC3 mismatch/instability, PAT1..3 instability, stable no-common PAT, selected PAT unusable;
- cleanup-only failure.

A mapping failure retains the exact signed native status. Later unmap failure is separate and does not replace the first cache failure.

## Test construction

tests/run002_native_cache_policy.cpp links the production NativeCachePolicy.cpp translation unit. CachePolicyIo injects only external VM/page/map/unmap/read functions; the actual open/live/close logic is executed unchanged. Production supplies no test callbacks and takes the real kernel path.

The fixture exercises success; invalid epoch; absent/failing owner; invalid BARs; both page descriptor conflicts; owner loss before/after each mapping; first/second map failure; first/second null view; MOCS3, PAT0 and L3CC mismatch; stable no-common PAT; PAT index changing even when the UC bitmask remains empty; MOCS3/PAT0/L3CC sample instability; owner loss after a previous successful policy sample; cleanup failure; retry after cleanup is proven; and safe retry after a transient mapping failure.

The BCS0 and full host scripts run this test with C++17, -Wall -Wextra -Werror, UBSan and no-recover. These registrations are committed in the Run68 change, but this checkpoint has not executed them yet.

## Interpretation limits

- No Run66 raw live register words are known, so Linux initialization values cannot be asserted as the Run66 hardware values.
- V4 is a forensic instrument. It must not be treated as permission to alter the gate. If V4 reports a VM page conflict, mapping failure, unstable read or value mismatch, investigate that exact condition against the kernel mapping and Intel register specification; do not broaden acceptance to proceed.
- No Run68 physical test is authorized by this agent. The Project Owner must run the first V4-enabled image once the offline build passes.
