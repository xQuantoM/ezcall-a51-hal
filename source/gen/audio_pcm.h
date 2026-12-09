#ifndef AUDIO_PCM_H
#define AUDIO_PCM_H

/* Reconstructed generated header (values inferred from mixer_paths.xml
 * pcmdai tags + on-device PCM ownership during calls):
 * playback_link=0 deep=1 low=2 jam=3 baseband=4 offload=5(compr) aux=15
 * capture_link=9 baseband_capture=10 call_rec=19(dump card1) callmic=21
 */

#include <limits.h>
#include <sys/ioctl.h>
#include <tinyalsa/asoundlib.h>
#include <tinycompress/tinycompress.h>
#include <sound/compress_params.h>
#include <sound/sounddev_abox.h>
#include <system/audio.h>

#ifndef DEFAULT_MEDIA_SAMPLING_RATE
#define DEFAULT_MEDIA_SAMPLING_RATE 48000
#endif
#ifndef PREDEFINED_DP_PLAYBACK_DURATION
#define PREDEFINED_DP_PLAYBACK_DURATION 20
#endif
#ifndef PREDEFINED_MMAP_CAPTURE_DURATION
#define PREDEFINED_MMAP_CAPTURE_DURATION 20
#endif
#define MMAP_PERIOD_SIZE 1024

static struct compr_config compr_config_offload_playback =
    { .fragment_size = 4096, .fragments = 4, .codec = NULL };

#define MAX_NUM_CAPTURE_SR 4
static int supported_capture_samplingrate[MAX_NUM_CAPTURE_SR] = { 8000, 16000, 32000, 48000 };
#define MAX_NUM_CAPTURE_CM 3
static audio_channel_mask_t supported_capture_channelmask[MAX_NUM_CAPTURE_CM] =
    { AUDIO_CHANNEL_IN_MONO, AUDIO_CHANNEL_IN_STEREO, AUDIO_CHANNEL_IN_FRONT_BACK };
#define MAX_NUM_CAPTURE_PF 3
static audio_format_t supported_capture_pcmformat[MAX_NUM_CAPTURE_PF] =
    { AUDIO_FORMAT_PCM_16_BIT, AUDIO_FORMAT_PCM_8_24_BIT, AUDIO_FORMAT_PCM_32_BIT };

#define MEDIA_1_CHANNEL 1
#define DEFAULT_MEDIA_CHANNELS 2
#define MEDIA_4_CHANNELS 4
#define MMAP_PERIOD_COUNT_MIN 1
#define MMAP_PERIOD_COUNT_MAX 32

int32_t proxy_get_last_format(void *proxy_stream);

static inline audio_format_t audio_format_from_pcm_format(int format)
{
    switch (format) {
        case PCM_FORMAT_S8:      return AUDIO_FORMAT_PCM_8_BIT;
        case PCM_FORMAT_S16_LE:  return AUDIO_FORMAT_PCM_16_BIT;
        case PCM_FORMAT_S24_LE:  return AUDIO_FORMAT_PCM_8_24_BIT;
        case PCM_FORMAT_S24_3LE: return AUDIO_FORMAT_PCM_24_BIT_PACKED;
        case PCM_FORMAT_S32_LE:  return AUDIO_FORMAT_PCM_32_BIT;
        default:                 return AUDIO_FORMAT_PCM_16_BIT;
    }
}

static inline int pcm_format_from_audio_format(audio_format_t format)
{
    switch (format) {
        case AUDIO_FORMAT_PCM_8_BIT:         return PCM_FORMAT_S8;
        case AUDIO_FORMAT_PCM_16_BIT:        return PCM_FORMAT_S16_LE;
        case AUDIO_FORMAT_PCM_8_24_BIT:      return PCM_FORMAT_S24_LE;
        case AUDIO_FORMAT_PCM_24_BIT_PACKED: return PCM_FORMAT_S24_3LE;
        case AUDIO_FORMAT_PCM_32_BIT:        return PCM_FORMAT_S32_LE;
        default:                             return PCM_FORMAT_S16_LE;
    }
}

#define PRIMARY_PLAYBACK_CARD   0
#define PRIMARY_PLAYBACK_DEVICE 0
#define DEEP_PLAYBACK_CARD      0
#define DEEP_PLAYBACK_DEVICE    1
#define LOW_PLAYBACK_CARD       0
#define LOW_PLAYBACK_DEVICE     2
#define FAST_PLAYBACK_CARD      0
#define FAST_PLAYBACK_DEVICE    2
#define MMAP_PLAYBACK_CARD      0
#define MMAP_PLAYBACK_DEVICE    0
#define JAM_PLAYBACK_CARD       0
#define JAM_PLAYBACK_DEVICE     3
#define OFFLOAD_PLAYBACK_CARD   0
#define OFFLOAD_PLAYBACK_DEVICE 5
#define AUX_PLAYBACK_CARD       0
#define AUX_PLAYBACK_DEVICE     15
#define DIRECT_PLAYBACK_CARD    0
#define DIRECT_PLAYBACK_DEVICE  0

#define PRIMARY_CAPTURE_CARD    0
#define PRIMARY_CAPTURE_DEVICE  9
#define LOW_CAPTURE_CARD        0
#define LOW_CAPTURE_DEVICE      9
#define MMAP_CAPTURE_CARD       0
#define MMAP_CAPTURE_DEVICE     9
#define CALL_RECORD_CARD        1
#define CALL_RECORD_DEVICE      19

#define VRX_PLAYBACK_CARD       0
#define VRX_PLAYBACK_DEVICE     4
#define VTX_CAPTURE_CARD        0
#define VTX_CAPTURE_DEVICE      10
#define VTX_REF_CAPTURE_CARD    0
#define VTX_REF_CAPTURE_DEVICE  11

#define FMRADIO_PLAYBACK_CARD   0
#define FMRADIO_PLAYBACK_DEVICE 0
#define FM_RECORD_CARD          0
#define FM_RECORD_DEVICE        0
#define VC_FMRADIO_CAPTURE_CARD 0
#define VC_FMRADIO_CAPTURE_DEVICE 0
#define MUTE_PLAYBACK_CARD      0
#define MUTE_PLAYBACK_DEVICE    0
#define MIXER_CARD              0
#define MIXER_CARD0             0
#define INCALL_MUSIC_PLAYBACK_CARD   0
#define INCALL_MUSIC_PLAYBACK_DEVICE 1
#define INCALL_DOWNLINK_CARD         0
#define INCALL_DOWNLINK_DEVICE       9
#define MEDIA_8_CHANNELS        8
#define PREDEFINED_REMOTE_MIC_DURATION 20

/* PCM configs matched to stock A51 libaudioproxy.so */
static struct pcm_config pcm_config_primary_playback =
    { .rate = 48000, .channels = 2, .period_size = 960, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 3840, .stop_threshold = 3840, .silence_threshold = 0 };
static struct pcm_config pcm_config_deep_playback =
    { .rate = 48000, .channels = 2, .period_size = 960, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 3840, .stop_threshold = 3840, .silence_threshold = 0 };
static struct pcm_config pcm_config_deep_playback_uhqa =
    { .rate = 192000, .channels = 2, .period_size = 4096, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_deep_playback_suhqa =
    { .rate = 384000, .channels = 2, .period_size = 8192, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_fast_playback =
    { .rate = 48000, .channels = 2, .period_size = 192, .period_count = 2,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 192, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_low_playback =
    { .rate = 48000, .channels = 2, .period_size = 96, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 96, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_mmap_playback =
    { .rate = 48000, .channels = 2, .period_size = 96, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 96, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_aux_playback =
    { .rate = 48000, .channels = 2, .period_size = 960, .period_count = 2,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 960, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_direct_playback =
    { .rate = 48000, .channels = 2, .period_size = 960, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 960, .stop_threshold = UINT_MAX, .silence_threshold = 0 };

static struct pcm_config pcm_config_primary_capture =
    { .rate = 48000, .channels = 2, .period_size = 960, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 960, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_low_capture =
    { .rate = 48000, .channels = 2, .period_size = 96, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 96, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_mmap_capture =
    { .rate = 48000, .channels = 2, .period_size = 96, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 96, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_call_record =
    { .rate = 32000, .channels = 2, .period_size = 2048, .period_count = 2,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 2048, .stop_threshold = UINT_MAX, .silence_threshold = 0 };

static struct pcm_config pcm_config_voicerx_playback =
    { .rate = 48000, .channels = 2, .period_size = 480, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 480, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_voicetx_capture =
    { .rate = 48000, .channels = 2, .period_size = 480, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 480, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_quad_mic_voicetx_capture =
    { .rate = 48000, .channels = 4, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_primary_quad_mic_capture =
    { .rate = 48000, .channels = 4, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_vc_quad_mic_capture =
    { .rate = 48000, .channels = 4, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };

static struct pcm_config pcm_config_fmradio_playback =
    { .rate = 48000, .channels = 2, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_fm_record =
    { .rate = 48000, .channels = 2, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_vc_fmradio_capture =
    { .rate = 48000, .channels = 2, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_mute_playback =
    { .rate = 48000, .channels = 2, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_spkamp_reference =
    { .rate = 48000, .channels = 2, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_usb_in_loopback =
    { .rate = 48000, .channels = 2, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };
static struct pcm_config pcm_config_incall_music =
    { .rate = 48000, .channels = 2, .period_size = 960, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 3840, .stop_threshold = 3840, .silence_threshold = 0 };
static struct pcm_config pcm_config_incall_downlink =
    { .rate = 48000, .channels = 2, .period_size = 960, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 960, .stop_threshold = UINT_MAX, .silence_threshold = 0 };
static struct pcm_config pcm_config_hotword_capture =
    { .rate = 48000, .channels = 1, .period_size = 1024, .period_count = 4,
      .format = PCM_FORMAT_S16_LE, .start_threshold = 0, .stop_threshold = 0, .silence_threshold = 0 };

#endif
