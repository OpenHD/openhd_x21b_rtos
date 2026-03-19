/**
  * Copyright (c) 2019 Fuzhou Rockchip Electronics Co., Ltd
  *
  * SPDX-License-Identifier: Apache-2.0
  ******************************************************************************
  * @file    tinyplay.c
  * @author  sugar zhang
  * @version V0.1
  * @date    6-8-2019
  * @brief   tinyplay for rksoc
  *
  ******************************************************************************
  */

#include <rtdevice.h>
#include <rtthread.h>
#include <math.h>

#ifdef RT_USING_COMMON_TEST_AUDIO

#include "rk_audio.h"
#include "drv_heap.h"
#include "hal_base.h"

#ifdef RT_USING_DRIVER_AUDIO_PCM_PLUGIN_SOFTVOL
#include "pcm_plugin_provider.h"

static uint16_t vol_l = 100, vol_r = 100;
#endif

#define ID_RIFF 0x46464952
#define ID_WAVE 0x45564157
#define ID_FMT  0x20746d66
#define ID_DATA 0x61746164

#define TWO_PI (2.0 * 3.14159265358979323846)

struct riff_wave_header
{
    uint32_t riff_id;
    uint32_t riff_sz;
    uint32_t wave_id;
};

struct chunk_header
{
    uint32_t id;
    uint32_t sz;
};

struct chunk_fmt
{
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
};

struct playback_config
{
    FILE *file;
    struct rt_device *card;
    uint32_t rate;
    uint32_t channels;
    uint32_t bits;
    uint32_t period_size;
    uint32_t period_count;
    uint32_t total_frames;
    rt_bool_t generate_tone;
    char gen_mode[16];  /* Generation mode: "sine", "inc", "channel" */
};

/* Generate 1kHz sine wave data */
static void generate_sine_wave(void *buffer, size_t frames,
                               uint32_t channels, uint32_t rate, uint32_t bits,
                               double *phase)
{
    double phase_step = 1000.0 * TWO_PI / rate; /* 1kHz sine wave */

    if (bits == 16)
    {
        int16_t *buf = (int16_t *)buffer;
        double amplitude = 0.8 * 32767.0; /* 80% amplitude to avoid clipping */

        for (size_t i = 0; i < frames; i++)
        {
            int16_t sample = (int16_t)(sin(*phase) * amplitude);
            for (uint32_t c = 0; c < channels; c++)
            {
                *buf++ = sample;
            }
            *phase += phase_step;
            if (*phase >= TWO_PI)
            {
                *phase -= TWO_PI;
            }
        }
    }
    else if (bits == 32)
    {
        int32_t *buf = (int32_t *)buffer;
        double amplitude = 0.8 * 2147483647.0; /* 80% amplitude */

        for (size_t i = 0; i < frames; i++)
        {
            int32_t sample = (int32_t)(sin(*phase) * amplitude);
            for (uint32_t c = 0; c < channels; c++)
            {
                *buf++ = sample;
            }
            *phase += phase_step;
            if (*phase >= TWO_PI)
            {
                *phase -= TWO_PI;
            }
        }
    }
    else
    {
        /* Unsupported bit depth, mute */
        memset(buffer, 0, frames * channels * (bits / 8));
    }
}

/* Generate monotonic increasing sequence */
static void generate_inc_sequence(void *buffer, size_t frames,
                                  uint32_t channels, uint32_t bits,
                                  uint32_t *counter)
{
    if (bits == 16)
    {
        int16_t *buf = (int16_t *)buffer;
        for (size_t i = 0; i < frames; i++)
        {
            int16_t value = (*counter)++ & 0xFFFF;
            for (uint32_t c = 0; c < channels; c++)
            {
                *buf++ = value;
            }
        }
    }
    else if (bits == 32)
    {
        int32_t *buf = (int32_t *)buffer;
        for (size_t i = 0; i < frames; i++)
        {
            int32_t value = (*counter)++;
            for (uint32_t c = 0; c < channels; c++)
            {
                *buf++ = value;
            }
        }
    }
    else
    {
        memset(buffer, 0, frames * channels * (bits / 8));
    }
}

/*
 * MSB check
 * channel id
 * as much as more 0/1 stress
 */
#define PATTERN16(x)    (0xab00 | (x))
#define PATTERN32(x)    (0xabcabc00 | (x))

/* Generate channel sequence pattern */
static void generate_channel_sequence(void *buffer, size_t frames,
                                      uint32_t channels, uint32_t bits)
{
    if (bits == 16)
    {
        int16_t *buf = (int16_t *)buffer;
        for (size_t i = 0; i < frames; i++)
        {
            for (uint32_t c = 0; c < channels; c++)
            {
                /* Pattern: ch0=0xab01, ch1=0xab02, etc. */
                *buf++ = PATTERN16(c + 1);
            }
        }
    }
    else if (bits == 32)
    {
        int32_t *buf = (int32_t *)buffer;
        for (size_t i = 0; i < frames; i++)
        {
            for (uint32_t c = 0; c < channels; c++)
            {
                /* Pattern: ch0=0xabcabc01, ch1=0xabcabc02, etc. */
                *buf++ = PATTERN32(c + 1);
            }
        }
    }
    else
    {
        memset(buffer, 0, frames * channels * (bits / 8));
    }
}

static void play_sample(FILE *file, struct rt_device *card, uint32_t channels,
                        uint32_t rate, uint32_t bits, uint32_t period_size,
                        uint32_t period_count, uint32_t total_frames, rt_bool_t generate_tone,
                        const char *gen_mode)
{
    struct AUDIO_PARAMS param;
    struct audio_buf abuf;
    rt_err_t ret;
    char *buffer;
    uint32_t size, count;
    double phase = 0.0; /* Sine wave phase */
    uint32_t counter = 0; /* Counter for increasing sequence */

#ifdef RT_USING_DRIVER_AUDIO_PCM_PLUGIN_SOFTVOL
    snd_softvol_t softvol, softvol2;
    snd_pcm_type_t type = SND_PCM_TYPE_SOFTVOL;
#endif

    ret = rt_device_open(card, RT_DEVICE_OFLAG_WRONLY);
    if (ret < 0)
    {
        rt_kprintf("Failed to open %s, err: %d\n", card->parent.name, ret);
        return;
    }

    abuf.period_size = period_size;
    abuf.buf_size = period_size * period_count;
    size = abuf.buf_size * channels * (bits >> 3); /* frames to bytes */
    abuf.buf = rt_malloc_uncache(size);
    if (!abuf.buf)
    {
        rt_kprintf("Buffer alloc failed!\n");
        return;
    }

    memset(&param, 0, sizeof(struct AUDIO_PARAMS));
    param.channels = channels;
    param.sampleRate = rate;
    param.sampleBits = bits;

    ret = rt_device_control(card, RK_AUDIO_CTL_HW_PARAMS, &param);
    RT_ASSERT(ret == RT_EOK);

    ret = rt_device_control(card, RK_AUDIO_CTL_PCM_PREPARE, &abuf);
    RT_ASSERT(ret == RT_EOK);

#ifdef RT_USING_DRIVER_AUDIO_PCM_PLUGIN_SOFTVOL
    ret = rt_device_control(card, RK_AUDIO_CTL_PLUGIN_PREPARE, (void *)type);
    RT_ASSERT(ret == RT_EOK);

    ret = rt_device_control(card, RK_AUDIO_CTL_PLUGIN_HW, &param);
    RT_ASSERT(ret == RT_EOK);

    softvol.vol_l = vol_l;
    softvol.vol_r = vol_r;
    rt_kprintf("Set softvol: %d, %d\n", vol_l, vol_r);
    ret = rt_device_control(card, RK_AUDIO_CTL_PLUGIN_SET_SOFTVOL, &softvol);
    RT_ASSERT(ret == RT_EOK);

    ret = rt_device_control(card, RK_AUDIO_CTL_PLUGIN_GET_SOFTVOL, &softvol2);
    RT_ASSERT(ret == RT_EOK);
    rt_kprintf("Get softvol2: %d, %d\n", softvol2.vol_l, softvol2.vol_r);
#endif

    size = abuf.period_size * channels * (bits >> 3);
    buffer = rt_malloc(size);
    if (!buffer)
    {
        rt_kprintf("Unable to allocate %d bytes\n", size);
        rt_device_close(card);
        return;
    }

    if (generate_tone)
    {
        rt_kprintf("Playing %s mode: %lu ch, %lu hz, %lu bit, %lu seconds\n",
                   gen_mode, channels, rate, bits, total_frames / rate);
    }
    else
    {
        rt_kprintf("Playing sample: %lu ch, %lu hz, %lu bit, %lu seconds\n",
                   channels, rate, bits, total_frames / rate);
    }

    count = total_frames / period_size;
    while (count)
    {
        if (generate_tone)
        {
            if (strcmp(gen_mode, "inc") == 0)
            {
                generate_inc_sequence(buffer, abuf.period_size, channels, bits, &counter);
            }
            else if (strcmp(gen_mode, "channel") == 0)
            {
                generate_channel_sequence(buffer, abuf.period_size, channels, bits);
            }
            else /* Default to sine wave */
            {
                generate_sine_wave(buffer, abuf.period_size, channels, rate, bits, &phase);
            }
        }
        else
        {
            if (fread(buffer, 1, size, file) <= 0)
            {
                break;
            }
        }

        if (!rt_device_write(card, 0, buffer, abuf.period_size))
        {
            rt_kprintf("Error playing sample\n");
            break;
        }
        count--;
    }

#ifdef RT_USING_DRIVER_AUDIO_PCM_PLUGIN_SOFTVOL
    ret = rt_device_control(card, RK_AUDIO_CTL_PLUGIN_RELEASE, (void *)type);
    RT_ASSERT(ret == RT_EOK);
#endif
    ret = rt_device_control(card, RK_AUDIO_CTL_STOP, NULL);
    RT_ASSERT(ret == RT_EOK);
    ret = rt_device_control(card, RK_AUDIO_CTL_PCM_RELEASE, NULL);
    RT_ASSERT(ret == RT_EOK);

    rt_free(buffer);
    rt_free_uncache(abuf.buf);
    rt_device_close(card);
}

static void do_tinyplay(void *arg)
{
    struct playback_config *config = arg;
    FILE *file = config->file;
    uint32_t tick_s, tick_e, elapsed;

    tick_s = rt_tick_get();
    play_sample(file, config->card, config->channels, config->rate,
                config->bits, config->period_size, config->period_count,
                config->total_frames, config->generate_tone, config->gen_mode);
    tick_e = rt_tick_get();
    elapsed = (tick_e - tick_s) * 1000 / RT_TICK_PER_SECOND;

    if (file)
    {
        fclose(file);
    }
    rt_free(config);

    rt_kprintf("Playback done (%d ms elapsed)\n", elapsed);
}

static int tinyplay(int argc, char **argv)
{
    struct playback_config *config;
    struct riff_wave_header riff_wave_header;
    struct chunk_header chunk_header;
    struct chunk_fmt chunk_fmt;
    rt_thread_t tid = RT_NULL;
    uint32_t timeout = UINT32_MAX;
    int more_chunks = 1;
    char card[RT_NAME_MAX] = {0};
    char *filename;
    FILE *file = NULL;
    rt_bool_t generate_tone = RT_FALSE;
    char gen_mode[16] = "sine"; /* Default to sine wave */

    if (argc < 2)
    {
        rt_kprintf("Usage: %s file.wav [-D card] [-p period_size]"
                   " [-n n_periods] [-t seconds]\n", argv[0]);
        rt_kprintf("       %s 1k [-r rate] [-c channels] [-b bits]"
                   " [-D card] [-p period_size] [-n n_periods] [-t seconds]\n", argv[0]);
        rt_kprintf("       %s inc [-r rate] [-c channels] [-b bits]"
                   " [-D card] [-p period_size] [-n n_periods] [-t seconds]\n", argv[0]);
        rt_kprintf("       %s channel [-r rate] [-c channels] [-b bits]"
                   " [-D card] [-p period_size] [-n n_periods] [-t seconds]\n", argv[0]);
        return 1;
    }

    /* default */
    chunk_fmt.sample_rate = 48000;
    chunk_fmt.num_channels = 2;
    chunk_fmt.bits_per_sample = 16;

    /* Check for test tone generation commands */
    if (strcmp(argv[1], "1k") == 0)
    {
        generate_tone = RT_TRUE;
        rt_strncpy(gen_mode, "sine", sizeof(gen_mode));
    }
    else if (strcmp(argv[1], "inc") == 0)
    {
        generate_tone = RT_TRUE;
        rt_strncpy(gen_mode, "inc", sizeof(gen_mode));
    }
    else if (strcmp(argv[1], "channel") == 0)
    {
        generate_tone = RT_TRUE;
        rt_strncpy(gen_mode, "channel", sizeof(gen_mode));
    }
    else
    {
        filename = argv[1];
        file = fopen(filename, "rb");
        if (!file)
        {
            rt_kprintf("Unable to open file '%s'\n", filename);
            return 1;
        }

        fread(&riff_wave_header, sizeof(riff_wave_header), 1, file);
        if ((riff_wave_header.riff_id != ID_RIFF) ||
                (riff_wave_header.wave_id != ID_WAVE))
        {
            rt_kprintf("Error: '%s' is not a riff/wave file\n", filename);
            fclose(file);
            return 1;
        }

        do
        {
            fread(&chunk_header, sizeof(chunk_header), 1, file);

            switch (chunk_header.id)
            {
            case ID_FMT:
                fread(&chunk_fmt, sizeof(chunk_fmt), 1, file);
                /* If the format header is larger, skip the rest */
                if (chunk_header.sz > sizeof(chunk_fmt))
                    fseek(file, chunk_header.sz - sizeof(chunk_fmt), SEEK_CUR);
                break;
            case ID_DATA:
                /* Stop looking for chunks */
                more_chunks = 0;
                break;
            default:
                /* Unknown chunk, skip bytes */
                fseek(file, chunk_header.sz, SEEK_CUR);
            }
        }
        while (more_chunks);
    }

    config = rt_calloc(1, sizeof(*config));
    if (!config)
    {
        if (file) fclose(file);
        return 1;
    }

    config->file = file;
    config->rate = chunk_fmt.sample_rate;
    config->bits = chunk_fmt.bits_per_sample;
    config->channels = chunk_fmt.num_channels;
    config->period_size = 1024;
    config->period_count = 4;
    config->generate_tone = generate_tone;
    rt_strncpy(config->gen_mode, gen_mode, sizeof(config->gen_mode));

    /* parse command line arguments */
    argv += 2;
    argc -= 2;
    while (argc)
    {
        if (strcmp(*argv, "-t") == 0)
        {
            argv++;
            argc--;
            if (*argv)
                timeout = atoi(*argv) * config->rate;
        }
        else if (strcmp(*argv, "-p") == 0)
        {
            argv++;
            argc--;
            if (*argv)
                config->period_size = atoi(*argv);
        }
        else if (strcmp(*argv, "-n") == 0)
        {
            argv++;
            argc--;
            if (*argv)
                config->period_count = atoi(*argv);
        }
        else if (strcmp(*argv, "-D") == 0)
        {
            argv++;
            argc--;
            if (*argv)
                rt_strncpy(card, *argv, RT_NAME_MAX);
        }
#ifdef RT_USING_DRIVER_AUDIO_PCM_PLUGIN_SOFTVOL
        else if (strcmp(*argv, "-L") == 0)
        {
            argv++;
            argc--;
            if (*argv)
                vol_l = atoi(*argv);
        }
        else if (strcmp(*argv, "-R") == 0)
        {
            argv++;
            argc--;
            if (*argv)
                vol_r = atoi(*argv);
        }
#endif
        else if (generate_tone && strcmp(*argv, "-r") == 0)
        {
            argv++;
            argc--;
            if (*argv)
            {
                config->rate = atoi(*argv);
            }
        }
        else if (generate_tone && strcmp(*argv, "-c") == 0)
        {
            argv++;
            argc--;
            if (*argv)
            {
                config->channels = atoi(*argv);
            }
        }
        else if (generate_tone && strcmp(*argv, "-b") == 0)
        {
            argv++;
            argc--;
            if (*argv)
            {
                config->bits = atoi(*argv);
            }
        }
        else
        {
            rt_kprintf("Unknown option: %s\n", *argv);
        }

        argv++;
        argc--;
    }

    config->card = rt_device_find(card);
    if (!config->card)
    {
        rt_kprintf("Can't find sound device: %s\n", card);
        goto err;
    }

    if (timeout == UINT32_MAX)
    {
        config->total_frames = 10 * config->rate;
    }
    else
    {
        config->total_frames = timeout;
    }

    tid = rt_thread_create("tinyplay", do_tinyplay, config, 4096, RT_THREAD_PRIORITY_MAX / 2, 10);

    if (tid)
        rt_thread_startup(tid);

    return 0;

err:
    if (file)
        fclose(file);
    rt_free(config);
    return 1;
}

#ifdef RT_USING_FINSH
#include <finsh.h>
MSH_CMD_EXPORT(tinyplay, play wav file or generate test tones);
#endif

#endif
