#
# project local config options, override the global config options
#

# ----------------------------------------------------------------------------
# override global config options
# ----------------------------------------------------------------------------
# enable/disable XIP, default to y
export __CONFIG_XIP := y

# enable/disable OTA, default to n
export __CONFIG_OTA := y
export __CONFIG_PSRAM := y
export __CONFIG_XPLAYER := y
export __CONFIG_WLAN_STA := y
export __CONFIG_WLAN_AP := y
# enable/disable equalizer function
export __CONFIG_SUPPORT_EQ := y

# evs psram config
export __CONFIG_PSRAM_EVS := y

# ota policy, choose ota mode
# - 0x00: ping-pong mode
# - 0x01: image compression mode
# choose ota mode, default to 0x00
export __CONFIG_OTA_POLICY := 0x00


