cmake_minimum_required(VERSION 3.16)
project(LeviathanOmega C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID STREQUAL "Clang")
    add_compile_options(
        -O2
        -ffunction-sections -fdata-sections
        -Wall -Wextra
        -Wno-unused-parameter
        -Wno-unused-function
        -Wno-unused-variable
        -Wno-unused-but-set-variable
        -Wno-unused-result
    )
    add_link_options(-Wl,--gc-sections)
endif()

include_directories(include)
include_directories(network)

# ═══════════════════════════════════════════════════════════════════════════
# HONEST SOURCE SET — folder-reduced layout
#
# Only files that compile cleanly with -Wall -Wextra are in the build. The
# ~140 non-building files (BROKEN-PENDING / WIN32-ONLY / decorative stubs) live
# under _excluded/<origpath>/ for reference and are NOT compiled. See STATUS.md.
#
# Tree: ai/ core/ roles/ exploits/ network/ tests/ include/
# ═══════════════════════════════════════════════════════════════════════════
set(LEVIATHAN_SOURCES
    # core — crypto, bootstrap, globals, platform HAL, abyss stub
    core/crypto.c
    core/bootstrap_linux.c
    core/globals_linux.c
    core/platform_linux.c
    core/crypto_abyss.c
    # ai
    ai/ai_main.c
    ai/autoencoder.c
    ai/gan_traffic.c
    ai/lstm.c
    ai/training/curriculum_learning.c
    ai/training/gradient_accumulation.c
    ai/transformer.c
    ai/world_models/causal_inference.c
    ai/world_models/counterfactual_reasoning.c
    ai/world_models/curiosity_drive.c
    ai/world_models/dream_planning.c
    ai/world_models/latent_dynamics.c
    ai/federated_poisoning.c
    # network — c2 channels + stego + propagation
    network/c2_cicd.c
    network/c2_cloud.c
    network/c2_darkgit.c
    network/c2_forum.c
    network/c2_gaming.c
    network/c2_mastodon.c
    network/c2_package.c
    network/c2_streaming.c
    network/stego_main.c
    network/prop_main.c
    # exploits
    exploits/srop.c
    # roles
    roles/architect.c
    roles/behemoth.c
    roles/eidolon.c
    roles/evolution.c
    roles/fraud_weaver.c
    roles/guardian.c
    roles/influence_matrix.c
    roles/jtag_creeper.c
    roles/mcp_server.c
    roles/memetic_mutator.c
    roles/minuteman.c
    roles/narrative_warfare.c
    roles/necromancer.c
    roles/overmind.c
    roles/prompt_injector.c
    roles/prophet.c
    roles/qkd_eavesdrop.c
    roles/qrng_bias.c
    roles/reward_hacker.c
    roles/self_heal.c
    roles/strategist.c
    roles/updater.c
    roles/vibeware.c
    roles/viral_template.c
)

add_library(leviathan STATIC ${LEVIATHAN_SOURCES})
target_link_libraries(leviathan PUBLIC sodium)

# ── main executable (Linux) ──
add_executable(lv_core core/main_linux.c)
target_link_libraries(lv_core PRIVATE leviathan)

# ── tests ──
enable_testing()
file(GLOB TEST_SOURCES "${CMAKE_SOURCE_DIR}/tests/*.c")
foreach(t ${TEST_SOURCES})
    get_filename_component(tname ${t} NAME_WE)
    add_executable(${tname} ${t})
    target_link_libraries(${tname} PRIVATE leviathan)
    add_test(NAME ${tname} COMMAND ${tname})
endforeach()

install(TARGETS lv_core RUNTIME DESTINATION bin)
install(TARGETS leviathan ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include/leviathan)
