#include "apdu_handler.h"
#include "logger.h"
#include <string.h>
#include <stdio.h>

// APDU command structure
typedef struct {
    uint8_t cla;
    uint8_t ins;
    uint8_t p1;
    uint8_t p2;
    uint8_t lc;
    const uint8_t *data;
    uint8_t le;
} apdu_cmd_t;

// Standard APDU instructions
#define INS_SELECT              0xA4
#define INS_GET_RESPONSE        0xC0
#define INS_MANAGE_CHANNEL      0x70
#define INS_GET_DATA            0xE2
#define INS_STORE_DATA          0x81

// ISD-R AID (default)
static const uint8_t ISD_R_AID[] = {
    0xA0, 0x00, 0x00, 0x05, 0x59, 0x10, 0x10, 0xFF,
    0xFF, 0xFF, 0xFF, 0x89, 0x00, 0x00, 0x01, 0x00
};

static bool parse_apdu(const uint8_t *cmd, uint32_t cmd_len, apdu_cmd_t *apdu) {
    if (cmd_len < 4) {
        return false;
    }

    apdu->cla = cmd[0];
    apdu->ins = cmd[1];
    apdu->p1 = cmd[2];
    apdu->p2 = cmd[3];
    apdu->lc = 0;
    apdu->data = NULL;
    apdu->le = 0;

    if (cmd_len == 4) {
        // Case 1: No data
        return true;
    }

    if (cmd_len == 5) {
        // Case 2: Le only
        apdu->le = cmd[4];
        return true;
    }

    // Case 3 or 4: Has Lc and data
    apdu->lc = cmd[4];
    if (cmd_len < 5 + apdu->lc) {
        return false;
    }
    apdu->data = &cmd[5];

    if (cmd_len == 5 + apdu->lc) {
        // Case 3: Lc + data
        return true;
    }

    if (cmd_len == 6 + apdu->lc) {
        // Case 4: Lc + data + Le
        apdu->le = cmd[5 + apdu->lc];
        return true;
    }

    return false;
}

void apdu_handler_format_response(apdu_response_t *resp, const uint8_t *data,
                                  uint32_t data_len, uint16_t sw) {
    resp->len = 0;
    
    if (data && data_len > 0) {
        memcpy(resp->data, data, data_len);
        resp->len = data_len;
    }
    
    // Append status word (big-endian)
    resp->data[resp->len++] = (sw >> 8) & 0xFF;
    resp->data[resp->len++] = sw & 0xFF;
    resp->sw = sw;
}

static int handle_select(euicc_state_t *state, const apdu_cmd_t *apdu, apdu_response_t *resp) {
    LOG_DEBUG("SELECT: P1=%02X P2=%02X Lc=%d", apdu->p1, apdu->p2, apdu->lc);

    // Check if selecting ISD-R
    if (apdu->lc == sizeof(ISD_R_AID) && 
        memcmp(apdu->data, ISD_R_AID, sizeof(ISD_R_AID)) == 0) {
        LOG_INFO("Selected ISD-R application");
        
        // Return FCP (File Control Parameters) template
        // Simplified response for now
        uint8_t fcp[] = {
            0x6F, 0x10,  // FCP template
            0x84, 0x10,  // DF name (AID)
            0xA0, 0x00, 0x00, 0x05, 0x59, 0x10, 0x10, 0xFF,
            0xFF, 0xFF, 0xFF, 0x89, 0x00, 0x00, 0x01, 0x00
        };
        apdu_handler_format_response(resp, fcp, sizeof(fcp), SW_OK);
        return 0;
    }

    // For other selects, just return success
    apdu_handler_format_response(resp, NULL, 0, SW_OK);
    return 0;
}

static int handle_manage_channel(euicc_state_t *state, const apdu_cmd_t *apdu, 
                                 apdu_response_t *resp) {
    if (apdu->p1 == 0x00) {
        // Open channel
        int channel = euicc_state_open_channel(state, ISD_R_AID, sizeof(ISD_R_AID));
        if (channel < 0) {
            apdu_handler_format_response(resp, NULL, 0, SW_FUNC_NOT_SUPPORTED);
            return 0;
        }
        
        uint8_t channel_num = (uint8_t)channel;
        apdu_handler_format_response(resp, &channel_num, 1, SW_OK);
        return 0;
    } else if (apdu->p1 == 0x80) {
        // Close channel
        uint8_t channel_id = apdu->p2;
        euicc_state_close_channel(state, channel_id);
        apdu_handler_format_response(resp, NULL, 0, SW_OK);
        return 0;
    }

    apdu_handler_format_response(resp, NULL, 0, SW_WRONG_DATA);
    return 0;
}

static int handle_get_eid(euicc_state_t *state, apdu_response_t *resp) {
    // Return EID in BER-TLV format
    // BF3E [length] 5A [length] [EID]
    uint8_t response[32];
    uint8_t *p = response;
    
    *p++ = 0xBF;  // Context-specific tag
    *p++ = 0x3E;  // EID tag
    *p++ = 0x12;  // Length (18 bytes: 1 byte tag + 1 byte length + 16 bytes EID)
    *p++ = 0x5A;  // EID data tag
    *p++ = 0x10;  // EID length (16 bytes)
    memcpy(p, state->eid, 16);
    p += 16;
    
    apdu_handler_format_response(resp, response, p - response, SW_OK);
    return 0;
}

static int handle_get_profiles_info(euicc_state_t *state, apdu_response_t *resp) {
    // Return profile list in BER-TLV format
    // For now, return empty list
    // TODO: Encode actual profiles from state
    uint8_t response[] = {
        0xBF, 0x2D, 0x00  // GetProfilesInfoResponse (empty)
    };
    
    apdu_handler_format_response(resp, response, sizeof(response), SW_OK);
    return 0;
}

static int handle_es10c_get_data(euicc_state_t *state, const apdu_cmd_t *apdu,
                                 apdu_response_t *resp) {
    // ES10c commands use GET DATA with BER-TLV in data field
    LOG_DEBUG("ES10c GET DATA command");
    
    if (apdu->lc < 2) {
        apdu_handler_format_response(resp, NULL, 0, SW_WRONG_LENGTH);
        return 0;
    }
    
    // Parse BER-TLV tag from data
    uint8_t tag1 = apdu->data[0];
    uint8_t tag2 = apdu->data[1];
    
    // Check for GetEID command (BF3E)
    if (tag1 == 0xBF && tag2 == 0x3E) {
        LOG_DEBUG("ES10c: GetEID");
        return handle_get_eid(state, resp);
    }
    
    // Check for GetProfilesInfo (BF2D)
    if (tag1 == 0xBF && tag2 == 0x2D) {
        LOG_DEBUG("ES10c: GetProfilesInfo");
        return handle_get_profiles_info(state, resp);
    }
    
    LOG_DEBUG("Unknown ES10c command: %02X %02X", tag1, tag2);
    apdu_handler_format_response(resp, NULL, 0, SW_FUNC_NOT_SUPPORTED);
    return 0;
}

static int handle_es10c_store_data(euicc_state_t *state, const apdu_cmd_t *apdu,
                                   apdu_response_t *resp) {
    // ES10c write commands use STORE DATA
    LOG_DEBUG("ES10c STORE DATA command (not implemented)");
    
    // For now, just return success
    apdu_handler_format_response(resp, NULL, 0, SW_OK);
    return 0;
}

int apdu_handler_process(euicc_state_t *state, const uint8_t *cmd,
                        uint32_t cmd_len, apdu_response_t *resp) {
    apdu_cmd_t apdu;
    
    if (!parse_apdu(cmd, cmd_len, &apdu)) {
        LOG_ERROR("Failed to parse APDU");
        apdu_handler_format_response(resp, NULL, 0, SW_WRONG_LENGTH);
        return 0;
    }

    LOG_DEBUG("APDU: CLA=%02X INS=%02X P1=%02X P2=%02X Lc=%d",
              apdu.cla, apdu.ins, apdu.p1, apdu.p2, apdu.lc);

    // Check CLA byte
    uint8_t cla_channel = apdu.cla & 0x03;
    
    // Handle instructions
    switch (apdu.ins) {
        case INS_SELECT:
            return handle_select(state, &apdu, resp);
        
        case INS_MANAGE_CHANNEL:
            return handle_manage_channel(state, &apdu, resp);
        
        case INS_GET_DATA:  // ES10c read commands
            return handle_es10c_get_data(state, &apdu, resp);
        
        case INS_STORE_DATA:  // ES10c write commands
            return handle_es10c_store_data(state, &apdu, resp);
        
        case INS_GET_RESPONSE:
            // Return empty response for now
            apdu_handler_format_response(resp, NULL, 0, SW_OK);
            return 0;
        
        default:
            LOG_DEBUG("Unsupported instruction: 0x%02X", apdu.ins);
            apdu_handler_format_response(resp, NULL, 0, SW_INS_NOT_SUPPORTED);
            return 0;
    }
}

