cmake_minimum_required(VERSION 3.16)
project(LeviathanOmega C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID STREQUAL "Clang")
    add_compile_options(
        -O2 -s
        -ffunction-sections -fdata-sections
        -Wall -Wextra
    )
    add_link_options(
        -Wl,--gc-sections
    )
endif()

include_directories(include)
include_directories(network)
include_directories(network/transports)

set(LEVIATHAN_SOURCES
    core/main.c
    core/crypto.c
    core/stealth.c
    core/memory.c
    bootstrap/bootstrap_omega.c
    anti_forensics/af_main.c
    network/net_main.c
    network/bootstrap.c
    network/dga.c
    network/handshake.c
    network/router.c
    network/beacon.c
    network/gossip.c
    network/pool.c
    network/oq.c
    network/peer_discovery.c
    network/transports.c
    network/transports/transport_default.c
    network/transports/transport_registry.c
    network/transports/nym.c
    network/transports/lokinet.c
    network/transports/veilid.c
    network/transports/i2p.c
    network/transports/gnunet.c
    network/transports/websocket_tls.c
    network/transports/grpc.c
    network/transports/quic.c
    network/transports/wireguard.c
    network/transports/matrix.c
    network/transports/telegram.c
    network/transports/ipfs.c
    network/transports/deaddrop.c
    network/crypto/signal_ratchet.c
    persist/persist_main.c
    evade/evade_main.c
    devourer/dev_main.c
    propagation/prop_main.c
    stego/stego_main.c
    ai/ai_main.c
    roles/roles_main.c
    roles/architect.c
    roles/overmind.c
    roles/strategist.c
    roles/thinker.c
    roles/builder.c
    roles/guardian.c
    roles/sentinel.c
    roles/defense_analyst.c
    roles/self_heal.c
    roles/critic.c
    roles/occupier.c
    roles/scout.c
    roles/zeroday.c
    roles/darknet_c2.c
    roles/minuteman.c
    roles/innovator.c
    roles/creator.c
    roles/evolution.c
    roles/vibeware.c
    roles/faba.c
    roles/acoda.c
    roles/swarm_gossip.c
    roles/cognitive.c
    roles/echo.c
    roles/mcp_server.c
    roles/cloud_stormer.c
    roles/multi_arch.c
    roles/bmc_ghoul.c
    roles/dma_raider.c
    roles/uefi_phantom.c
    roles/jtag_creeper.c
    roles/side_leak.c
    roles/firmware_whisper.c
    roles/container_escape.c
    roles/iam_privesc.c
    roles/serverless_hijack.c
    roles/saas_tokenthief.c
    roles/kube_raider.c
    roles/terraform_saboteur.c
    roles/fraud_weaver.c
    roles/ledger_drift.c
    roles/market_telemetry.c
    roles/swift_sniffer.c
    roles/khrpayroll.c
    roles/narrative_warfare.c
    roles/discourse_injector.c
    roles/viral_template.c
    roles/memetic_mutator.c
    roles/influence_matrix.c
    roles/model_poisoner.c
    roles/prompt_injector.c
    roles/reward_hacker.c
    roles/model_exfil.c
    roles/federated_sybil.c
    roles/training_data_raider.c
    roles/modbus_stomp.c
    roles/plc_flash_forge.c
    roles/hmi_spoofer.c
    roles/dnp3_hijack.c
    roles/s7_profinet_thief.c
    roles/ics_reconnaissance.c
    roles/pqc_downgrade.c
    roles/lattice_probe.c
    roles/qrng_bias.c
    roles/qkd_eavesdrop.c
    roles/substring_oracle.c
    roles/devourer.c
    roles/updater.c
    roles/hunter.c
    roles/prophet.c
    roles/morph.c
    roles/lullaby.c
    roles/arithmetician.c
    roles/eidolon.c
    roles/goliath.c
    roles/necromancer.c
    roles/hydra.c
    roles/behemoth.c
    builder/build_main.c
    cross_platform/xp_main.c
    fileless/fl_main.c
    lotl/lotl_main.c
    injection/inj_main.c
    ai_parasite/parasite_main.c
    ai_parasite/api_key_harvesting.c
    ai_parasite/model_extraction.c
    ai_parasite/gpu_parasitism.c
    ai_parasite/training_data_theft.c
    ai_parasite/reasoning_theft.c
    ai_parasite/free_api_access.c
    ai_parasite/federated_poisoning.c
    ai_parasite/output_manipulation.c
    ai_parasite/all_ai_parasite.c
)

add_library(leviathan_omega SHARED ${LEVIATHAN_SOURCES})
target_link_libraries(leviathan_omega PRIVATE
    ws2_32 ntdll advapi32 psapi dnsapi iphlpapi
    winhttp ole32 oleaut32 uuid shell32 shlwapi
    secur32 crypt32
)

add_executable(leviathan_omega_exe WIN32 ${LEVIATHAN_SOURCES})
target_link_libraries(leviathan_omega_exe PRIVATE
    ws2_32 ntdll advapi32 psapi dnsapi iphlpapi
    winhttp ole32 oleaut32 uuid shell32 shlwapi
    secur32 crypt32
)
set_target_properties(leviathan_omega_exe PROPERTIES OUTPUT_NAME lv_core)

install(TARGETS leviathan_omega leviathan_omega_exe
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION lib)
