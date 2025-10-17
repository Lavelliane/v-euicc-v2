#include "logger.h"
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <string.h>

static bool verbose_mode = false;

void logger_init(bool verbose) {
    verbose_mode = verbose;
}

static const char *level_to_string(log_level_t level) {
    switch (level) {
        case LOG_DEBUG: return "DEBUG";
        case LOG_INFO:  return "INFO ";
        case LOG_WARN:  return "WARN ";
        case LOG_ERROR: return "ERROR";
        default:        return "?????";
    }
}

void logger_log(log_level_t level, const char *format, ...) {
    // Skip debug messages if not in verbose mode
    if (level == LOG_DEBUG && !verbose_mode)
        return;

    // Get timestamp
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);

    // Print log level and timestamp
    fprintf(stderr, "[%s] [%s] ", timestamp, level_to_string(level));

    // Print message
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);

    fprintf(stderr, "\n");
}

void logger_log_apdu(const char *direction, const uint8_t *data, uint32_t len) {
    if (!verbose_mode)
        return;

    fprintf(stderr, "APDU %s (%u bytes): ", direction, len);
    for (uint32_t i = 0; i < len; i++) {
        fprintf(stderr, "%02X", data[i]);
    }
    fprintf(stderr, "\n");
}


