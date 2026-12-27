#include "Bridge.h"
#include <arpa/inet.h>
#include <resolv.h>
#include <string.h>

// Take the system snapshot before setTunnelNetworkSettings changes DNS.
// Keep the scope for link-local IPv6 resolvers. Never silently use public DNS.
uint8_t ws_system_dns(uint8_t *bytes, uint32_t *scope) {
    struct __res_state state = {0};
    if (res_ninit(&state) != 0) return 0;
    union res_sockaddr_union servers[MAXNS] = {0};
    int count = res_getservers(&state, servers, MAXNS);
    res_ndestroy(&state);
    for (int i = 0; i < count && i < MAXNS; ++i) {
        const struct sockaddr_in *v4 = &servers[i].sin;
        const struct sockaddr_in6 *v6 = &servers[i].sin6;
        if (v4->sin_family == AF_INET && v4->sin_addr.s_addr != INADDR_ANY &&
            (ntohl(v4->sin_addr.s_addr) >> 15) != (0xc6120000u >> 15)) {
            memcpy(bytes, &v4->sin_addr, 4);
            return 4;
        }
        if (v6->sin6_family == AF_INET6 && !IN6_IS_ADDR_UNSPECIFIED(&v6->sin6_addr)) {
            memcpy(bytes, &v6->sin6_addr, 16);
            *scope = v6->sin6_scope_id;
            return 6;
        }
    }
    return 0;
}
