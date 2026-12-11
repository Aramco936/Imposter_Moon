#include <math.h>
#include <stdlib.h>
#include "raylib.h"
#include "audio.h"

#define SAMPLE_RATE 44100

static Sound s_laser;
static Sound s_potente;
static Sound s_aro;
static Sound s_explosion;
static Sound s_dano;
static int   iniciado = 0;

/* Crea una onda PCM mono de 16 bits lista para llenar */
static Wave crear_wave(float duracion, int *total_muestras)
{
    int n = (int)(SAMPLE_RATE * duracion);
    short *datos = (short *)MemAlloc(n * sizeof(short));
    *total_muestras = n;

    Wave w = {
        .frameCount = (unsigned int)n,
        .sampleRate = SAMPLE_RATE,
        .sampleSize = 16,
        .channels   = 1,
        .data       = datos
    };
    return w;
}

/* Barrido de frecuencia tipo laser (senoidal o cuadrada suave) */
static Sound gen_barrido(float duracion, float f_ini, float f_fin, float vol, int cuadrada)
{
    int n = 0;
    Wave w = crear_wave(duracion, &n);
    short *buf = (short *)w.data;
    float fase = 0.0f;

    for (int i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float freq = f_ini + (f_fin - f_ini) * t;
        float env  = (1.0f - t) * (1.0f - t);   /* decaimiento suave */
        fase += 2.0f * PI * freq / SAMPLE_RATE;

        float onda = sinf(fase);
        if (cuadrada) onda = (onda >= 0.0f) ? 0.65f : -0.65f;

        buf[i] = (short)(onda * env * vol * 32767.0f);
    }

    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

/* Dos tonos ascendentes cortos para recoger aros de luz */
static Sound gen_aro(void)
{
    int n = 0;
    Wave w = crear_wave(0.22f, &n);
    short *buf = (short *)w.data;
    float fase = 0.0f;

    for (int i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float freq = (t < 0.45f) ? 660.0f : 990.0f;
        float env  = 1.0f - t;
        fase += 2.0f * PI * freq / SAMPLE_RATE;
        buf[i] = (short)(sinf(fase) * env * 0.25f * 32767.0f);
    }

    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

/* Ruido filtrado simple para explosiones de enemigos y asteroides */
static Sound gen_explosion(void)
{
    int n = 0;
    Wave w = crear_wave(0.32f, &n);
    short *buf = (short *)w.data;
    float filtro = 0.0f;

    for (int i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float env = expf(-5.5f * t);
        float ruido = ((float)GetRandomValue(-1000, 1000)) / 1000.0f;
        filtro = filtro * 0.75f + ruido * 0.25f;
        buf[i] = (short)(filtro * env * 0.45f * 32767.0f);
    }

    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

void audio_iniciar(void)
{
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;

    s_laser     = gen_barrido(0.12f, 1150.0f, 260.0f, 0.22f, 0);
    s_potente   = gen_barrido(0.28f,  780.0f, 110.0f, 0.35f, 1);
    s_aro       = gen_aro();
    s_explosion = gen_explosion();
    s_dano      = gen_barrido(0.22f,  240.0f,  75.0f, 0.32f, 1);
    iniciado    = 1;
}

void audio_liberar(void)
{
    if (!iniciado) return;
    UnloadSound(s_laser);
    UnloadSound(s_potente);
    UnloadSound(s_aro);
    UnloadSound(s_explosion);
    UnloadSound(s_dano);
    CloseAudioDevice();
    iniciado = 0;
}

void audio_laser(void)     { if (iniciado) PlaySound(s_laser); }
void audio_potente(void)   { if (iniciado) PlaySound(s_potente); }
void audio_aro(void)       { if (iniciado) PlaySound(s_aro); }
void audio_explosion(void) { if (iniciado) PlaySound(s_explosion); }
void audio_dano(void)      { if (iniciado) PlaySound(s_dano); }