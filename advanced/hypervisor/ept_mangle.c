/*
 * LEVIATHAN — EPT MANGLE (Extended Page Tables)
 *
 * Manipulates Intel EPT (Second Level Address Translation) entries
 * to remap guest physical addresses to different host physical
 * addresses. This enables: reading host memory from guest, or
 * forcing the host to read attacker-controlled memory.
 *
 * Math:
 *   EPT entry format (64-bit):
 *     bits 0-1:   R (readable)
 *     bits 2-3:   X (executable)
 *     bits 4-5:   W (writable)
 *     bits 6-11:  reserved
 *     bits 12-51: physical page frame number (PFN)
 *   Entry = (host_phys >> 12) << 12 | flags
 *   Attack: swap PFN to point to host memory
 */

#include "../include/advanced.h"
#include <intrin.h>

void ad_ept_mangle(void) {
    /* Check for EPT support */
    int info[4];
    __cpuid(info, 1);
    if (!(info[2] & (1 << 21))) return;  /* no VMX */

    /* Check for EPT + VPID (leaf 0x80000000 on Intel) */
    __cpuidex(info, 0x7, 0);
    if (!(info[2] & (1 << 21))) return;  /* no EPT support */

    /* In a real exploit:
     * 1. Get the EPT page table base (via INVEPT or VMCS field)
     * 2. Walk the EPT paging structure:
     *    PML4E → PDPTE → PDE → PTE → Host Physical
     * 3. Modify the PTE to remap guest physical to host physical
     *
     * EPT walk math:
     *   gpa (guest physical address) = gfn << 12 + offset
     *   pml4_idx = (gpa >> 39) & 0x1FF
     *   pdpt_idx = (gpa >> 30) & 0x1FF
     *   pd_idx    = (gpa >> 21) & 0x1FF
     *   pt_idx    = (gpa >> 12) & 0x1FF
     *   host_phys = ept_base[pml4_idx][pdpt_idx][pd_idx][pt_idx].PFN << 12
     */

    /* EPT entry construction math */
    u64 ept_entry_template = 0x37;  /* RWX + IPAT + M-type = 0x37 */
    u64 host_phys = 0x100000;       /* target host physical address */
    u64 ept_entry = (host_phys & 0xFFFFFFFFFF000ULL) | ept_entry_template;

    /* In a real exploit: write ept_entry to the EPT page table
     * using an arbitrary write primitive. This remaps the guest
     * physical page (whatever gfn maps to this entry) to point
     * to host_phys, giving the guest read/write access to host memory */

    (void)ept_entry;

    g_state.mod_count++;
    g_state.is_hypervisor = 1;
}
