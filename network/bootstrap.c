/*
 * LEVIATHAN — BOOTSTRAP NODE REGISTRY
 * Single canonical source of C2 fallback nodes. Replaces the duplicated
 * literals that previously lived in net_main.c and c2_router.c.
 */

#include "../include/leviathan.h"
#include "transport.h"

/* NULL-terminated — iterate with for (i=0; lv_bootstrap_nodes[i]; i++) */
const char *const lv_bootstrap_nodes[] = {
    "bootstrap.nymtech.net",
    "seed.lokinet.org",
    "bootstrap.veilid.net",
    "reseed.i2p-projekt.de",
    "bootstrap.gnunet.org",
    NULL
};

/* TLD rotation table used by the DGA. Kept here so transports can parse
 * DGA-generated domains without re-implementing the rotation. */
const char *const lv_dga_tlds[] = {
    ".nym", ".i2p", ".loki", ".veilid", ".gnunet"
};
const u32 lv_dga_tld_count = (u32)(sizeof(lv_dga_tlds) / sizeof(lv_dga_tlds[0]));
