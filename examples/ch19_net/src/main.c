/* BSD sockets over the loopback interface: a UDP server thread and a client in main, in the place of
 * the sockets that FreeRTOS+TCP or lwIP gives a FreeRTOS project. No network hardware is needed. */
#include <zephyr/kernel.h>
#include <zephyr/net/socket.h>
#include <zephyr/net/net_if.h>
#include <errno.h>
#include <string.h>

#define PORT 4242

static void server_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    int s = zsock_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in me = { .sin_family = AF_INET, .sin_port = htons(PORT) };
    zsock_inet_pton(AF_INET, "192.0.2.1", &me.sin_addr);
    printk("server: bind returned %d\n", zsock_bind(s, (struct sockaddr *)&me, sizeof(me)));
    for (int i = 0; i < 3; i++) {
        char buf[64];
        struct sockaddr_in from; socklen_t fl = sizeof(from);
        int n = zsock_recvfrom(s, buf, sizeof(buf) - 1, 0, (struct sockaddr *)&from, &fl);
        if (n < 0) {                        /* buf[-1] would be outside the array */
            printk("server: recvfrom failed, errno %d\n", errno);
            break;
        }
        buf[n] = 0;
        printk("server: received %d bytes \"%s\", echoing\n", n, buf);
        zsock_sendto(s, buf, n, 0, (struct sockaddr *)&from, fl);
    }
    zsock_close(s);
}
K_THREAD_DEFINE(server, 2048, server_entry, NULL, NULL, NULL, 5, 0, 0);

int main(void)
{
    k_msleep(200);                                       /* let the interface come up */
    struct net_if *iface = net_if_get_default();
    printk("default interface is up: %d\n", net_if_is_up(iface));
    int s = zsock_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in to = { .sin_family = AF_INET, .sin_port = htons(PORT) };
    zsock_inet_pton(AF_INET, "192.0.2.1", &to.sin_addr);
    struct timeval tv = { .tv_sec = 1 };
    zsock_setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    for (int i = 0; i < 3; i++) {
        char msg[32], reply[64];
        int len = snprintf(msg, sizeof(msg), "ping %d", i + 1);
        zsock_sendto(s, msg, len, 0, (struct sockaddr *)&to, sizeof(to));
        int n = zsock_recvfrom(s, reply, sizeof(reply) - 1, 0, NULL, NULL);
        reply[n > 0 ? n : 0] = 0;
        printk("client: reply %d is \"%s\"\n", i + 1, reply);
    }
    zsock_close(s);
    return 0;
}
