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
# listas definidas em outros arquivos do nucleo
def choices_in(fname, name):
    t = open(os.path.join(ROOT, "include", "atmos", fname), encoding="utf-8").read()
    m = re.search(r'k%s =((?:\s*"[^"]*")+);' % name, t)
    return "".join(re.findall(r'"([^"]*)"', m.group(1))).split("|")
CH["wt_table"] = choices_in("Wavetable.h", "WaveTables")
CH["smp_src"] = choices_in("Sample.h", "SampleSources")
CH["gr_env"] = choices_in("Granular.h", "GrainEnvs")
CH["pt_mode"] = choices_in("Granular.h", "ParticleModes")
for k, n in (("tn_mode", "TensionModes"), ("tn_rise", "TensionRise"), ("to_root", "Roots"), ("to_scale", "Scales"), ("to_intervals", "Intervals"),
             ("mf_duckmode", "DuckModes"), ("mf_duckrate", "DuckRates"), ("mf_duckband", "DuckBands"), ("lf_dest", "LayerLfoDests"), ("lf_shape", "LfoShapes")):
    CH[k] = choices(n)
def choice_list_for(pid):
    key = pid[2:] if re.match(r"^[abcd]_", pid) else pid
    for k, lst in (("engine", "engine"), ("wave", "wave"), ("ftype", "ftype"), ("ntype", "ntype"), ("wt_table", "wt_table"), ("smp_src", "smp_src"),
                   ("gr_env", "gr_env"), ("lf_dest", "lf_dest"), ("lf_shape", "lf_shape")):
        if key == k:
            return CH[lst]
    table = {"mode": "mode", "gf_type": "gf_type", "e1_curve": "curve", "e2_curve": "curve", "l1_shape": "shape", "l2_shape": "shape",
             "l1_div": "ldiv", "l2_div": "ldiv", "evo_bars": "evo_bars", "evo_curve": "evo_curve", "evo_play": "evo_play",
             "evo_trig": "evo_trig", "mo_bars": "mo_bars", "dr_type": "dr_type", "dl_type": "dl_type", "dl_div": "dl_div",
             "rv_type": "rv_type", "v_mode": "v_mode", "v_quality": "v_quality", "pt_mode": "pt_mode",
             "tn_mode": "tn_mode", "tn_rise": "tn_rise", "to_root": "to_root", "to_scale": "to_scale", "to_intervals": "to_intervals",
             "mf_duckmode": "mf_duckmode", "mf_duckrate": "mf_duckrate", "mf_duckband": "mf_duckband"}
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
    mods(("LFO 1", "Filter Cutoff", 0.36), ("ENV 2", "Evolution Amount", 0.72), ("Motion", "Wavetable Position", 0.48)),
    layer("d", engine="WAVETABLE", wt_table="Cosmic", wt_pos=0.4, wt_drift=0.35, wt_stereo=0.4),
    {"pt_on": True, "pt_mode": "Cosmic Dust", "pt_grain": 280, "pt_spread": 0.72, "pt_mix": 0.46},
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


# ================================================================== ATMOS GRANULAR (modo GRANULAR, v0.2)
def granular(**over):
    base = merge(
        {"mode": "GRANULAR"},
        layer("a", engine="GRANULAR", smp_src="Deep Pad", gr_size=220, gr_density=30, gr_pos=0.3, gr_scan=0.08, gr_spread=0.8, gr_posrand=0.2,
              ftype="Low Pass 12", cutoff=5000, width=1.0, level=0.8),
        layer("b", on=True, engine="WAVETABLE", wt_table="Atmos", wt_pos=0.4, wt_drift=0.3, level=0.4, cutoff=1800, ftype="Low Pass 24", unison=3),
        env(2.0, 3.0, 0.9, 6.0),
        {"pt_on": True, "pt_mode": "Nebula Cloud", "pt_mix": 0.4},
        fx(reverb=0.55, rv_type="Cosmic Space", rv_decay=10.0, delay=0.2, dl_type="Ping Pong"), {"mo_amount": 0.35, "ms_volume": -8.0})
    base.update(over)
    return base

P("Cosmic Dust", "Atmos Granular", "Granular", granular(pt_mode="Cosmic Dust", pt_grain=60, pt_mix=0.55, **layer("a", smp_src="Glass Bell", gr_size=60, gr_density=60, gr_pitchrand=0.15)))
P("Nebula Cloud", "Atmos Granular", "Granular", granular(pt_mode="Nebula Cloud", pt_grain=400, **layer("a", gr_size=500, gr_density=24)))
P("Frozen Particles", "Atmos Granular", "Granular", granular(pt_mode="Frozen Matter", **layer("a", smp_src="Singing Bowl", gr_freeze=True, gr_size=300, gr_posrand=0.05)))
P("Stellar Fragments", "Atmos Granular", "Soundscapes", granular(pt_mode="Stellar Wind", **layer("a", smp_src="Wind Breath", gr_size=120, gr_density=40, gr_reverse=0.3)))
P("Granular Universe", "Atmos Granular", "Granular", granular(m_density=0.7, m_space=0.8, **layer("c", on=True, engine="GRANULAR", smp_src="Soft Choir", gr_size=700, gr_density=12, gr_pitch=12, level=0.4, width=1.0)))
P("Infinite Particles", "Atmos Granular", "Drone", granular(v_hold=True, pt_mode="Organic Flow", pt_feedback=0.4, **layer("a", gr_scan=0.02, gr_size=900, gr_density=10)))
P("Harmonic Dust", "Atmos Granular", "Ethereal", granular(pt_mode="Harmonic Dust", pt_grain=120, **layer("a", smp_src="Glass Bell", gr_pitchrand=0.0, gr_size=180), rv_type="Shimmer"))
P("Broken Dimensions", "Atmos Granular", "Experimental", granular(pt_mode="Reverse Cloud", pt_reverse=0.6, **layer("a", smp_src="Metal Scrape", gr_reverse=0.7, gr_pitchrand=0.3, gr_size=90, gr_density=50)))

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


# ================================================================== v1.0: novas familias (motores e sistemas da v0.2-v0.4)
# ---------------- ATMOS WAVETABLE
def wavetable(**over):
    base = merge(
        {"mode": "ATMOS"},
        layer("a", engine="WAVETABLE", wt_table="Atmos", wt_pos=0.3, wt_drift=0.3, wt_stereo=0.35, unison=3, detune=0.18, width=0.9,
              cutoff=2200, ftype="Low Pass 24", reso=0.12, level=0.9),
        layer("b", on=True, engine="NOISE", ntype="Cosmic Noise", level=0.25, width=1.0),
        env(2.0, 3.0, 0.85, 6.0), {"l1_shape": "Slow Drift", "l1_rate": 0.06, "l1_depth": 0.5},
        mods(("LFO 1", "Wavetable Position", 0.45), ("Evolution", "Filter Cutoff", 0.3)),
        evolution(16.0, "S-Curve", 0.6), fx(chorus=0.25, reverb=0.55, rv_type="Cosmic Space", rv_decay=9.0, delay=0.2, dl_type="Ping Pong"),
        {"mo_amount": 0.35, "ms_volume": -8.0})
    base.update(over)
    return base
WT = "Atmos Wavetable"
P("Wavetable Horizon", WT, "Pads", wavetable())
P("Dark Table", WT, "Dark", wavetable(mode="DARK ATMOS", **layer("a", wt_table="Dark", oct=-1, cutoff=900), rv_type="Dark Space"))
P("Cosmic Morph", WT, "Atmos", wavetable(**layer("a", wt_table="Cosmic", wt_drift=0.6), m_motion=0.65), CURVE_WAVES)
P("Organic Table", WT, "Organic", wavetable(mode="ORGANIC", **layer("a", wt_table="Organic"), **layer("b", ntype="Organic Air", level=0.4)))
P("Metal Sky", WT, "Experimental", wavetable(**layer("a", wt_table="Metallic", wt_pos=0.6, cutoff=3500), m_emotion=0.4, **fx(drive=0.2)))
P("Vocal Table", WT, "Vocal", wavetable(mode="ETHEREAL", **layer("a", wt_table="Vocal", ftype="Formant", cutoff=900, reso=0.3), rv_type="Shimmer"))
P("Cinematic Table", WT, "Cinematic", wavetable(mode="CINEMATIC", **layer("a", wt_table="Cinematic", unison=5),
    **layer("c", on=True, engine="WAVETABLE", wt_table="Cinematic", oct=-1, wt_pos=0.7, level=0.4, cutoff=700)), CURVE_RISE)
P("Ethereal Table", WT, "Ethereal", wavetable(mode="ETHEREAL", **layer("a", wt_table="Ethereal", wt_stereo=0.7), **layer("c", on=True, engine="SYNTH", wave="Sine", oct=1, level=0.3)))
P("Evolving Table", WT, "Evolving", wavetable(mode="EVOLVING", **layer("a", wt_table="Evolving", wt_drift=0.8), **evolution(30.0, "S-Curve", 0.75, "Ping Pong")), CURVE_WAVES)
P("Experimental Table", WT, "Experimental", wavetable(**layer("a", wt_table="Experimental", wt_pos=0.5),
    a_lf_shape="Smooth Random", a_lf_rate=0.4, a_lf_depth=0.5, a_lf_dest="WT Position"))

# ---------------- ATMOS SAMPLE
def sample(**over):
    base = merge(
        {"mode": "ATMOS"},
        layer("a", engine="SAMPLE", smp_src="Deep Pad", smp_track=True, smp_loop=True, smp_xfade=0.3, cutoff=4000, ftype="Low Pass 12", width=0.8, level=0.85),
        layer("b", on=True, engine="SYNTH", wave="Sine", oct=-1, level=0.3, cutoff=600),
        env(1.5, 3.0, 0.9, 5.0), fx(reverb=0.5, rv_type="Warm Hall", rv_decay=7.0, delay=0.2, dl_type="Ping Pong"), {"mo_amount": 0.3, "ms_volume": -8.0})
    base.update(over)
    return base
SM = "Atmos Sample"
P("Glass Atmosphere", SM, "Ethereal", sample(mode="ETHEREAL", **layer("a", smp_src="Glass Bell"), rv_type="Shimmer", rv_decay=12.0))
P("Choir of Space", SM, "Vocal", sample(**layer("a", smp_src="Soft Choir", unison=3, detune=0.15), m_space=0.8))
P("Wind Memory", SM, "Organic", sample(mode="ORGANIC", **layer("a", smp_src="Wind Breath"), **layer("b", engine="NOISE", ntype="Stellar Wind", oct=0, level=0.3)))
P("Scraped Steel", SM, "Dark", sample(mode="DARK ATMOS", **layer("a", smp_src="Metal Scrape", cutoff=2000, smp_rev=True), rv_type="Dark Space"))
P("Plucked Horizon", SM, "Melodic Techno", sample(**layer("a", smp_src="Plucked String", smp_loop=True, smp_start=0.05, smp_xfade=0.5), **env(0.01, 1.2, 0.6, 2.5), **fx(delay=0.35, dl_div="1/8D", dl_fb=0.55),
    **layer("c", on=True, engine="WAVETABLE", wt_table="Atmos", wt_pos=0.3, level=0.7, cutoff=1600, ftype="Low Pass 24", unison=3, envscale=2.5)))
P("Singing Bowl Space", SM, "Drone", sample(mode="DRONE", **layer("a", smp_src="Singing Bowl"), v_hold=True, rv_decay=15.0))
P("Vinyl Atmosphere", SM, "Background", sample(**layer("a", smp_src="Vinyl Air", smp_track=False), **layer("b", engine="SYNTH", wave="Triangle", oct=0, level=0.45, cutoff=1200), m_depth=0.75))
P("Reverse Memories", SM, "Cinematic", sample(mode="CINEMATIC", **layer("a", smp_src="Deep Pad", smp_rev=True), **fx(delay=0.3, dl_type="Reverse Delay")))

# ---------------- ATMOS SPECTRAL (SPECTRAL MORPH)
def spectral(**over):
    base = merge(
        {"mode": "ATMOS"},
        layer("a", engine="SYNTH", wave="Super Saw", harmonic=0.5, unison=5, detune=0.2, width=0.9, cutoff=2500, ftype="Low Pass 24"),
        layer("b", on=True, engine="WAVETABLE", wt_table="Ethereal", wt_pos=0.5, level=0.4, cutoff=3000),
        env(2.0, 3.0, 0.85, 6.0),
        {"sp_on": True, "sp_morph": 0.55, "sp_tone": 0.5, "sp_blur": 0.3},
        fx(reverb=0.5, rv_type="Cosmic Space", rv_decay=10.0), {"mo_amount": 0.3, "ms_volume": -8.0})
    base.update(over)
    return base
SP = "Atmos Spectral"
P("Spectral Light", SP, "Spectral", spectral(sp_emph=0.6, sp_tone=0.65, rv_type="Shimmer"))
P("Frozen Spectrum", SP, "Spectral", spectral(sp_freeze=True, sp_morph=0.7, v_hold=True))
P("Spectral Blur", SP, "Spectral", spectral(sp_blur=0.85, sp_smear=0.4))
P("Shifted Universe", SP, "Experimental", spectral(sp_shift=7.0, sp_morph=0.5, m_emotion=0.6))
P("Formant Shadows", SP, "Vocal", spectral(sp_formant=-5.0, sp_morph=0.65, **layer("a", wave="Spectral Wave")))
P("Harmonic Isolation", SP, "Spectral", spectral(sp_isolate=0.8, sp_emph=0.5, **layer("b", engine="NOISE", ntype="Cosmic Noise", level=0.5)))
P("Noise Spectrum", SP, "Noise", spectral(ms_volume=-2.0, sp_isolate=-0.5, sp_density=0.6, **layer("c", on=True, engine="NOISE", ntype="Pink", level=0.9, width=1.0), **layer("a", engine="NOISE", ntype="Stellar Wind")))
P("Dark Spectrum", SP, "Dark", spectral(mode="DARK ATMOS", sp_tone=0.25, sp_shift=-12.0, sp_morph=0.45, rv_type="Dark Space"))
P("Smeared Dreams", SP, "Ethereal", spectral(mode="ETHEREAL", sp_smear=0.7, sp_blur=0.5, **mods(("LFO 1", "Spectral Morph", 0.4)), l1_shape="Sine", l1_rate=0.05, l1_depth=0.6))
P("Spectral Evolution", SP, "Evolving", spectral(mode="EVOLVING", **mods(("Evolution", "Spectral Morph", 0.6)), **evolution(24.0, "S-Curve", 0.7)), CURVE_SWELL)

# ---------------- ATMOS TENSION (TENSION ENGINE)
def tension(**over):
    base = merge(
        {"mode": "CINEMATIC"},
        layer("a", engine="SYNTH", wave="Super Saw", harmonic=0.45, unison=5, detune=0.22, width=0.9, cutoff=1500, ftype="Low Pass 24", reso=0.2),
        layer("b", on=True, engine="NOISE", ntype="Stellar Wind", level=0.3, width=1.0),
        env(2.0, 3.0, 0.9, 5.0),
        {"tn_on": True, "tn_mode": "Rising Tension", "tn_rise": "8 Bars", "tn_amount": 0.6, "tn_intensity": 0.55},
        fx(reverb=0.5, rv_type="Cinematic", rv_decay=8.0, delay=0.2, dl_type="Diffuse Delay"), {"mo_amount": 0.25, "ms_volume": -8.0})
    base.update(over)
    return base
TN = "Atmos Tension"
P("Build Up Pressure", TN, "Tension", tension(tn_rise="16 Bars", tn_amount=0.75), CURVE_RISE)
P("Subtle Tension", TN, "Tension", tension(tn_mode="Subtle Tension", tn_amount=0.45, mode="ATMOS"))
P("Dark Pressure", TN, "Dark", tension(mode="DARK ATMOS", tn_mode="Dark Tension", **layer("a", oct=-1, cutoff=800), rv_type="Dark Space"))
P("Cinematic Climb", TN, "Cinematic", tension(tn_mode="Cinematic Tension", tn_rise="32 Bars", tn_amount=0.8), CURVE_RISE)
P("Harmonic Pressure", TN, "Tension", tension(tn_mode="Harmonic Pressure", tn_dissonance=0.55))
P("Suspended Space", TN, "Ethereal", tension(mode="ETHEREAL", tn_mode="Suspended Atmosphere", tn_amount=0.55, rv_type="Shimmer"))
P("Emotional Rise", TN, "Emotional", tension(tn_mode="Emotional Tension", m_emotion=0.75))
P("Riser Atmosphere", TN, "Melodic Techno", tension(tn_rise="4 Bars", tn_movement=0.6, tn_intensity=0.7, **fx(delay=0.3, dl_div="1/8D")))
P("Before the Drop", TN, "Progressive", tension(tn_rise="8 Bars", tn_amount=0.85, tn_movement=0.5, tn_resolution=0.25, **mods(("Tension", "Filter Cutoff", 0.4))), CURVE_RISE)
P("Endless Tension", TN, "Drone", tension(mode="DRONE", tn_mode="Dark Tension", tn_drift=0.7, v_hold=True))

# ---------------- ATMOS TONAL (TONALITY ENGINE)
def tonal(**over):
    base = merge(
        {"mode": "ETHEREAL"},
        layer("a", engine="SYNTH", wave="Harmonic Wave", harmonic=0.45, unison=3, detune=0.15, width=0.9, cutoff=3000, ftype="Low Pass 12"),
        env(2.5, 3.0, 0.85, 7.0),
        {"to_on": True, "to_root": "A", "to_scale": "Minor", "to_intervals": "Triad"},
        fx(chorus=0.25, reverb=0.6, rv_type="Shimmer", rv_decay=10.0, delay=0.25, dl_type="Ping Pong", dl_div="1/4D"), {"mo_amount": 0.3, "ms_volume": -9.0})
    base.update(over)
    return base
TO = "Atmos Tonal"
P("A Minor Universe", TO, "Emotional", tonal())
P("C Major Light", TO, "Ethereal", tonal(to_root="C", to_scale="Major", to_intervals="Sus2"))
P("Dorian Horizon", TO, "Melodic Techno", tonal(mode="ATMOS", to_root="D", to_scale="Dorian", to_intervals="Seventh"))
P("Phrygian Shadows", TO, "Dark", tonal(mode="DARK ATMOS", to_root="E", to_scale="Phrygian", to_intervals="Fifth", rv_type="Dark Space"))
P("Lydian Dreams", TO, "Ethereal", tonal(to_root="F", to_scale="Lydian", to_intervals="Ninth", to_octaves=1))
P("Pentatonic Sky", TO, "Pads", tonal(to_root="G", to_scale="Pentatonic", to_intervals="Sus4"))
P("Harmonic Minor Space", TO, "Cinematic", tonal(mode="CINEMATIC", to_root="B", to_scale="Harmonic Minor", to_intervals="Triad", to_octaves=1))
P("Atonal Matter", TO, "Experimental", tonal(mode="DRONE", to_atonal=True, to_intervals="Fifth", **layer("b", on=True, engine="NOISE", ntype="Deep Space", level=0.4)))

# ---------------- ATMOS MELODIC TECHNO (MIX FIT + DUCKING no tempo)
def techno(**over):
    base = merge(
        {"mode": "ATMOS"},
        layer("a", engine="SYNTH", wave="Super Saw", harmonic=0.5, unison=5, detune=0.2, width=0.9, cutoff=1800, ftype="Low Pass 24", reso=0.2, fenv=0.2),
        layer("b", on=True, engine="WAVETABLE", wt_table="Atmos", wt_pos=0.4, wt_drift=0.25, level=0.4, cutoff=2500),
        env(0.8, 2.0, 0.85, 3.0),
        {"mf_on": True, "mf_lowclean": 160.0, "mf_duck": 0.55, "mf_duckmode": "BPM", "mf_duckrate": "1/4", "mf_attack": 5.0, "mf_release": 180.0},
        {"l1_shape": "Sine", "l1_sync": True, "l1_div": "2 Bars", "l1_depth": 0.4}, mods(("LFO 1", "Filter Cutoff", 0.35)),
        fx(delay=0.3, dl_type="Ping Pong", dl_div="1/8D", dl_fb=0.45, reverb=0.45, rv_type="Warm Hall", rv_decay=5.0), {"mo_amount": 0.25, "ms_volume": -8.0})
    base.update(over)
    return base
MT = "Atmos Melodic Techno"
P("Afterhours Atmos", MT, "Melodic Techno", techno())
P("Pumping Horizon", MT, "Melodic Techno", techno(mf_duck=0.75))
P("Warehouse Air", MT, "Melodic Techno", techno(mode="DARK ATMOS", **layer("a", oct=-1, cutoff=900, ftype="Ladder", reso=0.35), mf_duckband="Lows", rv_type="Dark Space"))
P("Hypnotic Pulse", MT, "Hypnotic", techno(mf_duckrate="1/8", mf_duck=0.45, **layer("b", engine="NOISE", ntype="Electrical Atmos", level=0.25)))
P("Melodic Universe", MT, "Melodic Techno", techno(to_on=True, to_root="A", to_scale="Minor", to_intervals="Triad"))
P("Night Drive", MT, "Melodic Techno", techno(**layer("a", wave="Saw"), **fx(drive=0.3, dr_type="Tape"), mf_presence=0.3))
P("Sidechain Atmos", MT, "Melodic Techno", techno(mf_duckmode="Sidechain", mf_duck=0.7, mf_release=220.0))
P("MIDI Pump", MT, "Melodic Techno", techno(mf_duckmode="MIDI (canal 16)", mf_duck=0.7))
P("Deep Underground", MT, "Melodic Techno", techno(mode="DARK ATMOS", mf_background=0.4, **layer("b", engine="NOISE", ntype="Industrial Texture", level=0.3)))
P("Peak Time Light", MT, "Melodic Techno", techno(mode="ETHEREAL", rv_type="Shimmer", mf_air=0.4, m_emotion=0.75))
P("Rolling Particles", MT, "Granular", techno(pt_on=True, pt_mode="Cosmic Dust", pt_mix=0.4, pt_grain=90))
P("Dark Groove Atmos", MT, "Dark", techno(mode="DARK ATMOS", mf_duckrate="1/2", tn_on=True, tn_mode="Dark Tension", tn_amount=0.4))

# ---------------- ATMOS PROGRESSIVE
def progressive(**over):
    base = merge(
        {"mode": "EVOLVING"},
        layer("a", engine="SYNTH", wave="Harmonic Wave", harmonic=0.4, unison=5, detune=0.2, width=0.9, cutoff=1400, ftype="Low Pass 24", reso=0.15),
        layer("c", on=True, engine="WAVETABLE", wt_table="Evolving", wt_drift=0.5, level=0.45, cutoff=3000, width=1.0),
        env(2.0, 3.0, 0.85, 5.0), evolution(4.0, "S-Curve", 0.7, "Loop", "Transport Sync", "32 Bars"),
        mods(("Evolution", "Filter Cutoff", 0.45), ("Evolution", "Wavetable Position", 0.5)),
        {"mf_on": True, "mf_lowclean": 120.0},
        fx(delay=0.3, dl_type="Ping Pong", dl_div="1/4D", reverb=0.5, rv_type="Cosmic Space", rv_decay=9.0), {"mo_amount": 0.3, "ms_volume": -8.0})
    base.update(over)
    return base
PG = "Atmos Progressive"
P("Progressive Journey", PG, "Progressive", progressive(), CURVE_RISE)
P("Slow Unfolding", PG, "Progressive", progressive(evo_bars="64 Bars"), CURVE_SWELL)
P("Progressive Light", PG, "Progressive", progressive(mode="ETHEREAL", rv_type="Shimmer"))
P("Sunrise Progression", PG, "Emotional", progressive(m_emotion=0.8, to_on=True, to_root="D", to_scale="Major", to_intervals="Sus2"), CURVE_RISE)
P("Endless Groove", PG, "Hypnotic", progressive(mf_duck=0.4, mf_duckrate="1/4"))
P("Deep Progression", PG, "Progressive", progressive(mode="DARK ATMOS", **layer("a", oct=-1, cutoff=900)))
P("Layered Journey", PG, "Progressive", progressive(**layer("b", on=True, engine="GRANULAR", smp_src="Soft Choir", gr_size=400, gr_density=16, level=0.35)), CURVE_WAVES)
P("Tension Journey", PG, "Tension", progressive(tn_on=True, tn_mode="Rising Tension", tn_rise="16 Bars", tn_amount=0.6), CURVE_RISE)

# ---------------- ATMOS BACKGROUND (MIX FIT: atras dos elementos principais)
def background(**over):
    base = merge(
        {"mode": "ATMOS"},
        layer("a", engine="SYNTH", wave="Harmonic Wave", harmonic=0.3, unison=3, detune=0.18, width=1.0, cutoff=1500, ftype="Low Pass 24"),
        layer("b", on=True, engine="NOISE", ntype="Pink", level=0.3, ncolor=-0.3, width=1.0),
        env(3.0, 3.0, 0.9, 7.0),
        {"mf_on": True, "mf_background": 0.6, "mf_lowclean": 220.0, "mf_distance": 0.3},
        fx(reverb=0.55, rv_type="Warm Hall", rv_decay=8.0), {"mo_amount": 0.3, "ms_volume": -8.0})
    base.update(over)
    return base
BG = "Atmos Background"
P("Behind the Mix", BG, "Background", background())
P("Distant Room", BG, "Background", background(mf_distance=0.7, rv_decay=12.0))
P("Air Behind", BG, "Background", background(mf_air=0.5, **layer("b", ntype="Organic Air", level=0.45)))
P("Clean Low End", BG, "Background", background(ms_volume=-2.0, mf_lowclean=300.0, mf_presence=0.3))
P("Vocal Space", BG, "Background", background(mf_presence=-0.6, mf_background=0.5, mode="ETHEREAL"))
P("Under the Kick", BG, "Background", background(mf_duck=0.5, mf_duckmode="BPM", mf_duckrate="1/4", mf_duckband="Lows"))
P("Soft Bed", BG, "Pads", background(**layer("a", wave="Triangle"), m_depth=0.6))
P("Far Horizon", BG, "Soundscapes", background(mf_distance=0.85, rv_type="Cosmic Space", rv_decay=14.0))

# ---------------- ATMOS NOISE
def noise(**over):
    base = merge(
        {"mode": "ORGANIC"},
        layer("a", engine="NOISE", ntype="Cosmic Noise", level=1.0, width=1.0, ftype="Low Pass 12", cutoff=4500, reso=0.15, nmove=0.5),
        layer("b", on=True, engine="NOISE", ntype="Pink", level=0.9, width=1.0, ftype="Low Pass 12", cutoff=3000, ncolor=-0.3),
        layer("c", on=True, engine="NOISE", ntype="Brown", level=0.9, width=1.0, ftype="Low Pass 12", cutoff=1800),
        env(1.5, 2.0, 0.9, 5.0), {"l1_shape": "Smooth Random", "l1_rate": 0.15, "l1_depth": 0.5}, mods(("LFO 1", "Filter Cutoff", 0.4)),
        fx(reverb=0.5, rv_type="Cosmic Space", rv_decay=8.0), {"mo_amount": 0.5, "ms_volume": -1.0})
    base.update(over)
    return base
NZ = "Atmos Noise"
P("Stellar Wind Noise", NZ, "Noise", noise(**layer("a", ntype="Stellar Wind")))
P("Deep Space Noise", NZ, "Noise", noise(mode="DARK ATMOS", **layer("a", ntype="Deep Space", ftype="Low Pass 24", cutoff=700), rv_type="Dark Space"))
P("Breathing Static", NZ, "Breathing", noise(**layer("a", ntype="Breathing Noise")))
P("Ocean Noise", NZ, "Soundscapes", noise(**layer("a", ntype="Oceanic Texture", ftype="Low Pass 12", cutoff=2500)))
P("Electric Air", NZ, "Noise", noise(**layer("a", ntype="Electrical Atmos"), **fx(delay=0.25, dl_type="Ping Pong", dl_div="1/8")))
P("Alien Signal", NZ, "Experimental", noise(**layer("a", ntype="Alien Noise", reso=0.3), **layer("b", level=0.6), sp_on=True, sp_morph=0.4, sp_shift=5.0))
P("Industrial Haze", NZ, "Dark", noise(mode="DARK ATMOS", **layer("a", ntype="Industrial Texture"), **fx(drive=0.3, dr_type="Harmonic Drive")))
P("Analog Dust Field", NZ, "Background", noise(**layer("a", ntype="Analog Dust"), **layer("d", on=True, engine="SYNTH", wave="Sine", oct=-1, level=0.5, cutoff=500)))

# ---------------- ATMOS PADS
def pads(**over):
    base = merge(
        {"mode": "ATMOS"},
        layer("a", engine="SYNTH", wave="Super Saw", harmonic=0.4, unison=7, detune=0.22, width=1.0, cutoff=2200, ftype="Low Pass 24", reso=0.12),
        layer("c", on=True, engine="SYNTH", wave="Harmonic Wave", oct=1, level=0.3, harmonic=0.5, width=1.0, cutoff=5000),
        env(1.2, 2.5, 0.85, 4.0), {"l2_shape": "Sine", "l2_rate": 0.12, "l2_depth": 0.3, "l2_voice": True},
        mods(("LFO 2", "Layer Pan", 0.3)),
        fx(chorus=0.35, reverb=0.5, rv_type="Warm Hall", rv_decay=6.0), {"mo_amount": 0.25, "ms_volume": -8.0})
    base.update(over)
    return base
PD = "Atmos Pads"
P("Wide Pad Universe", PD, "Pads", pads())
P("Warm Analog Pad", PD, "Pads", pads(**layer("a", wave="Saw", drift=0.6, cutoff=1500), **fx(drive=0.15, dr_type="Tube")))
P("Glass Pad", PD, "Pads", pads(mode="ETHEREAL", **layer("c", on=True, engine="SAMPLE", smp_src="Glass Bell", oct=0, smp_track=True, smp_loop=True, level=0.35), rv_type="Shimmer"))
P("Dark Pad Matter", PD, "Dark", pads(mode="DARK ATMOS", **layer("a", oct=-1, cutoff=900, ftype="Ladder"), rv_type="Dark Space"))
P("Choir Pad", PD, "Vocal", pads(**layer("c", on=True, engine="GRANULAR", smp_src="Soft Choir", oct=0, gr_size=350, gr_density=20, level=0.45)))
P("Wavetable Pad", PD, "Pads", pads(**layer("a", engine="WAVETABLE", wt_table="Ethereal", wt_drift=0.4, wt_stereo=0.5)))
P("Per Voice Motion", PD, "Hypnotic", pads(l1_shape="Smooth Random", l1_rate=0.3, l1_depth=0.5, l1_voice=True, **mods(("LFO 1", "Filter Cutoff", 0.35), ("LFO 2", "Layer Pan", 0.4))))
P("Emotional Strings Pad", PD, "Emotional", pads(m_emotion=0.8, **layer("a", wave="Saw", unison=5), **env(2.5, 3.0, 0.9, 6.0)), CURVE_SWELL)


# ================================================================== v1.1: EPINOX SIGNATURE (para usar ao vivo nos sets)
SG = "EPINOX Signature"
P("EPINOX Intro Horizon", SG, "Melodic Techno", techno(mode="ETHEREAL", **env(3.0, 3.0, 0.9, 6.0), mf_duck=0.3, rv_type="Shimmer", m_space=0.8), CURVE_RISE)
P("EPINOX Breakdown Light", SG, "Emotional", tonal(to_root="A", to_scale="Minor", to_intervals="Seventh", m_emotion=0.85, rv_decay=12.0), CURVE_SWELL)
P("EPINOX Riser 16", SG, "Tension", tension(tn_rise="16 Bars", tn_amount=0.9, tn_movement=0.6, **mods(("Tension", "Filter Cutoff", 0.5))), CURVE_RISE)
P("EPINOX Riser 8", SG, "Tension", tension(tn_rise="8 Bars", tn_amount=0.85, tn_mode="Cinematic Tension", **layer("b", ntype="Stellar Wind", level=0.5)), CURVE_RISE)
P("EPINOX Drop Air", SG, "Melodic Techno", techno(mf_duck=0.7, mf_air=0.4, **layer("b", engine="NOISE", ntype="Organic Air", level=0.4)))
P("EPINOX Afterhours", SG, "Melodic Techno", techno(mode="DARK ATMOS", **layer("a", oct=-1, cutoff=1100, ftype="Ladder", reso=0.3), mf_duckband="Lows", rv_type="Dark Space"))
P("EPINOX Warehouse Fog", SG, "Dark", noise(mode="DARK ATMOS", **layer("a", ntype="Industrial Texture"), mf_on=True, mf_duck=0.5, mf_duckmode="BPM", mf_duckrate="1/4", rv_type="Dark Space"))
P("EPINOX Sunrise Set", SG, "Progressive", progressive(mode="ETHEREAL", to_on=True, to_root="D", to_scale="Major", to_intervals="Sus2", m_emotion=0.8), CURVE_RISE)
P("EPINOX Transition Wash", SG, "Soundscapes", spectral(sp_blur=0.8, sp_smear=0.5, **fx(reverb=0.7, rv_type="Cosmic Space", rv_decay=14.0)), CURVE_SWELL)
P("EPINOX Kick Space", SG, "Background", background(mf_duck=0.8, mf_duckmode="BPM", mf_duckrate="1/4", mf_duckband="Low-Mids", mf_release=160.0))
P("EPINOX Peak Shimmer", SG, "Ethereal", techno(mode="ETHEREAL", rv_type="Shimmer", rv_decay=10.0, m_emotion=0.8, mf_air=0.5, pt_on=True, pt_mode="Harmonic Dust", pt_mix=0.35))
P("EPINOX Hypnotic Bed", SG, "Hypnotic", pads(mf_on=True, mf_duck=0.45, mf_duckmode="BPM", mf_duckrate="1/8", l1_shape="Sine", l1_sync=True, l1_div="1 Bar", l1_depth=0.5,
    **mods(("LFO 1", "Filter Cutoff", 0.3))))
P("EPINOX Dark Tunnel", SG, "Dark", wavetable(mode="DARK ATMOS", **layer("a", wt_table="Dark", oct=-1, cutoff=700), tn_on=True, tn_mode="Dark Tension", tn_amount=0.5, rv_type="Dark Space"))
P("EPINOX Pressure Pad", SG, "Pads", pads(**mods(("Note Pressure", "Filter Cutoff", 0.55), ("Note Pressure", "Spectral Morph", 0.4)), sp_on=True, sp_morph=0.2))
P("EPINOX Slide Filter", SG, "Melodic Techno", techno(mpe_on=True, **mods(("Slide (CC74)", "Filter Cutoff", 0.6), ("Note Pressure", "Layer Volume", 0.25))))
P("EPINOX Granular Voice", SG, "Granular", pads(**layer("a", engine="GRANULAR", smp_src="Soft Choir", gr_size=300, gr_density=24, gr_posrand=0.3, gr_spread=0.8),
    pt_on=True, pt_mode="Nebula Cloud", pt_mix=0.3))
P("EPINOX Spectral Drop", SG, "Spectral", spectral(sp_align=True, sp_morph=0.65, sp_emph=0.5, sp_tone=0.6, mf_on=True, mf_duck=0.5, mf_duckmode="BPM"))
P("EPINOX Closing Credits", SG, "Cinematic", tension(mode="CINEMATIC", tn_mode="Emotional Tension", tn_amount=0.35, to_on=True, to_root="C", to_scale="Minor", to_intervals="Triad",
    rv_decay=16.0), CURVE_SWELL)
P("EPINOX Signature Pad", SG, "Pads", pads(mode="ATMOS", **layer("b", on=True, engine="WAVETABLE", wt_table="Atmos", wt_drift=0.4, level=0.45), sp_on=True, sp_morph=0.25,
    pt_on=True, pt_mode="Cosmic Dust", pt_mix=0.25))
P("EPINOX Night Drive Atmos", SG, "Melodic Techno", techno(**layer("a", wave="Saw"), **fx(drive=0.25, dr_type="Tape"), to_on=True, to_root="F", to_scale="Minor", to_intervals="Fifth"))


# ================================================================== v1.2: ATMOS TECHNO (50 presets para pista)
TK = "Atmos Techno"
# ---- Peak Time (energia, brilho, ducking no tempo)
P("Peak Time Horizon", TK, "Peak Time", techno(m_emotion=0.7, mf_duck=0.65, mf_air=0.3, rv_type="Shimmer", rv_decay=7.0))
P("Main Room Light", TK, "Peak Time", techno(mode="ETHEREAL", **layer("a", unison=7, detune=0.28, cutoff=2600), mf_duck=0.6, m_space=0.75))
P("Festival Sky", TK, "Peak Time", techno(**layer("b", engine="WAVETABLE", wt_table="Ethereal", wt_drift=0.5, level=0.5), pt_on=True, pt_mode="Harmonic Dust", pt_mix=0.3, mf_duck=0.55))
P("Laser Atmosphere", TK, "Peak Time", techno(**layer("a", wave="Square", harmonic=0.6, cutoff=3000), **fx(delay=0.35, dl_div="1/16", dl_fb=0.5), mf_duck=0.5))
P("Hands Up Air", TK, "Peak Time", techno(mode="ETHEREAL", **layer("b", engine="NOISE", ntype="Organic Air", level=0.45), mf_air=0.5, mf_duck=0.7), CURVE_RISE)
# ---- Hard Techno (escuro, drive, ducking forte)
P("Hard Pressure", TK, "Hard Techno", techno(mode="DARK ATMOS", **layer("a", wave="Saw", oct=-1, cutoff=1400, ftype="Ladder", reso=0.35, fdrive=0.35), **fx(drive=0.45, dr_type="Harmonic Drive"), mf_duck=0.8, mf_duckrate="1/4"))
P("Distorted Cathedral", TK, "Hard Techno", techno(mode="DARK ATMOS", **fx(drive=0.5, dr_type="Tube", reverb=0.6), rv_type="Dark Space", rv_decay=9.0, mf_duck=0.75))
P("Schranz Fog", TK, "Hard Techno", noise(mode="DARK ATMOS", **layer("a", ntype="Industrial Texture", cutoff=3000), **fx(drive=0.45, dr_type="Analog"), mf_on=True, mf_duck=0.85, mf_duckmode="BPM", mf_duckrate="1/8"))
P("Rave Siren Pad", TK, "Hard Techno", techno(**layer("a", wave="Pulse", harmonic=0.7, cutoff=2400), l1_shape="Triangle", l1_sync=True, l1_div="1 Bar", l1_depth=0.6, **mods(("LFO 1", "Oscillator Pitch", 0.08)), mf_duck=0.7))
P("Bunker Drive", TK, "Hard Techno", wavetable(mode="DARK ATMOS", **layer("a", wt_table="Metallic", oct=-1, cutoff=1200), **fx(drive=0.4, dr_type="Tape"), mf_on=True, mf_duck=0.8, mf_duckband="Lows"))
# ---- Warehouse (escuro, reverb grande, graves limpos)
P("Warehouse Ceiling", TK, "Warehouse", background(mode="DARK ATMOS", mf_duck=0.6, mf_duckmode="BPM", mf_duckrate="1/4", rv_type="Dark Space", rv_decay=11.0))
P("Concrete Room", TK, "Warehouse", noise(mode="DARK ATMOS", **layer("a", ntype="Deep Space"), **layer("d", on=True, engine="SYNTH", wave="Sine", oct=-1, level=0.4, cutoff=300), mf_on=True, mf_lowclean=140.0, mf_duck=0.5))
P("Steel Beams", TK, "Warehouse", wavetable(mode="DARK ATMOS", **layer("a", wt_table="Metallic", wt_pos=0.6, cutoff=1800), **layer("b", ntype="Metallic Noise", level=0.35), mf_on=True, mf_duck=0.55, rv_type="Dark Space"))
P("Smoke Machine", TK, "Warehouse", spectral(mode="DARK ATMOS", sp_blur=0.7, sp_tone=0.35, **layer("b", engine="NOISE", ntype="Analog Dust", level=0.4), mf_on=True, mf_duck=0.5, mf_duckmode="BPM"))
P("Strobe Shadows", TK, "Warehouse", techno(mode="DARK ATMOS", l1_shape="Square", l1_sync=True, l1_div="1/8", l1_depth=0.5, **mods(("LFO 1", "Filter Cutoff", 0.3)), mf_duck=0.6))
# ---- Hypnotic (movimento repetitivo, sincronizado)
P("Hypnotic Loop", TK, "Hypnotic", techno(l1_shape="Sine", l1_sync=True, l1_div="1/4", l1_depth=0.5, **mods(("LFO 1", "Filter Cutoff", 0.25)), mf_duck=0.45, mf_duckrate="1/8"))
P("Trance State", TK, "Hypnotic", pads(mf_on=True, mf_duck=0.5, mf_duckmode="BPM", mf_duckrate="1/4", l1_shape="Triangle", l1_sync=True, l1_div="2 Bars", l1_depth=0.6, **mods(("LFO 1", "Harmonic Content", 0.35))))
P("Rolling Hypnosis", TK, "Hypnotic", techno(**layer("a", engine="GRANULAR", smp_src="Deep Pad", gr_size=180, gr_density=30, gr_scan=0.4), pt_on=True, pt_mode="Organic Flow", pt_mix=0.3, mf_duck=0.5))
P("Spiral Mind", TK, "Hypnotic", wavetable(**layer("a", wt_table="Evolving", wt_drift=0.7), l1_shape="Saw Up", l1_sync=True, l1_div="1 Bar", l1_depth=0.5, **mods(("LFO 1", "Wavetable Position", 0.5)), mf_on=True, mf_duck=0.5))
P("Endless Corridor", TK, "Hypnotic", tension(mode="ATMOS", tn_mode="Subtle Tension", tn_rise="32 Bars", tn_amount=0.5, tn_movement=0.5, mf_on=True, mf_duck=0.45, mf_duckmode="BPM"), CURVE_RISE)
# ---- Dub Techno (acordes abafados, delay, chorus)
P("Dub Chord Space", TK, "Dub Techno", techno(**layer("a", wave="Saw", cutoff=900, ftype="Low Pass 24", reso=0.2), to_on=True, to_root="D", to_scale="Minor", to_intervals="Seventh",
    **fx(chorus=0.4, delay=0.45, dl_type="Tape", dl_div="1/4D", dl_fb=0.65, reverb=0.5), mf_duck=0.35))
P("Basic Channel Fog", TK, "Dub Techno", techno(**layer("a", wave="Harmonic Wave", cutoff=750), **layer("b", engine="NOISE", ntype="Analog Dust", level=0.35), to_on=True, to_root="A", to_scale="Minor", to_intervals="Ninth",
    **fx(delay=0.5, dl_type="Analog", dl_div="1/8D", dl_fb=0.7, dl_highcut=3000.0), mf_duck=0.3))
P("Echo Chamber", TK, "Dub Techno", pads(**layer("a", cutoff=1100), to_on=True, to_root="F", to_scale="Minor", to_intervals="Seventh", **fx(delay=0.55, dl_type="Tape", dl_div="1/4D", dl_fb=0.75), mf_on=True, mf_duck=0.3))
P("Vinyl Dub", TK, "Dub Techno", sample(**layer("a", smp_src="Deep Pad", cutoff=1400), **layer("b", engine="SAMPLE", smp_src="Vinyl Air", smp_track=False, level=0.4),
    **fx(delay=0.45, dl_type="Tape", dl_div="1/8D", dl_fb=0.6), mf_on=True, mf_duck=0.35))
P("Submerged Chords", TK, "Dub Techno", techno(mode="DARK ATMOS", **layer("a", wave="Saw", cutoff=600, reso=0.25), to_on=True, to_root="C", to_scale="Dorian", to_intervals="Seventh", **fx(delay=0.5, dl_div="1/4D", dl_fb=0.7), mf_duck=0.4))
# ---- Minimal (pouco, espaco, detalhe)
P("Minimal Air", TK, "Minimal", background(**layer("a", wave="Sine", unison=1, cutoff=2500), **layer("b", ntype="Organic Air", level=0.4), mf_duck=0.4, mf_duckmode="BPM", mf_duckrate="1/8"))
P("Click Space", TK, "Minimal", noise(**layer("a", ntype="Analog Dust", level=0.7), **layer("d", on=True, engine="SYNTH", wave="Triangle", oct=0, level=0.4, cutoff=1500), mf_on=True, mf_duck=0.4, mf_duckrate="1/16"))
P("Micro Movement", TK, "Minimal", pads(**layer("a", wave="Triangle", unison=3, cutoff=1600), l1_shape="Smooth Random", l1_rate=0.6, l1_depth=0.3, l1_voice=True, **mods(("LFO 1", "Layer Pan", 0.4)), mf_on=True, mf_duck=0.35))
P("Thin Line", TK, "Minimal", spectral(**layer("a", wave="Sine", unison=1), sp_isolate=0.6, sp_emph=0.6, mf_on=True, mf_duck=0.35, mf_duckmode="BPM"))
P("Glass Minimal", TK, "Minimal", sample(**layer("a", smp_src="Glass Bell", smp_loop=True), **fx(delay=0.35, dl_div="1/8D", dl_fb=0.5), mf_on=True, mf_duck=0.4, mf_duckmode="BPM"))
# ---- Industrial (metal, ruido, rasgado)
P("Industrial Cathedral", TK, "Industrial", wavetable(mode="DARK ATMOS", **layer("a", wt_table="Metallic", cutoff=2200), **layer("b", ntype="Industrial Texture", level=0.5), **fx(drive=0.35, dr_type="Harmonic Drive"), rv_type="Dark Space"))
P("Machine Breath", TK, "Industrial", noise(mode="DARK ATMOS", **layer("a", ntype="Breathing Noise"), **layer("b", ntype="Metallic Noise", level=0.6), mf_on=True, mf_duck=0.55, mf_duckmode="BPM"))
P("Factory Drone", TK, "Industrial", wavetable(mode="DRONE", **layer("a", wt_table="Metallic", oct=-1, cutoff=900), v_hold=True, **fx(drive=0.3, dr_type="Tape"), rv_type="Dark Space"))
P("Scrap Metal Air", TK, "Industrial", sample(mode="DARK ATMOS", **layer("a", smp_src="Metal Scrape", smp_rev=True, cutoff=3000), **layer("b", engine="NOISE", ntype="Industrial Texture", level=0.4), mf_on=True, mf_duck=0.5))
P("Electric Grid", TK, "Industrial", noise(**layer("a", ntype="Electrical Atmos", reso=0.3), **fx(delay=0.3, dl_div="1/16", dl_fb=0.45, drive=0.25), mf_on=True, mf_duck=0.55, mf_duckrate="1/8"))
# ---- Acid (ressonancia, filtro mexendo)
P("Acid Atmosphere", TK, "Acid", techno(**layer("a", wave="Saw", unison=1, cutoff=900, ftype="Ladder", reso=0.5, fenv=0.4), l1_shape="Sine", l1_sync=True, l1_div="2 Bars", l1_depth=0.6, **mods(("LFO 1", "Filter Cutoff", 0.45)), mf_duck=0.5))
P("303 Ghost", TK, "Acid", techno(mode="DARK ATMOS", **layer("a", wave="Square", unison=1, cutoff=700, ftype="Ladder", reso=0.55), l1_shape="Sample & Hold", l1_sync=True, l1_div="1/8", l1_depth=0.4, **mods(("LFO 1", "Filter Cutoff", 0.35)), mf_duck=0.5))
P("Acid Rain Pad", TK, "Acid", pads(**layer("a", wave="Saw", cutoff=1200, ftype="Ladder", reso=0.45), l1_shape="Triangle", l1_sync=True, l1_div="4 Bars", l1_depth=0.7, **mods(("LFO 1", "Filter Cutoff", 0.5)), mf_on=True, mf_duck=0.45))
P("Squelch Space", TK, "Acid", spectral(**layer("a", wave="Saw", unison=5, level=1.0, ftype="Ladder", cutoff=1400, reso=0.45), **layer("b", level=0.9), sp_emph=0.5, sp_shift=5.0, ms_volume=-2.0, mf_on=True, mf_duck=0.5, mf_duckmode="BPM"))
P("Acid Riser", TK, "Acid", tension(**layer("a", wave="Saw", ftype="Ladder", reso=0.45), tn_mode="Rising Tension", tn_rise="8 Bars", tn_amount=0.8, **mods(("Tension", "Filter Cutoff", 0.55))), CURVE_RISE)
# ---- Detroit (calor, acordes, alma)
P("Detroit Strings", TK, "Detroit", pads(**layer("a", wave="Saw", unison=5, cutoff=2000), to_on=True, to_root="F", to_scale="Minor", to_intervals="Seventh", mf_on=True, mf_duck=0.4, mf_duckmode="BPM", m_emotion=0.75))
P("Motor City Soul", TK, "Detroit", techno(mode="ETHEREAL", **layer("a", wave="Harmonic Wave"), to_on=True, to_root="A#", to_scale="Dorian", to_intervals="Ninth", **fx(chorus=0.35), mf_duck=0.4))
P("Future Detroit", TK, "Detroit", wavetable(mode="ETHEREAL", **layer("a", wt_table="Cinematic", wt_drift=0.4), to_on=True, to_root="E", to_scale="Minor", to_intervals="Seventh", mf_on=True, mf_duck=0.4))
P("Night Factory Soul", TK, "Detroit", tonal(mode="ATMOS", to_root="G", to_scale="Dorian", to_intervals="Seventh", **fx(drive=0.2, dr_type="Tape"), mf_on=True, mf_duck=0.4, mf_duckmode="BPM"))
P("Electric Sunset", TK, "Detroit", progressive(mode="ETHEREAL", to_on=True, to_root="C", to_scale="Major", to_intervals="Seventh", mf_duck=0.4, m_emotion=0.8), CURVE_SWELL)
# ---- Build-ups e breakdowns de techno
P("Techno Riser 32", TK, "Tension", tension(tn_rise="32 Bars", tn_amount=0.9, tn_intensity=0.7, **layer("b", ntype="Stellar Wind", level=0.5), **mods(("Tension", "Filter Cutoff", 0.5), ("Tension", "Reverb Mix", 0.3))), CURVE_RISE)
P("Snare Roll Air", TK, "Tension", noise(**layer("a", ntype="White", ftype="High Pass 12", cutoff=1500), tn_on=True, tn_mode="Rising Tension", tn_rise="8 Bars", tn_amount=0.85, tn_movement=0.8), CURVE_RISE)
P("Drop Vacuum", TK, "Tension", spectral(sp_freeze=False, sp_morph=0.7, sp_blur=0.6, tn_on=True, tn_mode="Dark Tension", tn_rise="4 Bars", tn_amount=0.8, tn_resolution=0.15), CURVE_RISE)
P("Breakdown Universe", TK, "Breakdown", tonal(mode="ETHEREAL", to_root="A", to_scale="Minor", to_intervals="Triad", to_octaves=1, rv_decay=14.0, m_space=0.85, m_emotion=0.8), CURVE_SWELL)
P("Before The Kick Returns", TK, "Breakdown", tension(mode="CINEMATIC", tn_mode="Emotional Tension", tn_rise="16 Bars", tn_amount=0.7, to_on=True, to_root="D", to_scale="Minor", to_intervals="Sus2"), CURVE_RISE)

# ================================================================== tags (navegador de presets)
def auto_tags(name, family, cat, v):
    t = set()
    t.add(cat.lower())
    fam = family.replace("Atmos ", "").lower()
    if fam not in ("init", "foundation"):
        t.add(fam)
    mode = str(v.get("mode", "ATMOS"))
    t.add({"DARK ATMOS": "dark", "ETHEREAL": "bright", "DRONE": "drone", "CINEMATIC": "cinematic", "ORGANIC": "organic",
           "EVOLVING": "evolving", "GRANULAR": "granular"}.get(mode, "atmos"))
    if cat in ("Melodic Techno", "Progressive", "Hypnotic", "Peak Time", "Hard Techno", "Warehouse", "Dub Techno", "Minimal", "Industrial", "Acid", "Detroit") \
            or family in ("Atmos Melodic Techno", "Atmos Progressive", "Atmos Techno"):
        t.add("techno")
    if v.get("mf_duck", 0) > 0:
        t.add("ducking")
    if v.get("tn_on"):
        t.add("tension")
    if v.get("sp_on"):
        t.add("spectral")
    if v.get("pt_on"):
        t.add("particles")
    if v.get("v_hold"):
        t.add("drone")
    if v.get("mpe_on") or any(str(v.get("mx%d_src" % k, "")) in ("Note Pressure", "Slide (CC74)") for k in range(1, 9)):
        t.add("mpe")
    eng = {str(v.get(l + "_engine", "SYNTH")) for l in "abcd" if v.get(l + "_on", l == "a")}
    for e, tag in (("NOISE", "noise"), ("WAVETABLE", "wavetable"), ("GRANULAR", "granular"), ("SAMPLE", "sample")):
        if e in eng:
            t.add(tag)
    if family == "EPINOX Signature":
        t.add("signature")
        t.add("live")
    return ",".join(sorted(t))

# ================================================================== nivel padronizado
# tools/preset_levels.txt (gerado por tools/calibrate_levels.cpp): ajuste de MASTER VOLUME por preset (alvo -20 dBFS RMS)
LEVELS = {}
lv = os.path.join(HERE, "preset_levels.txt")
if os.path.exists(lv):
    for line in open(lv, encoding="utf-8"):
        if "=" in line:
            k, v = line.rstrip("\n").rsplit("=", 1)
            LEVELS[k] = float(v)
EFFECTIVE = {}
for i, (name, family, cat, values, curve) in enumerate(PRESETS):
    if name in LEVELS:
        base = values.get("ms_volume", -6.0)
        values = dict(values)
        values["ms_volume"] = max(-30.0, min(6.0, base + LEVELS[name]))
        EFFECTIVE[name] = values["ms_volume"] - base
        PRESETS[i] = (name, family, cat, values, curve)
# o ajuste guardado nunca passa do que o MASTER VOLUME (-30..+6 dB) consegue aplicar: assim a calibracao converge
if any(abs(EFFECTIVE[n] - LEVELS[n]) > 1e-6 for n in EFFECTIVE):
    with open(lv, "w", encoding="utf-8") as f:
        for n, v in LEVELS.items():
            f.write("%s=%g\n" % (n, EFFECTIVE.get(n, v)))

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
lines.append("    const char* tags;   // separadas por virgula (navegador de presets)")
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
    lines.append("    {%s, %s, %s, %s, kPV%d, %d, kPC%d, %d}," % (cstr(name), cstr(family), cstr(cat), cstr(auto_tags(name, family, cat, values)), i, len(values), i, len(curve)))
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
