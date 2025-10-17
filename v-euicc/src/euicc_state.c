#include "euicc_state.h"
#include "logger.h"
#include <string.h>
#include <stdio.h>

void euicc_state_init(euicc_state_t *state) {
    memset(state, 0, sizeof(euicc_state_t));
    
    // Initialize with a sample EID
    const uint8_t sample_eid[16] = {
        0x89, 0x04, 0x49, 0x30, 0x00, 0x10, 0x12, 0x34,
        0x56, 0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90
    };
    memcpy(state->eid, sample_eid, sizeof(sample_eid));
    
    state->num_profiles = 0;
    
    LOG_INFO("eUICC state initialized");
}

int euicc_state_open_channel(euicc_state_t *state, const uint8_t *aid, uint8_t aid_len) {
    // Find free channel (channels 1-3, channel 0 is basic channel)
    for (int i = 1; i < MAX_CHANNELS; i++) {
        if (!state->channels[i].open) {
            state->channels[i].open = true;
            state->channels[i].channel_id = i;
            memcpy(state->channels[i].aid, aid, aid_len);
            state->channels[i].aid_len = aid_len;
            
            LOG_DEBUG("Opened logical channel %d", i);
            return i;
        }
    }
    
    LOG_ERROR("No free logical channels available");
    return -1;
}

void euicc_state_close_channel(euicc_state_t *state, uint8_t channel_id) {
    if (channel_id > 0 && channel_id < MAX_CHANNELS) {
        state->channels[channel_id].open = false;
        memset(&state->channels[channel_id], 0, sizeof(channel_t));
        LOG_DEBUG("Closed logical channel %d", channel_id);
    }
}

channel_t *euicc_state_get_channel(euicc_state_t *state, uint8_t channel_id) {
    if (channel_id >= MAX_CHANNELS || !state->channels[channel_id].open) {
        return NULL;
    }
    return &state->channels[channel_id];
}

int euicc_state_add_profile(euicc_state_t *state, const uint8_t *iccid,
                            const char *nickname, bool enabled) {
    if (state->num_profiles >= MAX_PROFILES) {
        LOG_ERROR("Maximum number of profiles reached");
        return -1;
    }
    
    // Find free slot
    for (int i = 0; i < MAX_PROFILES; i++) {
        if (!state->profiles[i].in_use) {
            state->profiles[i].in_use = true;
            memcpy(state->profiles[i].iccid, iccid, ICCID_LEN);
            state->profiles[i].state = enabled ? PROFILE_STATE_ENABLED : PROFILE_STATE_DISABLED;
            strncpy(state->profiles[i].nickname, nickname, sizeof(state->profiles[i].nickname) - 1);
            strncpy(state->profiles[i].service_provider, "Test Provider", 
                   sizeof(state->profiles[i].service_provider) - 1);
            state->num_profiles++;
            
            LOG_INFO("Added profile: %s (enabled: %d)", nickname, enabled);
            return 0;
        }
    }
    
    return -1;
}

profile_t *euicc_state_get_profile(euicc_state_t *state, const uint8_t *iccid) {
    for (int i = 0; i < MAX_PROFILES; i++) {
        if (state->profiles[i].in_use && 
            memcmp(state->profiles[i].iccid, iccid, ICCID_LEN) == 0) {
            return &state->profiles[i];
        }
    }
    return NULL;
}

int euicc_state_enable_profile(euicc_state_t *state, const uint8_t *iccid) {
    profile_t *profile = euicc_state_get_profile(state, iccid);
    if (!profile) {
        LOG_ERROR("Profile not found for enable");
        return -1;
    }
    
    // Disable all other profiles (only one can be enabled)
    for (int i = 0; i < MAX_PROFILES; i++) {
        if (state->profiles[i].in_use) {
            state->profiles[i].state = PROFILE_STATE_DISABLED;
        }
    }
    
    // Enable this profile
    profile->state = PROFILE_STATE_ENABLED;
    LOG_INFO("Enabled profile: %s", profile->nickname);
    return 0;
}

int euicc_state_disable_profile(euicc_state_t *state, const uint8_t *iccid) {
    profile_t *profile = euicc_state_get_profile(state, iccid);
    if (!profile) {
        LOG_ERROR("Profile not found for disable");
        return -1;
    }
    
    profile->state = PROFILE_STATE_DISABLED;
    LOG_INFO("Disabled profile: %s", profile->nickname);
    return 0;
}

int euicc_state_delete_profile(euicc_state_t *state, const uint8_t *iccid) {
    profile_t *profile = euicc_state_get_profile(state, iccid);
    if (!profile) {
        LOG_ERROR("Profile not found for delete");
        return -1;
    }
    
    LOG_INFO("Deleted profile: %s", profile->nickname);
    memset(profile, 0, sizeof(profile_t));
    state->num_profiles--;
    return 0;
}


