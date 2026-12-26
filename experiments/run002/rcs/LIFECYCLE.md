# Inactive RCS image and CPU staging lifecycle

The isolated RCS fixture builds a single fixed triangle. The caller must hold
exclusive ownership of all 33 pinned pages through staging and arm. It must
serialize access and supply the qualified context profile and GGTT lease.
The minimal BCS0 route does not use this path.

| Step | Evidence checked |
| --- | --- |
| Stage | Private PPGTT and fixed resources on 16 disjoint pages. Only the target and receipt leaves are writable. |
| Stage context | Ring and context on 17 further pages, a qualified profile, synchronization and a live GGTT lease. |
| Arm | Compare every active and scratch entry, the fixed batch including its two post-sync writes, state, shaders, vertices, pristine output, receipt, ring, context and workarounds. Recheck ownership before returning the view. |
| Retire | Require independently supplied switched-away idle and ordered GPU writeback evidence, CPU visibility, the current sequence and nonce with complements, and the pixel oracle. An unexpected nonzero word beyond the first two receipt qwords quarantines the allocation. |
| Clear | Before arm or after known retirement, revoke GGTT before dropping DMA ownership and deleting the area. An uncertain published job stays pinned. |

A verified inactive image does not establish hardware qualification. The owner
still owes real RCS publication, completion evidence, timeout and recovery.
The host fixture writes synthetic pixels and receipts. Its negative cases
include a changed word in each page, stale receipts and unexpected writes.

## BufferLab CPU views

An open owns its handles and the opening team owns the control operations.
A successful `N150_LAB_CPU_MAP` returns a read-only view. Pass the same
`n150_buffer_cpu_map` back to `N150_LAB_CPU_UNMAP` to revoke the view and
retain the BO contents. A repeated map of a live view shares that view.
Free and close revoke any remaining views. The v1 query still returns 1.
A client on an older driver must handle an unsupported unmap operation.

The host suite compiles the real driver hooks against simulated OS services.
BufferLab currently supplies CPU storage only. The native and i915 routes
still need a common BO → bind → exec → sync → retire test and a qualified
RCS owner before Iris can use either route.

From the repository root, run `bash tests/run002-buffer-lab/check.sh` for
the driver hooks or `bash experiments/run002/run-host-tests.sh` for the
host suite including the pinned RCS tests. Neither test submits GPU work.
