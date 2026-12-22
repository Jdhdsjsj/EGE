# -*- coding: utf-8 -*-
"""
EGE Bodycam - oyunun butun seslerini saf Python ile sentezler.

Bu modul Unreal'a bagli degildir (yalnizca standart kutuphane): build_audio.py onu editor icinde
cagirir, ama tek basina da calisir:

    python ege_synth.py <cikti_klasoru>

Sesler yer tutucudur: kayit degil, gurultu ve sinus bilesenlerinden uretilir. Amac, oyunun ses
mantiginin (mesafe gecikmesi, mermi catlamasi, yuzeye gore adim, ic/dis mekan) asset beklemeden
calismasidir. Gercek kayitlar eklendiginde ayni adla Content/EGE/Audio altina konur.

Uretim belirlenimcidir (sabit tohum): ayni surum her makinede ayni dosyalari verir.
Metinler ASCII'dir.
"""

import math
import os
import random
import struct
import sys
import wave

SAMPLE_RATE = 48000
PEAK_LEVEL = 0.89            # Dosyalar bu tepe duzeyine olceklenir (yaklasik -1 dBFS)
TWO_PI = 2.0 * math.pi


# =============================================================================
# Yardimcilar
# =============================================================================

def seconds(duration):
    return int(duration * SAMPLE_RATE)


def silence(duration):
    return [0.0] * seconds(duration)


def noise(count, rng):
    return [rng.uniform(-1.0, 1.0) for _ in range(count)]


def lowpass(samples, cutoff):
    """Tek kutuplu alcak geciren suzgec."""
    alpha = 1.0 - math.exp(-TWO_PI * cutoff / SAMPLE_RATE)
    out = []
    state = 0.0
    for value in samples:
        state += alpha * (value - state)
        out.append(state)
    return out


def highpass(samples, cutoff):
    low = lowpass(samples, cutoff)
    return [value - low_value for value, low_value in zip(samples, low)]


def bandpass(samples, center, q):
    """Ikinci dereceden bant geciren suzgec (sabit tepe kazanci)."""
    omega = TWO_PI * center / SAMPLE_RATE
    alpha = math.sin(omega) / (2.0 * q)
    b0, b2 = alpha, -alpha
    a0, a1, a2 = 1.0 + alpha, -2.0 * math.cos(omega), 1.0 - alpha
    out = []
    x1 = x2 = y1 = y2 = 0.0
    for value in samples:
        result = (b0 * value + b2 * x2 - a1 * y1 - a2 * y2) / a0
        x2, x1 = x1, value
        y2, y1 = y1, result
        out.append(result)
    return out


def decay(samples, time_constant, attack=0.0):
    """Ustel sonum; attack > 0 ise basta dogrusal yukselis."""
    attack_samples = max(1, seconds(attack)) if attack > 0.0 else 0
    out = []
    for index, value in enumerate(samples):
        gain = math.exp(-index / (time_constant * SAMPLE_RATE))
        if attack_samples and index < attack_samples:
            gain *= index / float(attack_samples)
        out.append(value * gain)
    return out


def sine(duration, start_frequency, end_frequency=None, phase=0.0):
    """Sinus; end_frequency verilirse frekans ustel olarak kayar."""
    count = seconds(duration)
    end_frequency = start_frequency if end_frequency is None else end_frequency
    out = []
    for index in range(count):
        ratio = index / float(max(count - 1, 1))
        frequency = start_frequency * (end_frequency / start_frequency) ** ratio
        phase += TWO_PI * frequency / SAMPLE_RATE
        out.append(math.sin(phase))
    return out


def mix(*layers):
    """Katmanlari toplar. Her katman (ornekler, kazanc, baslangic_saniyesi) uclusudur."""
    length = max(seconds(start) + len(samples) for samples, _gain, start in layers)
    out = [0.0] * length
    for samples, gain, start in layers:
        offset = seconds(start)
        for index, value in enumerate(samples):
            out[offset + index] += value * gain
    return out


def soft_clip(samples, drive):
    return [math.tanh(value * drive) for value in samples]


def fade_out(samples, duration):
    count = min(len(samples), seconds(duration))
    out = list(samples)
    for index in range(count):
        out[len(out) - 1 - index] *= index / float(count)
    return out


def normalize(samples):
    peak = max(abs(value) for value in samples) or 1.0
    scale = PEAK_LEVEL / peak
    return [value * scale for value in samples]


def make_loop(samples, crossfade):
    """Sonu basina capraz gecisle baglar: dongu noktasinda sicrama olmaz."""
    count = seconds(crossfade)
    body = samples[:len(samples) - count]
    tail = samples[len(samples) - count:]
    out = list(body)
    for index in range(count):
        ratio = index / float(count)
        out[index] = body[index] * ratio + tail[index] * (1.0 - ratio)
    return out


def clicks(duration, count, rng, time_constant, brightness):
    """Rastgele zamanlara dagilmis kisa gurultu taneleri (camda yurume, kirilma, tikirti)."""
    out = silence(duration)
    grain_length = seconds(time_constant * 6.0)
    for _ in range(count):
        start = rng.randrange(0, max(1, len(out) - grain_length))
        grain = decay(highpass(noise(grain_length, rng), brightness), time_constant)
        gain = rng.uniform(0.3, 1.0)
        for index, value in enumerate(grain):
            out[start + index] += value * gain
    return out


def pings(duration, frequencies, time_constant, rng, starts=None):
    """Sonumlenen sinusler: metal cinlamasi, kovan, cam."""
    out = silence(duration)
    for number, frequency in enumerate(frequencies):
        start = seconds(starts[number]) if starts else 0
        length = len(out) - start
        for index in range(length):
            out[start + index] += math.sin(TWO_PI * frequency * index / SAMPLE_RATE + rng.uniform(0.0, TWO_PI) * 0.0) \
                * math.exp(-index / (time_constant * SAMPLE_RATE))
    return out


# =============================================================================
# Sesler
# =============================================================================

def gunshot(rng, close, body_frequency, crack_gain, tail):
    """Silah sesi. close: yakin (keskin, patlamali) ya da uzak (boguk, uzun kuyruklu)."""
    duration = 0.9 if close else 1.4
    burst = decay(noise(seconds(duration), rng), 0.045 if close else 0.12)
    burst = lowpass(burst, 9000.0 if close else 1400.0)
    thump = decay(sine(duration, body_frequency, body_frequency * 0.5), 0.11 if close else 0.2)
    rumble = decay(lowpass(noise(seconds(duration), rng), 420.0), tail, attack=0.004)
    layers = [(burst, 1.0, 0.0), (thump, 0.9, 0.0), (rumble, 0.8, 0.0)]
    if close:
        crack = decay(highpass(noise(seconds(0.03), rng), 3500.0), 0.004)
        layers.append((crack, crack_gain, 0.0))
    return fade_out(soft_clip(mix(*layers), 2.2 if close else 1.3), 0.05)


def bullet_crack(rng):
    """Ses ustu merminin sok dalgasi: cok kisa, tiz bir saklama."""
    snap = decay(highpass(noise(seconds(0.12), rng), 2200.0), 0.007)
    return fade_out(soft_clip(snap, 3.0), 0.02)


def impact(rng, kind):
    if kind == "hard":       # beton, tas
        body = decay(bandpass(noise(seconds(0.25), rng), 2400.0, 0.8), 0.028)
        dust = decay(highpass(noise(seconds(0.25), rng), 5000.0), 0.05, attack=0.003)
        return fade_out(mix((body, 1.0, 0.0), (dust, 0.35, 0.0)), 0.03)
    if kind == "metal":      # sac, celik
        ring = pings(0.5, [2130.0, 3710.0, 5290.0, 7480.0], 0.07, rng)
        tick = decay(highpass(noise(seconds(0.05), rng), 3000.0), 0.004)
        return fade_out(mix((ring, 0.5, 0.0), (tick, 1.0, 0.0)), 0.05)
    # yumusak: ahsap, alcipan, vucut
    thud = decay(lowpass(noise(seconds(0.25), rng), 700.0), 0.03)
    knock = decay(sine(0.25, 190.0, 110.0), 0.035)
    return fade_out(mix((thud, 1.0, 0.0), (knock, 0.7, 0.0)), 0.03)


def ricochet(rng):
    whine = decay(sine(0.6, 3200.0, 850.0), 0.16)
    hiss = decay(bandpass(noise(seconds(0.6), rng), 2600.0, 2.0), 0.1)
    return fade_out(mix((whine, 0.8, 0.0), (hiss, 0.5, 0.0)), 0.05)


def footstep(rng, kind):
    if kind == "hard":       # beton
        thud = decay(lowpass(noise(seconds(0.18), rng), 520.0), 0.022)
        scuff = decay(bandpass(noise(seconds(0.18), rng), 2800.0, 0.7), 0.03, attack=0.004)
        return fade_out(mix((thud, 1.0, 0.0), (scuff, 0.25, 0.01)), 0.03)
    if kind == "metal":      # izgara, sac
        thud = decay(lowpass(noise(seconds(0.3), rng), 600.0), 0.02)
        ring = pings(0.3, [410.0, 930.0, 1570.0], 0.06, rng)
        return fade_out(mix((thud, 1.0, 0.0), (ring, 0.3, 0.0)), 0.04)
    if kind == "soft":       # ahsap, camur
        thud = decay(lowpass(noise(seconds(0.2), rng), 300.0), 0.03)
        knock = decay(sine(0.2, 120.0, 80.0), 0.03)
        return fade_out(mix((thud, 1.0, 0.0), (knock, 0.6, 0.0)), 0.03)
    if kind == "debris":     # kirik cam, ahsap enkaz
        thud = decay(lowpass(noise(seconds(0.3), rng), 500.0), 0.02)
        crunch = clicks(0.3, 26, rng, 0.0025, 3500.0)
        return fade_out(mix((thud, 0.7, 0.0), (crunch, 0.8, 0.0)), 0.04)
    # su birikintisi
    splash = decay(bandpass(noise(seconds(0.35), rng), 1600.0, 0.6), 0.07, attack=0.012)
    drops = clicks(0.35, 10, rng, 0.004, 2500.0)
    return fade_out(mix((splash, 1.0, 0.0), (drops, 0.3, 0.05)), 0.05)


def door(rng, kind):
    if kind == "creak":      # mentese gicirtisi: yapisip birakan surtunme
        count = seconds(0.9)
        out = []
        phase = 0.0
        for index in range(count):
            ratio = index / float(count)
            frequency = 55.0 + 45.0 * math.sin(ratio * math.pi) + rng.uniform(-4.0, 4.0)
            phase += frequency / SAMPLE_RATE
            saw = 2.0 * (phase % 1.0) - 1.0
            out.append(saw * math.sin(ratio * math.pi))
        return fade_out(bandpass(bandpass(out, 1250.0, 5.0), 1900.0, 2.0), 0.08)
    if kind == "slam":       # kasaya ya da duvara carpma
        boom = decay(sine(0.5, 95.0, 55.0), 0.07)
        slap = decay(lowpass(noise(seconds(0.5), rng), 1800.0), 0.025)
        rattle = clicks(0.5, 8, rng, 0.004, 1500.0)
        return fade_out(soft_clip(mix((boom, 1.0, 0.0), (slap, 0.8, 0.0), (rattle, 0.25, 0.04)), 1.6), 0.05)
    if kind == "breach":     # tekmeyle kirilma: catirti + govde
        crack = decay(highpass(noise(seconds(0.12), rng), 1500.0), 0.012)
        boom = decay(sine(0.8, 80.0, 40.0), 0.12)
        splinter = clicks(0.8, 30, rng, 0.006, 1200.0)
        body = decay(lowpass(noise(seconds(0.8), rng), 900.0), 0.08)
        return fade_out(soft_clip(mix((crack, 1.0, 0.0), (boom, 1.0, 0.0), (body, 0.9, 0.0), (splinter, 0.5, 0.02)), 2.0), 0.06)
    # kilitli kapi kolu: birkac tikirti
    return fade_out(clicks(0.4, 6, rng, 0.006, 900.0), 0.04)


def casing(rng):
    """Bos kovanin betona dususu: uc sekme, her biri daha kisik."""
    starts = [0.0, 0.13, 0.22]
    ring = pings(0.5, [5200.0, 6900.0, 4300.0], 0.03, rng, starts)
    ticks = mix(*[(decay(highpass(noise(seconds(0.02), rng), 4000.0), 0.002), gain, start)
                  for start, gain in zip(starts, [1.0, 0.6, 0.35])])
    return fade_out(mix((ring, 0.5, 0.0), (ticks, 1.0, 0.0)), 0.05)


def equipment(rng):
    """Mekanik tik: emniyet, fener dugmesi, sarjor."""
    tick = decay(bandpass(noise(seconds(0.15), rng), 2100.0, 1.2), 0.008)
    clack = decay(sine(0.15, 900.0, 600.0), 0.01)
    return fade_out(mix((tick, 1.0, 0.0), (clack, 0.4, 0.02)), 0.03)


def heartbeat(_rng):
    lub = decay(sine(0.2, 58.0, 44.0), 0.045, attack=0.006)
    dub = decay(sine(0.2, 50.0, 38.0), 0.04, attack=0.006)
    return fade_out(mix((lub, 1.0, 0.0), (dub, 0.75, 0.21)), 0.04)


def tinnitus(_rng):
    """Kulak cinlamasi dongusu. Frekanslar 2 saniyeye tam sayida sigar: dongu dikissizdir."""
    duration = 2.0
    high = sine(duration, 6200.0)
    low = sine(duration, 4100.0)
    return [a * 0.8 + b * 0.25 for a, b in zip(high, low)]


def radio_squelch(rng):
    static = decay(bandpass(noise(seconds(0.3), rng), 1800.0, 0.9), 0.2)
    beep = fade_out(sine(0.07, 1750.0), 0.01)
    return fade_out(mix((static, 0.8, 0.0), (beep, 0.5, 0.26)), 0.02)


def voice_shout(rng, pitch):
    """Insan bagirmasini andiran yer tutucu: testere disi kaynak + iki formant."""
    count = seconds(0.5)
    source = []
    phase = 0.0
    for index in range(count):
        ratio = index / float(count)
        frequency = pitch * (1.0 + 0.18 * math.sin(ratio * math.pi)) + rng.uniform(-3.0, 3.0)
        phase += frequency / SAMPLE_RATE
        source.append((2.0 * (phase % 1.0) - 1.0) + rng.uniform(-0.15, 0.15))
    first = bandpass(source, 720.0, 4.0)
    second = bandpass(source, 1250.0, 5.0)
    shaped = [a + 0.6 * b for a, b in zip(first, second)]
    return fade_out(decay(shaped, 0.25, attack=0.03), 0.08)


def glass_break(rng):
    burst = decay(highpass(noise(seconds(0.8), rng), 2500.0), 0.04)
    shards = clicks(0.8, 60, rng, 0.004, 4500.0)
    ring = pings(0.8, [3100.0, 4700.0, 6300.0, 8100.0], 0.09, rng)
    return fade_out(mix((burst, 1.0, 0.0), (shards, 0.7, 0.03), (ring, 0.25, 0.0)), 0.08)


def breaker_clunk(rng):
    """Salterin inmesi: agir mekanik darbe + trafo ugultusunun kesilmesi."""
    clunk = decay(lowpass(noise(seconds(0.5), rng), 1100.0), 0.03)
    thud = decay(sine(0.5, 110.0, 60.0), 0.06)
    hum = fade_out(sine(0.25, 100.0), 0.2)
    return fade_out(soft_clip(mix((clunk, 1.0, 0.0), (thud, 0.9, 0.0), (hum, 0.2, 0.0)), 1.5), 0.05)


def light_pop(rng):
    pop = decay(highpass(noise(seconds(0.3), rng), 1800.0), 0.01)
    tinkle = clicks(0.3, 14, rng, 0.003, 5000.0)
    return fade_out(mix((pop, 1.0, 0.0), (tinkle, 0.5, 0.02)), 0.04)


def rain_loop(rng):
    """Dis mekan yagmur dongusu."""
    duration = 4.0
    wash = bandpass(noise(seconds(duration), rng), 3800.0, 0.5)
    low = lowpass(noise(seconds(duration), rng), 500.0)
    drops = clicks(duration, 500, rng, 0.0015, 5000.0)
    return make_loop(mix((wash, 1.0, 0.0), (low, 0.5, 0.0), (drops, 0.5, 0.0)), 0.4)


# (dosya adi, uretici, dongu mu). Adlar Source/EGEBodycam/Audio/EGEAudioSettings.h icindeki yollarla ayni olmalidir.
SOUNDS = [
    ("SW_Gunshot_Rifle_Close", lambda rng: gunshot(rng, True, 75.0, 1.2, 0.1), False),
    ("SW_Gunshot_Rifle_Distant", lambda rng: gunshot(rng, False, 60.0, 0.0, 0.3), False),
    ("SW_Gunshot_Pistol_Close", lambda rng: gunshot(rng, True, 105.0, 0.9, 0.07), False),
    ("SW_Gunshot_Pistol_Distant", lambda rng: gunshot(rng, False, 85.0, 0.0, 0.22), False),
    ("SW_BulletCrack", bullet_crack, False),
    ("SW_Impact_Hard", lambda rng: impact(rng, "hard"), False),
    ("SW_Impact_Metal", lambda rng: impact(rng, "metal"), False),
    ("SW_Impact_Soft", lambda rng: impact(rng, "soft"), False),
    ("SW_Ricochet", ricochet, False),
    ("SW_Footstep_Hard", lambda rng: footstep(rng, "hard"), False),
    ("SW_Footstep_Metal", lambda rng: footstep(rng, "metal"), False),
    ("SW_Footstep_Soft", lambda rng: footstep(rng, "soft"), False),
    ("SW_Footstep_Debris", lambda rng: footstep(rng, "debris"), False),
    ("SW_Footstep_Water", lambda rng: footstep(rng, "water"), False),
    ("SW_Door_Creak", lambda rng: door(rng, "creak"), False),
    ("SW_Door_Slam", lambda rng: door(rng, "slam"), False),
    ("SW_Door_Breach", lambda rng: door(rng, "breach"), False),
    ("SW_Door_Rattle", lambda rng: door(rng, "rattle"), False),
    ("SW_Casing", casing, False),
    ("SW_Equipment", equipment, False),
    ("SW_Heartbeat", heartbeat, False),
    ("SW_Tinnitus_Loop", tinnitus, True),
    ("SW_Radio_Squelch", radio_squelch, False),
    ("SW_Voice_Shout_A", lambda rng: voice_shout(rng, 150.0), False),
    ("SW_Voice_Shout_B", lambda rng: voice_shout(rng, 185.0), False),
    ("SW_Glass_Break", glass_break, False),
    ("SW_Breaker_Clunk", breaker_clunk, False),
    ("SW_Light_Pop", light_pop, False),
    ("SW_Rain_Loop", rain_loop, True),
]


def write_wav(path, samples):
    """16 bit, tek kanal WAV yazar."""
    frames = b"".join(struct.pack("<h", int(max(-1.0, min(1.0, value)) * 32767.0)) for value in samples)
    with wave.open(path, "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(SAMPLE_RATE)
        handle.writeframes(frames)


def synthesize_all(output_dir):
    """Butun sesleri uretir. [(ad, dosya_yolu, dongu_mu)] dondurur."""
    if not os.path.isdir(output_dir):
        os.makedirs(output_dir)

    results = []
    for index, (name, generator, looping) in enumerate(SOUNDS):
        rng = random.Random(1000 + index)
        samples = normalize(generator(rng))
        path = os.path.join(output_dir, name + ".wav")
        write_wav(path, samples)
        results.append((name, path, looping))
    return results


if __name__ == "__main__":
    target = sys.argv[1] if len(sys.argv) > 1 else "."
    for sound_name, sound_path, _looping in synthesize_all(target):
        print(sound_name, sound_path)
