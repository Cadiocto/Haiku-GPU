#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Apply CP37-D's pinned RenkuOS VM exact-PFN ownership changes.

This deliberately uses exact, counted source anchors instead of a fuzzy patch
application. It refuses to modify an unexpected or already-staged source tree.
"""
from pathlib import Path
import subprocess
import sys

PIN = "1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d"


def replace_once(text: str, old: str, new: str, label: str) -> str:
    count = text.count(old)
    if count != 1:
        raise SystemExit(f"{label}: expected exactly one pinned source anchor, found {count}")
    return text.replace(old, new, 1)


def update(path: Path, old: str, new: str, label: str) -> None:
    content = path.read_text()
    path.write_text(replace_once(content, old, new, label))
    print(f"CP37D_VM_CLAIM={label}:PASS")


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit("usage: apply-renku-vm-page-claim.py PINNED_RENKUOS_CHECKOUT")
    root = Path(sys.argv[1]).resolve()
    actual = subprocess.check_output(
        ["git", "-C", str(root), "rev-parse", "HEAD"], text=True
    ).strip()
    if actual != PIN:
        raise SystemExit(f"VM claim patch refuses source HEAD {actual}; expected {PIN}")

    types = root / "headers/private/kernel/vm/vm_types.h"
    page_h = root / "headers/private/kernel/vm/vm_page.h"
    page_cpp = root / "src/system/kernel/vm/vm_page.cpp"

    update(
        types,
        "\tuint8\t\t\t\t\t_unused : 1;",
        "\tuint8\t\t\t\t\tpermanent_claimed : 1;",
        "vm_page permanent claim bit",
    )
    cache_anchor = (
        "\tVMCache* Cache() const\n"
        "\t\t{ return cache_ref != NULL ? cache_ref->cache : NULL; }\n"
        "\n"
    )
    cache_replacement = cache_anchor + (
        "\tbool IsPermanentlyClaimed() const { return permanent_claimed; }\n"
        "\tvoid SetPermanentlyClaimed(bool claimed) { permanent_claimed = claimed; }\n"
    )
    update(types, cache_anchor, cache_replacement, "vm_page claim accessors")
    update(
        types,
        "\t_unused = 0;",
        "\tpermanent_claimed = 0;",
        "vm_page claim bit initialization",
    )
    page_decl = (
        "status_t vm_mark_page_inuse(page_num_t page);\n"
        "status_t vm_mark_page_range_inuse(page_num_t startPage, page_num_t length);\n"
    )
    page_decl_new = page_decl + (
        "// Permanently claims an exact FREE/CLEAR PFN range for device table ownership.\n"
        "// Claimed pages remain PAGE_STATE_UNUSED and cannot be returned to the allocator.\n"
        "status_t vm_page_claim_range_inuse(page_num_t startPage, page_num_t length);\n"
    )
    update(page_h, page_decl, page_decl_new, "vm_page exact claim declaration")

    set_state = (
        "inline void\n"
        "vm_page::SetState(uint8 newState)\n"
        "{\n"
        "\tTPS(SetPageState(this, newState));\n"
        "\n"
        "\tstate = newState;\n"
        "}\n"
    )
    set_state_new = (
        "inline void\n"
        "vm_page::SetState(uint8 newState)\n"
        "{\n"
        "\tif (IsPermanentlyClaimed() && newState != PAGE_STATE_UNUSED) {\n"
        "\t\tpanic(\"vm_page::SetState(): attempt to release permanently claimed page %#\"\n"
        "\t\t\tB_PRIxPHYSADDR, physical_page_number * B_PAGE_SIZE);\n"
        "\t\treturn;\n"
        "\t}\n"
        "\tTPS(SetPageState(this, newState));\n"
        "\n"
        "\tstate = newState;\n"
        "}\n"
    )
    update(page_cpp, set_state, set_state_new, "guard vm_page::SetState")

    free_anchor = (
        "static void\n"
        "free_page(vm_page* page, bool clear)\n"
        "{\n"
        "\tDEBUG_PAGE_ACCESS_CHECK(page);\n"
    )
    free_new = (
        "static void\n"
        "free_page(vm_page* page, bool clear)\n"
        "{\n"
        "\tif (page->IsPermanentlyClaimed()) {\n"
        "\t\tpanic(\"free_page(): attempt to release permanently claimed page %#\"\n"
        "\t\t\tB_PRIxPHYSADDR, page->physical_page_number * B_PAGE_SIZE);\n"
        "\t\treturn;\n"
        "\t}\n"
        "\n"
        "\tDEBUG_PAGE_ACCESS_CHECK(page);\n"
    )
    update(page_cpp, free_anchor, free_new, "guard free_page")

    state_transition = (
        "static void\n"
        "set_page_state(vm_page *page, int pageState)\n"
        "{\n"
        "\tDEBUG_PAGE_ACCESS_CHECK(page);\n"
    )
    state_transition_new = (
        "static void\n"
        "set_page_state(vm_page *page, int pageState)\n"
        "{\n"
        "\tif (page->IsPermanentlyClaimed() && pageState != PAGE_STATE_UNUSED) {\n"
        "\t\tpanic(\"set_page_state(): attempt to release permanently claimed page %#\"\n"
        "\t\t\tB_PRIxPHYSADDR, page->physical_page_number * B_PAGE_SIZE);\n"
        "\t\treturn;\n"
        "\t}\n"
        "\tDEBUG_PAGE_ACCESS_CHECK(page);\n"
    )
    update(page_cpp, state_transition, state_transition_new, "guard set_page_state")

    range_anchor = (
        "status_t\n"
        "vm_mark_page_range_inuse(page_num_t startPage, page_num_t length)\n"
        "{\n"
        "\treturn mark_page_range_in_use(startPage, length, false);\n"
        "}\n"
    )
    helper = """
status_t
vm_page_claim_range_inuse(page_num_t startPage, page_num_t length)
{
	if (length == 0 || length > (page_num_t)~uint32(0)
		|| startPage > (~page_num_t(0) - (length - 1)))
		return B_BAD_VALUE;

	const uint32 count = (uint32)length;
	// Reserve only already-free pages. Do not evict cached PFNs here: a PFN
	// that is cached/allocated is not eligible to become an old VT-d table.
	const uint32 reserved = reserve_some_pages(count,
		kPageReserveForPriority[VM_PRIORITY_SYSTEM]);
	if (reserved != count) {
		if (reserved != 0)
			unreserve_pages(reserved);
		return B_NO_MEMORY;
	}
	TA(ReservePages(count));

	WriteLocker locker(sFreePageQueuesLock);

	// Validate the complete range before changing its first page. A descriptor
	// for a hole, an existing allocation, or a previously claimed PFN is not
	// accepted as a claimable page.
	for (page_num_t i = 0; i < length; i++) {
		vm_page* page = vm_lookup_page(startPage + i);
		if (page == NULL
			|| (page->State() != PAGE_STATE_FREE
				&& page->State() != PAGE_STATE_CLEAR)
			|| page->IsPermanentlyClaimed() || page->Cache() != NULL
			|| page->busy || page->busy_io || page->IsMapped()) {
			locker.Unlock();
			TA(UnreservePages(count));
			unreserve_pages(count);
			return B_BUSY;
		}
	}

	for (page_num_t i = 0; i < length; i++) {
		vm_page* page = vm_lookup_page(startPage + i);
		DEBUG_PAGE_ACCESS_START(page);
		VMPageQueue& queue = page->State() == PAGE_STATE_FREE
			? sFreePageQueue : sClearPageQueue;
		queue.Remove(page);
		page->SetPermanentlyClaimed(true);
		page->SetState(PAGE_STATE_UNUSED);
		page->busy = false;
		page->busy_io = false;
		page->accessed = false;
		page->modified = false;
		page->usage_count = 0;
#if VM_PAGE_ALLOCATION_TRACKING_AVAILABLE
		page->allocation_tracking_info.Init(
			TA(AllocatePage(page->physical_page_number)));
#else
		TA(AllocatePage(page->physical_page_number));
#endif
		DEBUG_PAGE_ACCESS_END(page);
	}

	// reserve_some_pages() removed the aggregate count from the unreserved
	// pool. The exact PFNs now consume that reservation until reboot.
	return B_OK;
}
"""
    replace_range = range_anchor + helper
    update(
        page_cpp,
        range_anchor,
        replace_range,
        "exact PFN claim implementation",
    )

    # Verify all expected markers and that the transformation is single-use.
    for path, markers in (
        (types, ("permanent_claimed : 1", "IsPermanentlyClaimed()", "permanent_claimed = 0;")),
        (page_h, ("vm_page_claim_range_inuse",)),
        (page_cpp, ("IsPermanentlyClaimed() && newState != PAGE_STATE_UNUSED", "IsPermanentlyClaimed() && pageState != PAGE_STATE_UNUSED", "vm_page_claim_range_inuse", "set_page_state(): attempt")),
    ):
        text = path.read_text()
        for marker in markers:
            if marker not in text:
                raise SystemExit(f"postcondition missing {marker!r} in {path}")
    if "CP37D_VM_CLAIM_APPLIED" in page_cpp.read_text():
        raise SystemExit("unexpected duplicate claim application marker")
    print("CP37D_VM_CLAIM_APPLY=PASS")
    print(f"RENKUOS_SOURCE={actual}")


if __name__ == "__main__":
    main()
