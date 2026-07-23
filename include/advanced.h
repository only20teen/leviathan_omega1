/*
 * LEVIATHAN OMEGA — ADVANCED MODULES HEADER
 * Kernel exploits, speculative execution, side channels, cache attacks,
 * race conditions, polymorphism, packing, obfuscation, advanced crypto,
 * anti-reversing, AI attacks, fuzzing, blockchain,
 * hypervisor, DMA, firmware, GPU, network, supply chain.
 *
 * 0% ChaCha20. 0% TOR. 0% SHA3. Pure C. Post-quantum aware.
 */

#ifndef ADVANCED_H
#define ADVANCED_H

#include "leviathan.h"

/* ═══════════════════════════════════════════════════════════════
 * KERNEL EXPLOITS — LINUX  (advanced/kernel_exploits/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ke_dirty_cow(void);
void    ke_modprobe_path(void);
void    ke_core_pattern(void);
void    ke_ret2dir(void);
void    ke_physmap_spray(void);

/* KERNEL EXPLOITS — WINDOWS (advanced/kernel_exploits/windows/*.c) */
void    ke_win_hevd_stack_overflow(void);
void    ke_win32k_ndx(void);
void    ke_win_token_privilege_escalation(void);
void    ke_win_registry_orphan(void);
void    ke_win_driver_object_hijack(void);

/* ═══════════════════════════════════════════════════════════════
 * SPECULATIVE EXECUTION  (advanced/speculative/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    spec_meltdown(void);
void    spec_spectre_v1(void);
void    spec_spectre_v2(void);

/* ═══════════════════════════════════════════════════════════════
 * SIDE CHANNEL  (advanced/side_channel/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_power_analysis(void);
void    ad_em_analysis(void);
void    ad_acoustic(void);

/* ═══════════════════════════════════════════════════════════════
 * CACHE ATTACKS  (advanced/cache_attacks/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_evict_time(void);
void    ad_flush_reload(void);
void    ad_prime_probe(void);

/* ═══════════════════════════════════════════════════════════════
 * RACE CONDITIONS — LINUX  (advanced/race_conditions/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_toctou(void);
void    ad_signal_handler(void);
void    ad_double_fetch(void);

/* RACE CONDITIONS — WINDOWS */
void    ad_win_toctou(void);
void    ad_win_double_fetch(void);
void    ad_win_cig_bypass(void);

/* ═══════════════════════════════════════════════════════════════
 * POLYMORPHIC  (advanced/polymorphic/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_nop_inserter(void);
void    ad_mutation_engine(void);
void    ad_block_swapper(void);
void    poly_mutate(u8 *code, u32 size);

/* ═══════════════════════════════════════════════════════════════
 * PACKING  (advanced/packing/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_vm_packing(void);
void    ad_upx(void);
void    ad_custom_rle(void);

/* ═══════════════════════════════════════════════════════════════
 * OBFUSCATION  (advanced/obfuscation/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_string_encrypt(void);
void    ad_opaque_predicates(void);
void    ad_control_flow_flat(void);

/* ═══════════════════════════════════════════════════════════════
 * ADVANCED CRYPTO  (advanced/advanced_crypto/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_zk_snark(void);
void    ad_mpc(void);
void    ad_fhe(void);

/* ═══════════════════════════════════════════════════════════════
 * ANTI-REVERSING  (advanced/anti_reversing/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_integrity_check(void);
void    ad_breakpoint_detect(void);
void    ad_timing_detect(void);

/* ═══════════════════════════════════════════════════════════════
 * AI ATTACKS  (advanced/ai_attacks/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_model_inversion(void);
void    ad_membership_inference(void);
void    ad_adversarial_examples(void);

/* ═══════════════════════════════════════════════════════════════
 * FUZZING — LINUX  (advanced/fuzzing/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_syscalls_fuzz(void);
void    ad_mmap_fuzz(void);
void    ad_ioctl_fuzz(void);

/* FUZZING — WINDOWS */
void    ad_win_syscall_fuzz(void);
void    ad_win_ioctl_fuzz(void);
void    ad_win_registry_fuzz(void);

/* ═══════════════════════════════════════════════════════════════
 * BLOCKCHAIN  (advanced/blockchain/*.c)
 * ═══════════════════════════════════════════════════════════════ */
void    ad_smart_contract(void);
void    ad_flash_loan(void);
void    ad_51_percent(void);

/* ═══════════════════════════════════════════════════════════════
 * HYPERVISOR ATTACKS  (advanced/hypervisor/*.c) — NEW
 * ═══════════════════════════════════════════════════════════════ */
void    ad_vm_escape(void);
void    ad_vmcs_manipulation(void);
void    ad_nested_virt_detect(void);
void    ad_ept_mangle(void);

/* ═══════════════════════════════════════════════════════════════
 * DMA ATTACKS  (advanced/dma_attacks/*.c) — NEW
 * ═══════════════════════════════════════════════════════════════ */
void    ad_pcie_dma_read(void);
void    ad_thunderbolt_dma(void);
void    ad_dma_shield_bypass(void);

/* ═══════════════════════════════════════════════════════════════
 * FIRMWARE ATTACKS  (advanced/firmware_attacks/*.c) — NEW
 * ═══════════════════════════════════════════════════════════════ */
void    ad_uefi_nvram(void);
void    ad_smm_callout(void);
void    ad_intel_me(void);
void    ad_spi_flash(void);

/* ═══════════════════════════════════════════════════════════════
 * GPU ATTACKS  (advanced/gpu_attacks/*.c) — NEW
 * ═══════════════════════════════════════════════════════════════ */
void    ad_gpu_side_channel(void);
void    ad_gpu_row_hammer(void);
void    ad_gpu_memory_leak(void);

/* ═══════════════════════════════════════════════════════════════
 * NETWORK PROTOCOL ATTACKS  (advanced/network_attacks/*.c) — NEW
 * ═══════════════════════════════════════════════════════════════ */
void    ad_quic_desync(void);
void    ad_http3_smuggle(void);
void    ad_dns_rebinding(void);

/* ═══════════════════════════════════════════════════════════════
 * SUPPLY CHAIN ATTACKS  (advanced/supply_chain/*.c) — NEW
 * ═══════════════════════════════════════════════════════════════ */
void    ad_npm_confusion(void);
void    ad_ci_cd_poison(void);
void    ad_typosquat(void);

/* ═══════════════════════════════════════════════════════════════
 * DISPATCHER  (advanced/advanced_main.c)
 * ═══════════════════════════════════════════════════════════════ */
void    advanced_run_all(void);
void    advanced_run_all_parallel(void);
void    advanced_run_kernel(void);
void    advanced_run_windows_kernel(void);  /* NEW */
void    advanced_run_speculative(void);
void    advanced_run_side_channel(void);
void    advanced_run_cache(void);
void    advanced_run_race(void);
void    advanced_run_windows_race(void);     /* NEW */
void    advanced_run_polymorphic(void);
void    advanced_run_packing(void);
void    advanced_run_obfuscation(void);
void    advanced_run_adv_crypto(void);
void    advanced_run_anti_reversing(void);
void    advanced_run_ai_attacks(void);
void    advanced_run_fuzzing(void);
void    advanced_run_windows_fuzzing(void);  /* NEW */
void    advanced_run_blockchain(void);
void    advanced_run_hypervisor(void);        /* NEW */
void    advanced_run_dma(void);              /* NEW */
void    advanced_run_firmware(void);         /* NEW */
void    advanced_run_gpu(void);              /* NEW */
void    advanced_run_network_attacks(void);  /* NEW */
void    advanced_run_supply_chain(void);     /* NEW */

#endif /* ADVANCED_H */
