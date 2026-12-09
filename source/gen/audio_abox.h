#ifndef AUDIO_ABOX_H
#define AUDIO_ABOX_H
/* Reconstructed generated header: ABOX mixer control names + constants.
 * String values verified against on-device mixer dump where possible. */

#define MAX_MIXER_NAME_LEN   256
#define MAX_PCM_PATH_LEN     64
#define MAX_PATH_NAME_LEN    256
#define MAX_GAIN_PATH_NAME_LEN 256

typedef enum {
    MUTE_CONTROL = 0,
    TICKLE_CONTROL = 1,
} erap_trigger;

#define ABOX_TICKLE_CONTROL_NAME   "ABOX Tickle"
#define ABOX_TICKLE_ON             1
#define ABOX_AUDIOMODE_CONTROL_NAME "ABOX Audio Mode"
#define ABOX_SAMPLE_RATE_MIXER_NAME "ABOX Sampling Rate Mixer"
#define ABOX_BIT_WIDTH_MIXER_NAME   "ABOX Bit Width Mixer"
#define ABOX_CHANNELS_MIXER_NAME    "ABOX Channels Mixer"
#define ABOX_SAMPLE_RATE_WDMA3_NAME "ABOX Sampling Rate Inmux3"
#define ABOX_BIT_WIDTH_WDMA3_NAME   "ABOX Bit Width Inmux3"
#define ABOX_PERIOD_SIZE_WDMA3_NAME "ABOX Period Size Inmux3"
#define ABOX_CHANNELS_WDMA3_NAME    "ABOX Channels Inmux3"
#define ABOX_DNN_CONTROL_NAME       "ABOX DNN"

#define ABOX_SUPPORTED_MAX_CHANNELS 8
#define ABOX_UNSUPPORTED_CHANNELS   6
#define ABOX_CALL_PATH_PARAM        "ABOX Call Path Param"
#define ABOX_DUMP_LIMIT             10

#define SYSFS_PREFIX      "/sys/"
#define ABOX_DEV          "devices/platform/14a00000.abox/"
#define ABOX_DEBUG        "calliope_debug"
#define ABOX_GPR          "gpr"
#define ABOX_DUMP         "_dump"
#define ABOX_SRAM         "sram"
#define ABOX_DRAM         "dram"
#define ABOX_PRIV         "priv"
#define ABOX_SLOG         "slog"
#define CALLIOPE_DBG_PATH "/data/local/tmp/"
#define CALLIOPE_LOG      "calliope_log"
#define ABOX_REGMAP_PATH  "/proc/asound/card0/"
#define ABOX_REG_FILE     "codec#0"

#define ABOX_DEBUG_LEVEL_LOW_VALUE  0
#define ABOX_DEBUG_LEVEL_MID_VALUE  1
#define ABOX_DEBUG_LEVEL_HIGH_VALUE 2
#define DEBUG_LEVEL_SYSTEM_PROPERTY "vendor.audio.debug.level"
#define SYSTEM_DEBUG_LEVEL_LOW_VALUE "low"
#define SYSTEM_DEBUG_LEVEL_MID_VALUE "mid"

typedef enum {
    UPSCALE_NONE = 0,
    UPSCALE_48K_16B,
    UPSCALE_48K_24B,
    UPSCALE_192K_24B,
    UPSCALE_384K_24B,
} upscale_type;

#endif
