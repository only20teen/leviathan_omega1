/*
 * LEVIATHAN OMEGA — STEALTH 5GEN PLAN
 * -----------------------------------------------------------------------------
 * Goal:   push the stealth/ folder from 1st-gen API-patch evasion (AMSI/ETW
 *         patch, EDR kill, stack spoof) to 5th-generation techniques that do
 *         NOT rely on:
 *           - Tor / onion routing            (banned — too noisy, blockable)
 *           - SHA-1/256 fingerprints          (banned — trivially YARA'd)
 *           - classic inline hooks            (banned — PatchGuard / EDR hooks)
 *           - static-string IOC signatures    (banned — static crypters dead)
 *
 * Layer model used below (each layer is independent & composable):
 *
 *   L1  SYSCALL SURFACE        how NTAPI is reached
 *   L2  CODE ORIGIN            where executable bytes physically live
 *   L3  MEMORY VISIBILITY      what VAD / working-set / ETW see
 *   L4  CALLBACK & NOTIFY      what kernel/EDR callbacks observe
 *   L5  TIMING & SCHEDULING    when the implant acts/sleeps
 *   L6  ENVIRONMENT KEYING     how the implant binds to host without hashes
 *   L7  SELF-DEFENSE           how it resists being killed/dumped
 *
 * 5th-gen moves to "no patch, no hook, no inline replace" — instead:
 *   - private syscall stubs emitted at runtime
 *   - hardware debug-register hooks (DR0-DR3) invisible to PG
 *   - module stomping / pool-party / timer-based sleep obfuscation
 *   - environment-derived symmetric keys (ChaCha20, not SHA)
 *   - BYOVD for kernel reach when user-mode is saturated
 *   - API-set schema redirection hijack in place of import-table patching
 *   - exception-handler-driven execution flow (no ROP/JOP chains)
 * -----------------------------------------------------------------------------
 */

#ifndef STEALTH_5GEN_PLAN
#define STEALTH_5GEN_PLAN

/*
 * ============================================================================
 *  FILE MAP  (new files added under stealth/)
 * ============================================================================
 *  Each file is self-contained, includes ../include/leviathan.h, exposes one
 *  lv_stealth5_* entry point, and is wired into stealth_main.c.
 *
 *  L1  SYSCALL SURFACE
 *  -----                              ----------------------------------------
 *  indirect_syscalls.c ............ HalosGate/HellsHall-style indirect stub.
 *                                  Resolves SSN by scanning ntdll stubs
 *                                  neighbor-walk (no direct ntdll call).
 *                                  Emits `mov r10,rcx; syscall` at runtime
 *                                  into private RWX page; never touches
 *                                  ntdll .text. Defeats ntdll-hook EDRs
 *                                  (EFUND/monitored stubs) and ETW TI.
 *
 *  ntdll_relocate.c .............. Loads a fresh ntdll.dll from \Windows
 *                                  \System32 off DISK (bypasses the in-mem
 *                                  copy that EDR has already hooked). Maps
 *                                  it into private memory, resolves exports
 *                                  manually, hands a "clean stub table" to
 *                                  the rest of the implant. No LoadLibrary.
 *
 *  apiset_abuse.c ................ Abuses the API-set schema redirection so
 *                                  that calls nominally targeting ntdll are
 *                                  routed through api-ms-win-* virtual DLLs
 *                                  into our private mapping. Replaces import
 *                                  table patching.
 *
 *  L2  CODE ORIGIN
 *  -----                              ----------------------------------------
 *  module_stomp.c ................ Loads a legitimately signed, background
 *                                  DLL (e.g. dbghelp.dll, xpsservices.dll)
 *                                  with LOAD_LIBRARY_AS_IMAGE_RESOURCE,
 *                                  waits for its entry to return, then
 *                                  overwrites the now-dormant .text with
 *                                  our payload. VAD shows the legit signed
 *                                  image; scanning sees a clean PE.
 *
 *  callback_stomp.c ............. Abuses ntdll!LdrpVectorHandler chain.
 *                                  Registers a VEH, then overwrites the
 *                                  registered handler slot itself with our
 *                                  stub address — execution flows through
 *                                  the legitimate exception dispatch path,
 *                                  no thread creation, no CreateThread.
 *
 *  pool_party_inject.c ........... Uses TpAllocWork / TpPostWork /
 *                                  TpAllocTimer to schedule payload inside
 *                                  the process's existing thread pool. No
 *                                  new thread. Bypasses thread-creation
 *                                  ETW events (ThreadStart) that EDR keys on.
 *
 *  timer_stealth.c .............. Sleep obfuscation: encrypts + releases
 *                                  payload pages, registers an
 *                                  RtlCreateTimer queue, on tick re-maps
 *                                  and decrypts. Memory is dark between
 *                                  beacons; only a timer DPC is awake.
 *
 *  thread_hijack_apc.c .......... Hijacks an existing thread via
 *                                  threadless APC (NtQueueApcThreadEx with
 *                                  special context). No suspend/resume —
 *                                  no ThreadSuspend ETW event. Resume is
 *                                  achieved by APC self-dispatch.
 *
 *  header_strip.c ............... Strips PE headers from mapped images,
 *                                  relocates the entrypoint pointer so the
 *                                  loader believes the mapping is data.
 *                                  Defeats MZ/PE header scanners and
 *                                  mimikatz-style module walkers.
 *
 *  self_unmap.c ................. Unmaps the implant's own image from
 *                                  memory AFTER transferring control to a
 *                                  stub in private memory. The image on
 *                                  disk and in VAD disappears; execution
 *                                  continues from anonymous RWX page.
 *
 *  L3  MEMORY VISIBILITY
 *  -----                              ----------------------------------------
 *  peb_unlink.c ................. Removes a module from all three PEB Ldr
 *                                  lists (InLoadOrder, InMemoryOrder,
 *                                  InInitializationOrder) and zeroes the
 *                                  hash entry — without freeing the
 *                                  backing memory. Loader doesn't see it;
 *                                  code keeps running.
 *
 *  vad_split.c .................. Splits large allocations into many small
 *                                  VAD entries below scanner thresholds,
 *                                  interleaves with decoy pages flagged
 *                                  PAGE_NOACCESS so byte-walkers abort.
 *
 *  working_set_purge.c .......... Uses NtSetInformationProcess
 *                                  (ProcessEmptyWorkingSet) and
 *                                  SetProcessWorkingSetSize(h, -1, -1) on
 *                                  a timer to keep payload pages paged out;
 *                                  live RAM scanners see nothing.
 *
 *  L4  CALLBACK & NOTIFY
 *  -----                              ----------------------------------------
 *  hw_breakpoint_hook.c ......... Uses DR0-DR3 hardware breakpoints via
 *                                  Set/GetThreadContext on the EDR's own
 *                                  threads. When the EDR calls into the
 *                                  hooked NTAPI, control traps to our
 *                                  #DB handler which returns spoofed
 *                                  results. Invisible to PatchGuard (PG
 *                                  does not patrol DR registers on other
 *                                  processes' threads). Replaces SSDT
 *                                  / inline hooks entirely.
 *
 *  ob_register_callback.c ...... Registers
 *                                  PsSetLoadImageNotifyRoutine /
 *                                  ObRegisterCallbacks (via BYOVD kernel
 *                                  R/W) to filter out notifications about
 *                                  our process and our image base. The EDR
 *                                  simply never receives the callback.
 *
 *  ldr_lock.c ................... Acquires the loader lock
 *                                  (LdrpLoaderLock) on our own thread and
 *                                  holds it across image operations so
 *                                  EDR's LdrRegisterDllNotification sees
 *                                  a quiescent loader and skips the event.
 *
 *  L5  TIMING & SCHEDULING
 *  -----                              ----------------------------------------
 *  circadian_jitter.c ........... Embeds a self-tuning jitter scheduler:
 *                                  beacon interval oscillates with
 *                                  process activity (CPU, handle count,
 *                                  window foreground). When host is busy
 *                                  (analyst on keyboard), implant goes
 *                                  silent. When host is idle, ramps up.
 *
 *  lullaby_trigger.c ............ Watches for session-lock, RDP idle, and
 *                                  screensaver events; enters deep-sleep
 *                                  (encrypted, paged-out, no timers) until
 *                                  the session re-activates. Survives IR
 *                                  response memory capture.
 *
 *  L6  ENVIRONMENT KEYING
 *  -----                              ----------------------------------------
 *  env_key_chacha.c ............. Derives a ChaCha20 key from host entropy
 *                                  WITHOUT using SHA family:
 *                                      MachineGuid  (registry)
 *                                    + ComputerNamePhysical
 *                                    + stack canary RSP hash (FNV-1a, not
 *                                      SHA)
 *                                    + RDTSC jitter samples
 *                                  Xors them into a 256-bit ChaCha key.
 *                                  Payload will only decrypt on the
 *                                  host it was staged for. No static key,
 *                                  no SHA, no Tor relay fingerprinting.
 *
 *  rdtsc_lockstep.c ............. Measures RDTSC delta across syscalls to
 *                                  detect single-step / sandbox
 *                                  instrumentation. If delta exceeds the
 *                                  host's measured baseline by >3σ, the
 *                                  implant turns the key into a
 *                                  destructive nonce and self-purges.
 *
 *  L7  SELF-DEFENSE
 *  -----                              ----------------------------------------
 *  anti_debug_ti.c .............. NtSetInformationThread(
 *                                  ThreadHideFromDebugger) on every worker
 *                                  thread; registers a debug-object
 *                                  detector that flips the process
 *                                  protection via
 *                                  NtSetInformationProcess(
 *                                  ProcessProtectionInformation,
 *                                  PsAttributeProtectionLevel=PsProtected).
 *                                  Becomes untouchable by userland debuggers
 *                                  and (non-PROTECTED) EDR kill attempts.
 *
 *  byovd_kernel.c ............... Bring-Your-Own-Vulnerable-Driver: stages
 *                                  a legitimately signed but vulnerable
 *                                  driver (e.g. iqvw64e, RTCore64,
 *                                  MsIo64) via NtLoadDriver. Exposes
 *                                  kernel R/W primitives used by L4
 *                                  callback work; unloads driver and
 *                                  scrubs registry entry when done so
 *                                  no driver-blocklist evidence remains.
 *
 *  cfg_bypass.c ................. Validates CFG (Control Flow Guard)
 *                                  bitmap for target functions, then
 *                                  constructs a "CFG-legal" dispatch
 *                                  chain using
 *                                  SetProcessValidCallTargets. Our
 *                                  jumps pass CFG checks without
 *                                  disabling CFG (which would be an IOC).
 *
 *  eh_frame_abuse.c ............. Builds a fake exception frame stack
 *                                  (VectoredHandler chain entry) that
 *                                  points into our payload. Triggering
 *                                  a controlled #PF or int3 routes
 *                                  execution through the legitimate
 *                                  exception dispatch path — no
 *                                  CreateThread, no ROP, no JOP.
 *
 *  self_purge_cold.c ............ When triggered by any of the trip-wires
 *                                  above (RDTSC lockstep, debug attach,
 *                                  memory scan), cold-purges: zero-fill
 *                                  pages, release VAD, scrub loader
 *                                  entries, deregister callbacks, unload
 *                                  BYOVD, then free the stub memory last.
 *                                  No leftover state for IR.
 *
 * ============================================================================
 *  WIRING ORDER  (stealth_main.c)
 * ============================================================================
 *  1. byovd_kernel.c        (gain kernel R/W first, needed by L4)
 *  2. ntdll_relocate.c      (clean syscall stubs available ASAP)
 *  3. indirect_syscalls.c   (route all NTAPI through private stubs)
 *  4. env_key_chacha.c      (decrypt payload in place)
 *  5. anti_debug_ti.c       (raise protection level)
 *  6. peb_unlink.c          (vanish from loader lists)
 *  7. header_strip.c        (vanish from header walkers)
 *  8. self_unmap.c          (vanish from disk image)
 *  9. hw_breakpoint_hook.c  (passive EDR hooking)
 * 10. ob_register_callback.c(kernel-level callback filtering)
 * 11. cfg_bypass.c          (legalize our dispatch sites)
 * 12. eh_frame_abuse.c      (set up exception dispatch entry)
 * 13. module_stomp.c        (move code into signed backing)
 * 14. callback_stomp.c      (move code into VEH slot)
 * 15. pool_party_inject.c   (schedule through existing threadpool)
 * 16. timer_stealth.c       (enter timed sleep loop)
 * 17. thread_hijack_apc.c   (hand control to hijacked thread)
 * 18. circadian_jitter.c    (start activity-aware scheduler)
 * 19. lullaby_trigger.c     (arm deep-sleep tripwire)
 * 20. rdtsc_lockstep.c      (arm anti-instrumentation)
 * 21. self_purge_cold.c     (arm self-destruct)
 *
 * ============================================================================
 *  WHAT WAS REMOVED / NOT USED  (per Maker directive)
 * ============================================================================
 *  - Tor / .onion transport             (too noisy, blockable)
 *  - SHA-1 / SHA-256 fingerprints       (trivially YARA'd; we use FNV-1a +
 *                                        RDTSC mixing for host keying)
 *  - Inline ntdll patches               (the old amsi_bypass.c / etw_bypass.c
 *                                        patch-AMSIScanBuffer trick is
 *                                        dead-tech and detected on sight;
 *                                        we keep the legacy file for ref
 *                                        but the 5gen path uses
 *                                        hw_breakpoint_hook.c instead)
 *  - Classic EDR process kill loop      (edr_kill.c is a 1st-gen hammer;
 *                                        5gen prefers to blind the EDR via
 *                                        callback suppression, not kill it)
 *  - Static RC4/XOR crypters           (replaced by env_key_chacha.c)
 * ============================================================================
 */

#endif /* STEALTH_5GEN_PLAN */
