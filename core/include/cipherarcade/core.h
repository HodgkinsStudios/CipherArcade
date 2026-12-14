#ifndef CIPHERARCADE_CORE_H
#define CIPHERARCADE_CORE_H
#include <stddef.h>
#include <stdint.h>
#include <cipherarcade/export.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ABI 1: opaque ownership, fixed-width control values, borrowed output views. */
#define CA_ABI_VERSION 1u
typedef struct ca_machine ca_machine;
typedef enum ca_result { CA_OK=0, CA_ERROR=1, CA_INVALID_ARGUMENT=2, CA_NOT_LOADED=3 } ca_result;
typedef enum ca_action { CA_UP=0, CA_DOWN=1, CA_LEFT=2, CA_RIGHT=3, CA_FIRE=4, CA_COIN=5, CA_START=6, CA_FIRE2=7, CA_FIRE3=8 } ca_action;
typedef struct ca_controls {
    uint32_t buttons; /* bit (1u << ca_action) */
    int32_t steering_valid, accelerator_valid, brake_valid;
    int32_t steering, accelerator, brake, mouse_x, mouse_y; /* axes -32767..32767; relative mouse counts */
    uint8_t service;
} ca_controls;
typedef struct ca_video {
    const uint32_t* pixels; /* native uint32_t 0x00RRGGBB / ignore upper byte */
    size_t pixel_count;
    int32_t width, height; /* actual pixel dimensions, tightly packed */
    int32_t display_width, display_height; /* display aspect ratio */
    double refresh_hz;
} ca_video;
typedef struct ca_audio {
    const int16_t* samples; /* interleaved signed 16-bit PCM */
    size_t sample_count; /* scalar samples, not sample frames */
    int32_t sample_rate, channels;
} ca_audio;
CA_API uint32_t ca_abi_version(void);
CA_API const char* ca_core_version(void);
CA_API size_t ca_game_count(void);
CA_API const char* ca_game_id(size_t index);
CA_API const char* ca_game_name(size_t index);
/* Returned label valid until next ca_action_name on this thread. */
CA_API const char* ca_action_name(const char* game_id, unsigned action);
CA_API ca_machine* ca_create(void);
CA_API void ca_destroy(ca_machine* machine);
/* Last error on handle, valid until next mutating operation. NULL handle returns a static message. */
CA_API const char* ca_last_error(const ca_machine* machine);
/* Transactional load: verifies entire ROM set, optionally requires a particular ID. */
CA_API ca_result ca_load(ca_machine* machine, const char* path, const char* expected_game_id);
/* Verify without replacing the current machine; ID is library-owned. */
CA_API ca_result ca_identify(ca_machine* machine, const char* path, const char** game_id);
CA_API void ca_unload(ca_machine* machine);
CA_API const char* ca_loaded_game_id(const ca_machine* machine);
CA_API ca_result ca_reset(ca_machine* machine);
/* Two controls (P1/P2), NULL releases all. Submit once per frame; mouse deltas are relative. */
CA_API ca_result ca_set_input(ca_machine* machine, const ca_controls players[2]);
/* Advance one hardware frame; PCM view holds this step's drained samples. */
CA_API ca_result ca_step(ca_machine* machine);
CA_API ca_result ca_get_video(const ca_machine* machine, ca_video* out);
CA_API ca_result ca_get_audio(const ca_machine* machine, ca_audio* out);
CA_API int ca_has_persistence(const ca_machine* machine);
CA_API ca_result ca_load_persistent(ca_machine* machine, const char* path);
CA_API ca_result ca_save_persistent(ca_machine* machine, const char* path);
#ifdef __cplusplus
}
#endif
#endif
