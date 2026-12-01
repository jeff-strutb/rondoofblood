/*
 * psg.c: the PSG's six voices as the sound driver sets them (audio thread).
 *
 * The original wrote the chip's registers: a voice's control (on, level), its balance, its period, its noise, its
 * waveform, and the chip's main volume and modulation. Here each is a call on a voice of NativePCE (api.md 6.3). A
 * voice's level and balance are separate writes that the engine takes together, so each voice keeps the two last
 * given, as the chip's registers kept them.
 */
#include "audio/driver.h"

typedef struct VoiceState {
    uint8_t level;                      /* 0: the voice is off */
    uint8_t balance;                    /* left in the high four bits, right in the low four */
} VoiceState;

static VoiceState voices[PSG_CHANNELS];

#define NOISE_VOICES_FIRST 4            /* only the chip's last two voices have noise */
#define MAIN_VOLUME_FULL 15

static void apply(unsigned voice)
{
    const VoiceState *s = &voices[voice];

    npce_psg_mode(voice, s->level != 0 ? NPCE_PSG_WAVE : NPCE_PSG_OFF);
    npce_psg_volume(voice, s->level, (uint8_t)(s->balance >> 4), (uint8_t)(s->balance & 0x0F));
}

/*
 * @routine 004E:6E5 SoundSetControl
 * WHAT IT DOES: Sets a PSG voice's volume, on when not 0 (the volume half of what the driver's SoundSetControl does;
 * the balance by the channel's pan is psg_set_balance, called by channel.c).
 */
void psg_set_level(unsigned voice, uint8_t level)
{
    voices[voice].level = level;
    apply(voice);
}

void psg_set_balance(unsigned voice, uint8_t balance)
{
    voices[voice].balance = balance;
    apply(voice);
}

/*
 * @routine 004E:635 SoundSilenceChannel
 * WHAT IT DOES: Turns a PSG voice off and clears its balance (the voice half of SoundSilenceChannel; the channel's
 * envelope is channel.c's).
 */
void voice_silence(unsigned voice)
{
    voices[voice].level = 0;
    voices[voice].balance = 0;
    apply(voice);
}

void psg_set_period(unsigned voice, uint16_t period)
{
    npce_psg_period(voice, period);
}

void psg_noise(unsigned voice, bool on, uint8_t rate)
{
    if (voice >= NOISE_VOICES_FIRST)
        npce_psg_noise(voice, on, rate);
}

/*
 * @routine 004E:654 SoundLoadWave
 * WHAT IT DOES: Gives a PSG voice a waveform: the voice off and its balance cleared, then the waveform's 32 steps.
 */
void psg_load_wave(unsigned voice, uint8_t wave)
{
    uint8_t steps[32];

    voices[voice].level = 0;
    voices[voice].balance = 0;
    apply(voice);
    wave_steps(wave, steps);
    npce_psg_wave(voice, steps);
}

/*
 * @routine 004E:614 SoundSilenceAll
 * @routine 004E:627 SoundVolumeFull
 * WHAT IT DOES: The chip's main volume: full up or turned down, left and right (SoundSilenceAll turns it down after
 * its voices; SoundVolumeFull turns it up).
 */
void psg_main_volume(bool full)
{
    uint8_t level = full ? MAIN_VOLUME_FULL : 0;

    npce_psg_balance(level, level);
}

/*
 * @routine 0053:233 SoundInit
 * @routine 0053:25A SoundDriverStopAll
 * WHAT IT DOES: Turns the chip's modulation off.
 */
void psg_lfo_off(void)
{
    npce_psg_lfo(0, 0, 0);
}
