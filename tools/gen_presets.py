#!/usr/bin/env python3
"""EPINOX ATMOS - gera include/atmos/Presets.h a partir das definicoes abaixo.

Uso: python3 tools/gen_presets.py
Cada preset parte dos valores padrao (Params.h; camadas B-D desligadas) e muda so o que esta listado.
IDs de camada: prefixo a_/b_/c_/d_ (ex.: "b_ntype"). Escolhas podem ser dadas pelo nome (ex.: "Super Saw").
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PARAMS_H = os.path.join(ROOT, "include", "atmos", "Params.h")
OUT = os.path.join(ROOT, "include", "atmos", "Presets.h")

# ------------------------------------------------------------------ listas de escolha (lidas do Params.h)
src = open(PARAMS_H, encoding="utf-8").read()
def choices(name):
    m = re.search(r'k%s =((?:\s*"[^"]*")+);' % name, src)
    return "".join(re.findall(r'"([^"]*)"', m.group(1))).split("|")

CH = {
    "mode": choices("Modes"), "engine": choices("Engines"), "wave": choices("Waves"), "ftype": choices("FilterTypes"),
    "gf_type": choices("FilterTypes"), "ntype": choices("NoiseTypes"), "curve": choices("Curves"), "shape": choices("LfoShapes"),
    "ldiv": choices("LfoDivs"), "evo_bars": choices("EvoBars"), "evo_curve": choices("EvoCurves"), "evo_play": choices("EvoPlay"),
    "evo_trig": choices("EvoTrig"), "mo_bars": choices("MotionBars"), "src": choices("ModSources"), "dst": choices("ModDests"),
    "dr_type": choices("DriveTypes"), "dl_type": choices("DelayTypes"), "dl_div": choices("DelayDivs"),
    "rv_type": choices("ReverbTypes"), "v_mode": choices("VoiceModes"), "v_quality": choices("Quality"),
}
def choice_list_for(pid):
    key = pid[2:] if re.match(r"^[abcd]_", pid) else pid
    for k, lst in (("engine", "engine"), ("wave", "wave"), ("ftype", "ftype"), ("ntype", "ntype")):
        if key == k:
            return CH[lst]
    table = {"mode": "mode", "gf_type": "gf_type", "e1_curve": "curve", "e2_curve": "curve", "l1_shape": "shape", "l2_shape": "shape",
             "l1_div": "ldiv", "l2_div": "ldiv", "evo_bars": "evo_bars", "evo_curve": "evo_curve", "evo_play": "evo_play",
             "evo_trig": "evo_trig", "mo_bars": "mo_bars", "dr_type": "dr_type", "dl_type": "dl_type", "dl_div": "dl_div",
             "rv_type": "rv_type", "v_mode": "v_mode", "v_quality": "v_quality"}
    if key in table:
        return CH[table[key]]
    if re.match(r"^mx\d_src$", key):
        return CH["src"]
    if re.match(r"^mx\d_dst$", key):
        return CH["dst"]
    return None

def val(pid, v):
    if isinstance(v, bool):
        return 1.0 if v else 0.0
    if isinstance(v, str):
        lst = choice_list_for(pid)
        assert lst is not None, "%s nao e escolha" % pid
        assert v in lst, "%s: '%s' nao esta em %s" % (pid, v, lst)
        return float(lst.index(v))
    return float(v)

def layer(prefix, **kw):
    return {"%s_%s" % (prefix, k): v for k, v in kw.items()}

def mods(*slots):
    d = {}
    for i, (s, dst, amt) in enumerate(slots):
        n = i + 1
        d["mx%d_on" % n] = True
        d["mx%d_src" % n] = s
        d["mx%d_dst" % n] = dst
        d["mx%d_amt" % n] = amt
    return d

def fx(drive=None, chorus=None, delay=None, reverb=None, **extra):
    d = {}
    if drive is not None:
        d.update({"dr_on": True, "dr_amount": drive})
    if chorus is not None:
        d.update({"ch_on": True, "ch_mix": chorus})
    if delay is not None:
        d.update({"dl_on": True, "dl_mix": delay})
    if reverb is not None:
        d.update({"rv_on": True, "rv_mix": reverb})
    d.update(extra)
    return d

def env(a, d, s, r, curve="Exponential"):
    return {"e1_a": a, "e1_d": d, "e1_s": s, "e1_r": r, "e1_curve": curve}

def env2(a, d, s, r, loop=False):
    return {"e2_a": a, "e2_d": d, "e2_s": s, "e2_r": r, "e2_loop": loop}

def macros(depth, evo, emo, dens, mot, space):
    return {"m_depth": depth, "m_evolution": evo, "m_emotion": emo, "m_density": dens, "m_motion": mot, "m_space": space}

def evolution(time=12.0, curve="S-Curve", amount=0.68, play="Loop", trig="Continuous", sync=None):
    d = {"evo_on": True, "evo_time": time, "evo_curve": curve, "evo_amount": amount, "evo_play": play, "evo_trig": trig}
    if sync is not None:
        d.update({"evo_sync": True, "evo_bars": sync})
    return d

def merge(*ds):
    out = {}
    for d in ds:
        out.update(d)
    return out

# curvas do EVOLUTION (x, y, tension)
CURVE_MOCKUP = [(0.0, 0.05, 0), (0.2, 0.85, 0), (0.48, 0.55, 0), (0.78, 0.62, 0), (1.0, 0.05, 0)]
CURVE_RISE = [(0.0, 0.0, 0), (0.7, 0.9, 0), (1.0, 1.0, 0)]
CURVE_SWELL = [(0.0, 0.1, 0), (0.5, 1.0, 0), (1.0, 0.1, 0)]
CURVE_WAVES = [(0.0, 0.2, 0), (0.25, 0.8, 0), (0.5, 0.3, 0), (0.75, 0.95, 0), (1.0, 0.2, 0)]
CURVE_DARK = [(0.0, 0.0, 0), (0.35, 0.4, 0), (0.6, 0.15, 0), (0.85, 0.7, 0), (1.0, 0.0, 0)]
CURVE_STEPS = [(0.0, 0.1, 0), (0.33, 0.6, 0), (0.66, 0.35, 0), (1.0, 0.1, 0)]

PRESETS = []
def P(name, family, category, values, curve=None):
    PRESETS.append((name, family, category, values, curve or CURVE_MOCKUP))

# ================================================================== preset inicial e assinatura
P("Epinox Default", "Init", "Atmos", merge(
    {"mode": "ATMOS"},
    layer("a", engine="SYNTH", wave="Saw", harmonic=0.5, cutoff=1800, reso=0.1, unison=3, detune=0.2, level=0.8),
    env(1.2, 2.0, 0.8, 3.0),
    {"ms_volume": -6.0}))

NEBULA = merge(
    {"mode": "ATMOS"}, macros(0.82, 0.68, 0.72, 0.56, 0.48, 0.76),
    layer("a", engine="SYNTH", wave="Super Saw", harmonic=0.45, level=1.0, unison=3, detune=0.22, width=0.8, cutoff=1500, reso=0.18,
          ftype="Low Pass 24", keytrack=0.4, fenv=0.25),
    layer("b", on=True, engine="NOISE", ntype="Cosmic Noise", level=0.78, ftype="Band Pass", cutoff=1800, reso=0.2, ncolor=-0.2,
          nmove=0.55, ntexture=0.55, width=1.0, envscale=1.4),
    layer("c", on=True, engine="SYNTH", wave="Harmonic Wave", oct=1, harmonic=0.55, level=0.56, unison=2, detune=0.15, width=0.9,
          ftype="Low Pass 12", cutoff=4200, envscale=1.6),
    layer("d", on=True, engine="SYNTH", wave="Spectral Wave", oct=-1, harmonic=0.35, level=0.42, unison=2, detune=0.3, width=1.0,
          ftype="Low Pass 12", cutoff=900, envscale=2.0),
    env(2.4, 3.2, 0.78, 6.8), env2(3.0, 6.0, 0.6, 6.0),
    {"l1_shape": "Slow Drift", "l1_rate": 0.08, "l1_depth": 0.42, "l1_fade": 4.0},
    evolution(12.0, "S-Curve", 0.68),
    fx(drive=0.18, chorus=0.36, delay=0.28, reverb=0.64, rv_type="Cosmic Space", rv_decay=9.0, dl_type="Ping Pong", dl_div="1/4D", dl_fb=0.45),
    mods(("LFO 1", "Filter Cutoff", 0.36), ("ENV 2", "Evolution Amount", 0.72), ("Motion", "Harmonic Content", 0.48)),
    {"mo_amount": 0.45, "ms_volume": -7.0})
P("Nebula Atmos", "Atmos Foundation", "Atmos", NEBULA)

# ================================================================== ATMOS FOUNDATION (modo ATMOS)
def foundation(**over):
    base = merge(
        {"mode": "ATMOS"},
        layer("a", engine="SYNTH", wave="Harmonic Wave", harmonic=0.4, unison=3, detune=0.2, width=0.7, cutoff=1400, ftype="Low Pass 24", reso=0.12),
        layer("b", on=True, engine="NOISE", ntype="Pink", level=0.35, ftype="Band Pass", cutoff=1200, reso=0.1, ncolor=-0.4, width=1.0),
        env(2.0, 3.0, 0.85, 5.0), fx(reverb=0.5, rv_type="Warm Hall", rv_decay=6.0), {"mo_amount": 0.3, "ms_volume": -7.0})
    base.update(over)
    return base

P("Invisible Frequency", "Atmos Foundation", "Background", foundation(**layer("a", wave="Sine", harmonic=0.2, cutoff=900),
    **layer("c", on=True, engine="SYNTH", wave="Harmonic Wave", oct=2, harmonic=0.3, level=0.25, cutoff=6000), m_depth=0.7, m_space=0.65))
P("Deep Atmos", "Atmos Foundation", "Atmos", foundation(**layer("a", oct=-1, cutoff=700, harmonic=0.5),
    **layer("b", ntype="Deep Space", level=0.6, ftype="Low Pass 12", cutoff=600), m_depth=0.85, rv_type="Dark Space", rv_decay=10.0))
P("Silent Horizon", "Atmos Foundation", "Background", foundation(**layer("a", wave="Triangle", cutoff=1100, unison=5, detune=0.3),
    m_motion=0.6, m_space=0.75, **evolution(24.0, "S-Curve", 0.4), **fx(chorus=0.25, delay=0.2, dl_type="Diffuse Delay")))
P("Background Soul", "Atmos Foundation", "Emotional", foundation(**layer("a", wave="Super Saw", harmonic=0.3, cutoff=1600),
    **layer("c", on=True, engine="SYNTH", wave="Sine", oct=1, semi=7, level=0.3, cutoff=3000), m_emotion=0.7))
P("Hidden Space", "Atmos Foundation", "Soundscapes", foundation(**layer("b", ntype="Cosmic Noise", level=0.55, nmove=0.6),
    m_depth=0.75, m_space=0.85, rv_type="Cosmic Space", rv_decay=14.0, **fx(delay=0.25, dl_type="Ping Pong")))
P("Atmospheric Foundation", "Atmos Foundation", "Pads", foundation(**layer("a", wave="Saw", harmonic=0.55, cutoff=1800, unison=5),
    **layer("c", on=True, engine="SYNTH", wave="Harmonic Wave", oct=1, level=0.35, harmonic=0.6), **fx(chorus=0.3)))
P("Distant Frequency", "Atmos Foundation", "Background", foundation(**layer("a", wave="Spectral Wave", harmonic=0.3, cutoff=1000),
    m_depth=0.9, m_space=0.8, **evolution(30.0, "Linear", 0.5, "Ping Pong")))
P("Underground Atmos", "Atmos Foundation", "Melodic Techno", foundation(**layer("a", oct=-1, wave="Saw", harmonic=0.7, cutoff=900, ftype="Ladder", reso=0.35),
    **layer("b", ntype="Industrial Texture", level=0.3), m_depth=0.7, **fx(drive=0.25, delay=0.2, dl_div="1/8D")))

# ================================================================== ATMOS DARK (modo DARK ATMOS)
def dark(**over):
    base = merge(
        {"mode": "DARK ATMOS"},
        layer("a", engine="SYNTH", wave="Saw", harmonic=0.65, oct=-1, unison=3, detune=0.25, cutoff=650, ftype="Ladder", reso=0.3, keytrack=0.2),
        layer("b", on=True, engine="NOISE", ntype="Metallic Noise", level=0.3, ftype="Band Pass", cutoff=900, reso=0.3, ndensity=0.35, ntexture=0.4),
        env(3.0, 4.0, 0.85, 7.0), env2(6.0, 8.0, 0.4, 6.0),
        fx(reverb=0.55, rv_type="Dark Space", rv_decay=12.0, drive=0.2, dr_type="Tube"), {"mo_amount": 0.3, "ms_volume": -6.0})
    base.update(over)
    return base

P("Black Matter", "Atmos Dark", "Dark", dark(**layer("a", wave="Super Saw", cutoff=500), **layer("b", ntype="Deep Space", level=0.6), m_depth=0.85))
P("Dark Universe", "Atmos Dark", "Dark", dark(**layer("c", on=True, engine="SYNTH", wave="Spectral Wave", oct=0, harmonic=0.2, level=0.35, cutoff=1500),
    m_space=0.8, **evolution(40.0, "S-Curve", 0.6, "Ping Pong")))
P("Shadow Frequency", "Atmos Dark", "Tension", dark(**layer("a", wave="Pulse", harmonic=0.5), m_emotion=0.75, **evolution(16.0, "Exponential", 0.7)), CURVE_DARK)
P("Midnight Atmos", "Atmos Dark", "Melodic Techno", dark(**layer("a", oct=0, cutoff=900), **layer("b", ntype="Breathing Noise", level=0.35),
    **fx(delay=0.3, dl_type="Analog", dl_div="1/4D", dl_fb=0.5)))
P("Silent Darkness", "Atmos Dark", "Background", dark(**layer("a", wave="Sine", oct=-1, harmonic=0.2), **layer("b", ntype="Brown", level=0.25, ftype="Low Pass 12", cutoff=400),
    m_depth=0.9, ms_volume=-5.0))
P("Lost Dimension", "Atmos Dark", "Experimental", dark(**layer("b", ntype="Alien Noise", level=0.4, nmove=0.7), m_motion=0.7, **evolution(20.0, "Random Smooth", 0.8)))
P("Dark Connection", "Atmos Dark", "Melodic Techno", dark(**layer("c", on=True, engine="SYNTH", wave="Harmonic Wave", oct=1, semi=3, level=0.3, cutoff=2500),
    **fx(chorus=0.3)))
P("Lunar Shadow", "Atmos Dark", "Dark", dark(**layer("a", wave="Triangle", oct=-1, cutoff=1000), **layer("b", ntype="Oceanic Texture", level=0.45),
    rv_type="Cinematic", m_space=0.75))

# ================================================================== ATMOS ETHEREAL (modo ETHEREAL)
def ethereal(**over):
    base = merge(
        {"mode": "ETHEREAL"},
        layer("a", engine="SYNTH", wave="Harmonic Wave", harmonic=0.5, unison=5, detune=0.22, width=0.9, cutoff=3500, ftype="Low Pass 12", reso=0.1, keytrack=0.5),
        layer("c", on=True, engine="SYNTH", wave="Sine", oct=1, level=0.35, unison=3, detune=0.15, width=1.0, cutoff=8000),
        env(3.5, 4.0, 0.85, 8.0), fx(chorus=0.35, delay=0.25, reverb=0.65, rv_type="Shimmer", rv_decay=12.0, dl_type="Ping Pong", dl_div="1/4D"),
        {"mo_amount": 0.35, "ms_volume": -8.0})
    base.update(over)
    return base

P("Celestial Soul", "Atmos Ethereal", "Ethereal", ethereal(m_emotion=0.75, m_space=0.8))
P("Beyond Emotion", "Atmos Ethereal", "Emotional", ethereal(**layer("a", wave="Super Saw", harmonic=0.25, cutoff=2800), m_emotion=0.85, **evolution(16.0, "S-Curve", 0.6), mx1_on=True,
    mx1_src="LFO 1", mx1_dst="Filter Cutoff", mx1_amt=0.25), CURVE_SWELL)
P("Infinite Light", "Atmos Ethereal", "Ethereal", ethereal(**layer("c", oct=2, level=0.3), rv_type="Infinite", rv_mix=0.45))
P("Lunar Breath", "Atmos Ethereal", "Breathing", ethereal(**layer("b", on=True, engine="NOISE", ntype="Organic Air", level=0.5, width=1.0), m_motion=0.6))
P("Ethereal Connection", "Atmos Ethereal", "Pads", ethereal(**layer("d", on=True, engine="SYNTH", wave="Spectral Wave", oct=0, level=0.3, harmonic=0.7, width=1.0),
    **evolution(20.0, "Linear", 0.5, "Ping Pong")))
P("Angelic Frequency", "Atmos Ethereal", "Vocal", ethereal(**layer("a", wave="Spectral Wave", harmonic=0.6, ftype="Formant", cutoff=900, reso=0.4)))
P("Floating Dreams", "Atmos Ethereal", "Emotional", ethereal(**layer("a", wave="Triangle", unison=5), m_motion=0.65, **fx(delay=0.35, dl_fb=0.6)))
P("Invisible Light", "Atmos Ethereal", "Background", ethereal(m_depth=0.75, **layer("a", cutoff=2200), ms_volume=-9.0))

# ================================================================== ATMOS DRONE (modo DRONE)
def drone(**over):
    base = merge(
        {"mode": "DRONE"},
        layer("a", engine="SYNTH", wave="Saw", harmonic=0.5, oct=-1, unison=5, detune=0.15, drift=0.7, width=0.8, cutoff=1100, ftype="Low Pass 24", reso=0.2),
        layer("d", on=True, engine="SYNTH", wave="Harmonic Wave", oct=0, semi=7, level=0.3, harmonic=0.6, drift=0.8, cutoff=2500),
        env(4.0, 2.0, 1.0, 8.0), fx(reverb=0.5, rv_type="Cosmic Space", rv_decay=15.0, chorus=0.2), {"mo_amount": 0.45, "ms_volume": -7.0})
    base.update(over)
    return base

P("Eternal Frequency", "Atmos Drone", "Drone", drone())
P("Endless Horizon", "Atmos Drone", "Drone", drone(**layer("b", on=True, engine="NOISE", ntype="Stellar Wind", level=0.35, width=1.0), m_space=0.8))
P("Infinite Drone", "Atmos Drone", "Drone", drone(v_hold=True, **evolution(60.0, "S-Curve", 0.6)))
P("Cosmic Foundation", "Atmos Drone", "Drone", drone(**layer("a", oct=-2, wave="Super Saw", cutoff=800), m_depth=0.85))
P("Deep Resonance", "Atmos Drone", "Drone", drone(**layer("a", ftype="Resonator", cutoff=55, keytrack=1.0, reso=0.6, wave="Noise Wave", harmonic=0.3)))
P("Silent Orbit", "Atmos Drone", "Hypnotic", drone(**layer("a", wave="Sine", harmonic=0.0), mo_amount=0.7, m_motion=0.7))
P("Harmonic Gravity", "Atmos Drone", "Drone", drone(**layer("c", on=True, engine="SYNTH", wave="Harmonic Wave", oct=1, semi=4, level=0.25), m_emotion=0.65))
P("Beyond Time", "Atmos Drone", "Soundscapes", drone(**layer("b", on=True, engine="NOISE", ntype="Analog Dust", level=0.2), **fx(delay=0.3, dl_type="Tape", dl_div="1/2")))

# ================================================================== ATMOS CINEMATIC (modo CINEMATIC)
def cinematic(**over):
    base = merge(
        {"mode": "CINEMATIC"},
        layer("a", engine="SYNTH", wave="Super Saw", harmonic=0.4, unison=5, detune=0.25, width=0.9, cutoff=1600, ftype="Low Pass 24", reso=0.15, fenv=0.35),
        layer("c", on=True, engine="SYNTH", wave="Harmonic Wave", oct=1, level=0.35, harmonic=0.55, width=1.0, cutoff=5000),
        layer("b", on=True, engine="NOISE", ntype="Stellar Wind", level=0.25, width=1.0),
        env(3.0, 5.0, 0.9, 7.0), env2(8.0, 8.0, 0.7, 6.0),
        fx(reverb=0.6, rv_type="Cinematic", rv_decay=10.0, delay=0.2, dl_type="Diffuse Delay", chorus=0.2), {"mo_amount": 0.3, "ms_volume": -8.0})
    base.update(over)
    return base

P("Beyond the Earth", "Atmos Cinematic", "Cinematic", cinematic(**evolution(20.0, "S-Curve", 0.7)), CURVE_RISE)
P("Cosmic Cinema", "Atmos Cinematic", "Cinematic", cinematic(rv_type="Cosmic Space", m_space=0.85))
P("Lunar Ascension", "Atmos Cinematic", "Tension", cinematic(**evolution(32.0, "Exponential", 0.8, "One Shot", "Per Note")), CURVE_RISE)
P("Infinite Horizon", "Atmos Cinematic", "Cinematic", cinematic(**layer("d", on=True, engine="SYNTH", wave="Sine", oct=-1, level=0.4, cutoff=500), m_depth=0.75))
P("Celestial Pressure", "Atmos Cinematic", "Tension", cinematic(**layer("a", ftype="Ladder", reso=0.4), m_emotion=0.3, **fx(drive=0.3, dr_type="Tape"), **evolution(16.0, "Linear", 0.7)), CURVE_RISE)
P("Emotional Universe", "Atmos Cinematic", "Emotional", cinematic(m_emotion=0.8, rv_type="Shimmer"))
P("Final Dimension", "Atmos Cinematic", "Cinematic", cinematic(**layer("b", ntype="Deep Space", level=0.4), m_depth=0.85, **evolution(40.0, "S-Curve", 0.6, "Ping Pong")))
P("Cinematic Gravity", "Atmos Cinematic", "Cinematic", cinematic(**layer("a", oct=-1, cutoff=1000), **fx(drive=0.25), m_density=0.7))

# ================================================================== ATMOS ORGANIC (modo ORGANIC)
def organic(**over):
    base = merge(
        {"mode": "ORGANIC"},
        layer("a", engine="SYNTH", wave="Triangle", harmonic=0.4, unison=3, detune=0.2, drift=0.5, width=0.7, cutoff=1800, ftype="Low Pass 12"),
        layer("b", on=True, engine="NOISE", ntype="Organic Air", level=0.6, width=1.0, nmove=0.5, nrandom=0.6),
        env(2.0, 3.0, 0.85, 5.0), fx(reverb=0.45, rv_type="Warm Hall", rv_decay=5.0), {"mo_amount": 0.45, "ms_volume": -7.0})
    base.update(over)
    return base

P("Breathing Earth", "Atmos Organic", "Breathing", organic(**layer("b", ntype="Breathing Noise", level=0.7)))
P("Organic Wind", "Atmos Organic", "Organic", organic(**layer("b", ntype="Stellar Wind", level=0.8, ndensity=0.6), **layer("a", level=0.5)))
P("Living Frequency", "Atmos Organic", "Organic", organic(**layer("a", wave="Spectral Wave", harmonic=0.5), m_motion=0.7))
P("Natural Connection", "Atmos Organic", "Organic", organic(**layer("c", on=True, engine="SYNTH", wave="Sine", oct=1, semi=7, level=0.3), **fx(chorus=0.25)))
P("Ocean of Sound", "Atmos Organic", "Soundscapes", organic(**layer("b", ntype="Oceanic Texture", level=0.8), m_space=0.75))
P("Invisible Nature", "Atmos Organic", "Background", organic(**layer("a", level=0.4, cutoff=1200), m_depth=0.75, ms_volume=-8.0))
P("Human Atmosphere", "Atmos Organic", "Vocal", organic(**layer("a", wave="Spectral Wave", ftype="Formant", cutoff=700, reso=0.35), **layer("b", ntype="Breathing Noise", level=0.4)))
P("Organic Motion", "Atmos Organic", "Hypnotic", organic(mo_amount=0.7, m_motion=0.75, **evolution(14.0, "Random Smooth", 0.6)))

# ================================================================== ATMOS EVOLVING (modo EVOLVING)
def evolving(**over):
    base = merge(
        {"mode": "EVOLVING"},
        layer("a", engine="SYNTH", wave="Harmonic Wave", harmonic=0.3, unison=3, detune=0.2, width=0.8, cutoff=1600, ftype="Low Pass 24"),
        layer("b", on=True, engine="NOISE", ntype="Cosmic Noise", level=0.4, width=1.0),
        layer("c", on=True, engine="SYNTH", wave="Spectral Wave", harmonic=0.7, level=0.55, unison=3, width=1.0, cutoff=3000),
        layer("d", on=True, engine="NOISE", ntype="Stellar Wind", level=0.35, width=1.0),
        env(2.5, 4.0, 0.85, 6.0), env2(10.0, 10.0, 0.5, 8.0, True),
        evolution(18.0, "S-Curve", 0.7), fx(reverb=0.55, rv_type="Cosmic Space", rv_decay=10.0, delay=0.2, dl_type="Ping Pong"),
        mods(("ENV 2", "Harmonic Content", 0.3), ("LFO 2", "Layer Crossfade", 0.4)),
        {"l2_shape": "Slow Drift", "l2_rate": 0.03, "l2_depth": 0.8, "mo_amount": 0.35, "ms_volume": -8.0})
    base.update(over)
    return base

P("Endless Transformation", "Atmos Evolving", "Evolving", evolving(), CURVE_WAVES)
P("Living Universe", "Atmos Evolving", "Evolving", evolving(m_evolution=0.75, **evolution(30.0, "S-Curve", 0.8, "Ping Pong")))
P("Infinite Evolution", "Atmos Evolving", "Evolving", evolving(**evolution(60.0, "Random Smooth", 0.7)))
P("Morphing Soul", "Atmos Evolving", "Emotional", evolving(m_emotion=0.75, **layer("c", wave="Super Saw", harmonic=0.3)), CURVE_SWELL)
P("Time and Space", "Atmos Evolving", "Soundscapes", evolving(m_space=0.85, rv_decay=16.0, **evolution(4.0, "S-Curve", 0.6, "Loop", "Transport Sync", "16 Bars")))
P("Evolving Dimension", "Atmos Evolving", "Evolving", evolving(**layer("b", ntype="Alien Noise", level=0.3)), CURVE_STEPS)
P("Eternal Motion", "Atmos Evolving", "Hypnotic", evolving(mo_amount=0.6, m_motion=0.7))
P("Beyond Frequency", "Atmos Evolving", "Experimental", evolving(**layer("a", ftype="Formant", cutoff=800, reso=0.4), m_emotion=0.6))

# ================================================================== nivel padronizado
# tools/preset_levels.txt (gerado por tools/calibrate_levels.cpp): ajuste de MASTER VOLUME por preset (alvo -20 dBFS RMS)
LEVELS = {}
lv = os.path.join(HERE, "preset_levels.txt")
if os.path.exists(lv):
    for line in open(lv, encoding="utf-8"):
        if "=" in line:
            k, v = line.rstrip("\n").rsplit("=", 1)
            LEVELS[k] = float(v)
for i, (name, family, cat, values, curve) in enumerate(PRESETS):
    if name in LEVELS:
        base = values.get("ms_volume", -6.0)
        values = dict(values)
        values["ms_volume"] = max(-30.0, min(6.0, base + LEVELS[name]))
        PRESETS[i] = (name, family, cat, values, curve)

# ================================================================== escrita
def cf(v):
    t = "%.6g" % v
    if "e" not in t and "." not in t:
        t += ".0"
    return t + "f"

def cstr(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'

lines = []
lines.append("// GERADO por tools/gen_presets.py - nao editar a mao.")
lines.append("#pragma once")
lines.append("")
lines.append("#include \"Params.h\"")
lines.append("#include \"Mod.h\"")
lines.append("")
lines.append("namespace atmos {")
lines.append("")
lines.append("struct PresetValue { const char* id; float value; };")
lines.append("struct PresetCurvePoint { float x, y, tension; };")
lines.append("struct FactoryPreset {")
lines.append("    const char* name; const char* family; const char* category;")
lines.append("    const PresetValue* values; int numValues;")
lines.append("    const PresetCurvePoint* curve; int numCurve;")
lines.append("};")
lines.append("")
names = set()
for i, (name, family, cat, values, curve) in enumerate(PRESETS):
    assert name not in names, "nome repetido: " + name
    names.add(name)
    lines.append("inline constexpr PresetValue kPV%d[] = {" % i)
    for k, v in values.items():
        lines.append("    {%s, %s}," % (cstr(k), cf(val(k, v))))
    lines.append("};")
    lines.append("inline constexpr PresetCurvePoint kPC%d[] = {%s};" % (i, ", ".join("{%s, %s, %s}" % (cf(p[0]), cf(p[1]), cf(p[2])) for p in curve)))
lines.append("")
lines.append("inline constexpr FactoryPreset kFactoryPresets[] = {")
for i, (name, family, cat, values, curve) in enumerate(PRESETS):
    lines.append("    {%s, %s, %s, kPV%d, %d, kPC%d, %d}," % (cstr(name), cstr(family), cstr(cat), i, len(values), i, len(curve)))
lines.append("};")
lines.append("inline constexpr int kNumFactoryPresets = %d;" % len(PRESETS))
lines.append("")
lines.append("// Aplica o preset: parte dos padroes e muda so o que o preset lista. Devolve quantos IDs nao existiam (deve ser 0).")
lines.append("inline int applyFactoryPreset(int index, ParamValues& pv, EvoCurveData& curve) {")
lines.append("    const auto& fp = kFactoryPresets[index];")
lines.append("    pv.reset();")
lines.append("    int missing = 0;")
lines.append("    for (int i = 0; i < fp.numValues; ++i) {")
lines.append("        const int p = findParam(fp.values[i].id);")
lines.append("        if (p < 0) { ++missing; continue; }")
lines.append("        pv[p] = clampToSpec(p, fp.values[i].value);")
lines.append("    }")
lines.append("    curve.n = fp.numCurve;")
lines.append("    for (int i = 0; i < fp.numCurve && i < EvoCurveData::kMax; ++i) curve.pts[size_t(i)] = {fp.curve[i].x, fp.curve[i].y, fp.curve[i].tension};")
lines.append("    curve.sanitize();")
lines.append("    return missing;")
lines.append("}")
lines.append("")
lines.append("}  // namespace atmos")
open(OUT, "w", encoding="utf-8").write("\n".join(lines) + "\n")
print("%d presets -> %s" % (len(PRESETS), OUT))
