#pragma once

#include <stdint.h>
#include <stdbool.h>

#define MAX_PROFILES 16
#define MAX_CHANNELS 4
#define ICCID_LEN 10

/**
 * Profile state management for virtual eUICC
 */

typedef enum {
    PROFILE_STATE_DISABLED = 0,
    PROFILE_STATE_ENABLED = 1
} profile_state_t;

typedef struct {
    bool in_use;
    uint8_t iccid[ICCID_LEN];
    profile_state_t state;
    char nickname[64];
    char service_provider[64];
} profile_t;

typedef struct {
    bool open;
    uint8_t channel_id;
    uint8_t aid[16];
    uint8_t aid_len;
} channel_t;

typedef struct {
    profile_t profiles[MAX_PROFILES];
    channel_t channels[MAX_CHANNELS];
    uint8_t eid[16];
    int num_profiles;
} euicc_state_t;

/**
 * Initialize eUICC state
 * 
 * @param state State structure to initialize
 */
void euicc_state_init(euicc_state_t *state);

/**
 * Open a logical channel
 * 
 * @param state eUICC state
 * @param aid Application ID
 * @param aid_len Length of AID
 * @return Channel ID (1-3) or -1 on error
 */
int euicc_state_open_channel(euicc_state_t *state, const uint8_t *aid, uint8_t aid_len);

/**
 * Close a logical channel
 * 
 * @param state eUICC state
 * @param channel_id Channel ID to close
 */
void euicc_state_close_channel(euicc_state_t *state, uint8_t channel_id);

/**
 * Get channel info
 * 
 * @param state eUICC state
 * @param channel_id Channel ID
 * @return Channel pointer or NULL if not open
 */
channel_t *euicc_state_get_channel(euicc_state_t *state, uint8_t channel_id);

/**
 * Add a test profile (for initial testing)
 * 
 * @param state eUICC state
 * @param iccid Profile ICCID
 * @param nickname Profile nickname
 * @param enabled Whether profile is enabled
 * @return 0 on success, -1 on error
 */
int euicc_state_add_profile(euicc_state_t *state, const uint8_t *iccid, 
                            const char *nickname, bool enabled);

/**
 * Get profile by ICCID
 * 
 * @param state eUICC state
 * @param iccid ICCID to search for
 * @return Profile pointer or NULL if not found
 */
profile_t *euicc_state_get_profile(euicc_state_t *state, const uint8_t *iccid);

/**
 * Enable a profile (disables all others)
 * 
 * @param state eUICC state
 * @param iccid ICCID of profile to enable
 * @return 0 on success, -1 on error
 */
int euicc_state_enable_profile(euicc_state_t *state, const uint8_t *iccid);

/**
 * Disable a profile
 * 
 * @param state eUICC state
 * @param iccid ICCID of profile to disable
 * @return 0 on success, -1 on error
 */
int euicc_state_disable_profile(euicc_state_t *state, const uint8_t *iccid);

/**
 * Delete a profile
 * 
 * @param state eUICC state
 * @param iccid ICCID of profile to delete
 * @return 0 on success, -1 on error
 */
int euicc_state_delete_profile(euicc_state_t *state, const uint8_t *iccid);


