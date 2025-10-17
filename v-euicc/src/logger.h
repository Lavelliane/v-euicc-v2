#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * Logging utilities for v-euicc daemon
 * 
 * Logs are output in human-readable format for debugging.
 * JSON format can be used for structured logging.
 */

typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} log_level_t;

/**
 * Initialize logger
 * 
 * @param verbose Enable verbose (DEBUG level) logging
 */
void logger_init(bool verbose);

/**
 * Log a message
 * 
 * @param level Log level
 * @param format Printf-style format string
 */
void logger_log(log_level_t level, const char *format, ...);

/**
 * Log an APDU in hexadecimal format
 * 
 * @param direction "TX" or "RX"
 * @param data APDU data
 * @param len Length of data
 */
void logger_log_apdu(const char *direction, const uint8_t *data, uint32_t len);

// Convenience macros
#define LOG_DEBUG(...) logger_log(LOG_DEBUG, __VA_ARGS__)
#define LOG_INFO(...) logger_log(LOG_INFO, __VA_ARGS__)
#define LOG_WARN(...) logger_log(LOG_WARN, __VA_ARGS__)
#define LOG_ERROR(...) logger_log(LOG_ERROR, __VA_ARGS__)


