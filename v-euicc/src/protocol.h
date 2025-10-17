#pragma once

#include <stdint.h>
#include <stddef.h>

/**
 * Wire protocol: [4-byte length (network order)][APDU data]
 * 
 * This module handles the binary length-prefixed framing protocol
 * used for communication over Unix domain sockets.
 */

#define PROTOCOL_MAX_APDU_SIZE 4096

/**
 * Send a length-prefixed APDU over the socket
 * 
 * @param sock_fd Socket file descriptor
 * @param data APDU data to send
 * @param len Length of APDU data
 * @return 0 on success, -1 on error
 */
int protocol_send_apdu(int sock_fd, const uint8_t *data, uint32_t len);

/**
 * Receive a length-prefixed APDU from the socket
 * 
 * @param sock_fd Socket file descriptor
 * @param data Buffer to receive APDU data (must be at least PROTOCOL_MAX_APDU_SIZE)
 * @param len Pointer to store received data length
 * @return 0 on success, -1 on error
 */
int protocol_recv_apdu(int sock_fd, uint8_t *data, uint32_t *len);


