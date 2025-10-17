#pragma once

#include "euicc_state.h"
#include <stdint.h>

/**
 * APDU command handler
 * 
 * Processes incoming APDUs and generates appropriate responses.
 * Implements basic GSMA Consumer eSIM RSP commands.
 */

// APDU status words
#define SW_OK                       0x9000
#define SW_WRONG_LENGTH             0x6700
#define SW_SECURITY_STATUS_NOT_SAT  0x6982
#define SW_FILE_NOT_FOUND           0x6A82
#define SW_WRONG_DATA               0x6A80
#define SW_FUNC_NOT_SUPPORTED       0x6A81
#define SW_INS_NOT_SUPPORTED        0x6D00
#define SW_CLA_NOT_SUPPORTED        0x6E00

// APDU response structure
typedef struct {
    uint8_t data[4096];
    uint32_t len;
    uint16_t sw;
} apdu_response_t;

/**
 * Process an APDU command
 * 
 * @param state eUICC state
 * @param cmd APDU command data
 * @param cmd_len Length of command
 * @param resp Response structure to fill
 * @return 0 on success, -1 on error
 */
int apdu_handler_process(euicc_state_t *state, const uint8_t *cmd, 
                        uint32_t cmd_len, apdu_response_t *resp);

/**
 * Format response with status word
 * 
 * @param resp Response structure
 * @param data Response data (can be NULL)
 * @param data_len Length of response data
 * @param sw Status word
 */
void apdu_handler_format_response(apdu_response_t *resp, const uint8_t *data,
                                  uint32_t data_len, uint16_t sw);



