#include "protocol.h"
#include <arpa/inet.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

static int send_all(int sock_fd, const uint8_t *data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = write(sock_fd, data + sent, len - sent);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            return -1; // Connection closed
        sent += n;
    }
    return 0;
}

static int recv_all(int sock_fd, uint8_t *data, size_t len) {
    size_t received = 0;
    while (received < len) {
        ssize_t n = read(sock_fd, data + received, len - received);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            return -1; // Connection closed
        received += n;
    }
    return 0;
}

int protocol_send_apdu(int sock_fd, const uint8_t *data, uint32_t len) {
    if (len > PROTOCOL_MAX_APDU_SIZE) {
        fprintf(stderr, "APDU too large: %u bytes (max %d)\n", len, PROTOCOL_MAX_APDU_SIZE);
        return -1;
    }

    // Send length in network byte order (big-endian)
    uint32_t net_len = htonl(len);
    if (send_all(sock_fd, (const uint8_t *)&net_len, sizeof(net_len)) < 0) {
        return -1;
    }

    // Send data
    if (len > 0) {
        if (send_all(sock_fd, data, len) < 0) {
            return -1;
        }
    }

    return 0;
}

int protocol_recv_apdu(int sock_fd, uint8_t *data, uint32_t *len) {
    // Receive length in network byte order
    uint32_t net_len;
    if (recv_all(sock_fd, (uint8_t *)&net_len, sizeof(net_len)) < 0) {
        return -1;
    }

    *len = ntohl(net_len);

    if (*len > PROTOCOL_MAX_APDU_SIZE) {
        fprintf(stderr, "Received APDU too large: %u bytes (max %d)\n", *len, PROTOCOL_MAX_APDU_SIZE);
        return -1;
    }

    // Receive data
    if (*len > 0) {
        if (recv_all(sock_fd, data, *len) < 0) {
            return -1;
        }
    }

    return 0;
}


