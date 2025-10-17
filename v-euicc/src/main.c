#include "protocol.h"
#include "logger.h"
#include "euicc_state.h"
#include "apdu_handler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>
#include <stdbool.h>

#define DEFAULT_SOCKET_PATH "/tmp/v-euicc.sock"

static volatile bool running = true;
static int server_fd = -1;
static char socket_path[256] = DEFAULT_SOCKET_PATH;

static void signal_handler(int signum) {
    (void)signum;
    LOG_INFO("Received signal, shutting down...");
    running = false;
}

static void setup_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signal_handler;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);  // Ignore broken pipe
}

static int create_server_socket(const char *path) {
    int fd;
    struct sockaddr_un addr;

    // Remove existing socket file if it exists
    unlink(path);

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        LOG_ERROR("Failed to create socket: %s", strerror(errno));
        return -1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        LOG_ERROR("Failed to bind socket to %s: %s", path, strerror(errno));
        close(fd);
        return -1;
    }

    if (listen(fd, 1) < 0) {
        LOG_ERROR("Failed to listen on socket: %s", strerror(errno));
        close(fd);
        unlink(path);
        return -1;
    }

    LOG_INFO("Server listening on %s", path);
    return fd;
}

static void handle_client(int client_fd, euicc_state_t *state) {
    uint8_t cmd_buf[PROTOCOL_MAX_APDU_SIZE];
    uint32_t cmd_len;
    apdu_response_t resp;

    LOG_INFO("Client connected");

    while (running) {
        // Receive APDU from client
        if (protocol_recv_apdu(client_fd, cmd_buf, &cmd_len) < 0) {
            if (errno != EINTR) {
                LOG_DEBUG("Client disconnected");
            }
            break;
        }

        logger_log_apdu("RX", cmd_buf, cmd_len);

        // Process APDU
        if (apdu_handler_process(state, cmd_buf, cmd_len, &resp) < 0) {
            LOG_ERROR("Failed to process APDU");
            break;
        }

        logger_log_apdu("TX", resp.data, resp.len);

        // Send response
        if (protocol_send_apdu(client_fd, resp.data, resp.len) < 0) {
            LOG_ERROR("Failed to send response");
            break;
        }
    }

    LOG_INFO("Client disconnected");
}

static void print_usage(const char *prog_name) {
    fprintf(stderr, "Usage: %s [OPTIONS]\n", prog_name);
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  -v, --verbose        Enable verbose logging\n");
    fprintf(stderr, "  -s, --socket PATH    Unix socket path (default: %s)\n", DEFAULT_SOCKET_PATH);
    fprintf(stderr, "  -h, --help           Show this help message\n");
}

static void add_test_profiles(euicc_state_t *state) {
    // Add some test profiles for initial testing
    uint8_t iccid1[ICCID_LEN] = {0x98, 0x10, 0x11, 0x00, 0x00, 0x12, 0x34, 0x56, 0x78, 0x90};
    uint8_t iccid2[ICCID_LEN] = {0x98, 0x10, 0x11, 0x00, 0x00, 0x98, 0x76, 0x54, 0x32, 0x10};
    
    euicc_state_add_profile(state, iccid1, "Test Profile 1", true);
    euicc_state_add_profile(state, iccid2, "Test Profile 2", false);
    
    LOG_INFO("Added %d test profiles", state->num_profiles);
}

int main(int argc, char **argv) {
    bool verbose = false;
    euicc_state_t state;

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = true;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--socket") == 0) {
            if (i + 1 < argc) {
                strncpy(socket_path, argv[++i], sizeof(socket_path) - 1);
            } else {
                fprintf(stderr, "Error: --socket requires a path\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Error: Unknown option %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    // Check for environment variable override
    const char *env_socket = getenv("V_EUICC_SOCKET");
    if (env_socket != NULL) {
        strncpy(socket_path, env_socket, sizeof(socket_path) - 1);
    }

    // Initialize
    logger_init(verbose);
    LOG_INFO("v-euicc virtual eUICC daemon starting...");
    LOG_INFO("Socket path: %s", socket_path);
    
    euicc_state_init(&state);
    add_test_profiles(&state);

    setup_signal_handlers();

    // Create server socket
    server_fd = create_server_socket(socket_path);
    if (server_fd < 0) {
        return 1;
    }

    // Main server loop
    while (running) {
        LOG_INFO("Waiting for client connection...");
        
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            LOG_ERROR("Failed to accept connection: %s", strerror(errno));
            break;
        }

        // Handle single client (blocking)
        handle_client(client_fd, &state);
        close(client_fd);
    }

    // Cleanup
    if (server_fd >= 0) {
        close(server_fd);
        unlink(socket_path);
    }

    LOG_INFO("v-euicc daemon stopped");
    return 0;
}



