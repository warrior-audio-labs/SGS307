# SGS 307 Design — Quad Control Voltage Processor

Build-ready design based on the Model 256e specification in the workspace guidelines (`Buchla Modulation Design Spec.md`, Model 256e section) plus owner decisions locked during co-design on 2026-12-11. Items labelled **clone decision** are deliberate choices where sources are silent; implement as written.

## 1. Identity and packaging

- Module spoken name: **SGS 307**. Description field subtitle: "Quad Control Voltage Processor — four CV selectors, multipliers and transfer functions, in the Buchla 256e manner."
- Plugin slug: `SGS307`. Brand: Warrior Audio Labs. Test build file: `SGS307-mac-arm64.vcvplugin`.
- Package lives in `SGS Buchla-style Modules/SGS307/`. Pure CV module, no audio path. Monophonic per section (channel 1 only if a polyphonic cable arrives).

## 2. Panel

- Size: **28HP wide (420 px) × standard Rack height (380 px)**.
- Layout: four vertical strips A, B, C, D. Strip centres x = 52, 157, 262, 367.
- Per-strip centres (add strip centre x):
  - Input A1 jack (−22, 52), Input A2 jack (+22, 52).
  - Selector knob (0, 104).
  - In Select CV jack (−22, 152), In Select CV Attenuverter knob (+22, 152).
  - Output at 0 Volts knob (−26, 208), Output at 10 Volts knob (+26, 208).
  - Breakpoint switch (CKSS) (0, 256).
  - Breakpoint In knob (−26, 296), Breakpoint Out knob (+26, 296).
  - Output jack (0, 340).
- Screws: standard four corners. SVG (`res/SGS307.svg`, 420×380): title "SGS 307", subtitle "Quad Control Voltage Processor", strip letters A–D and small labels (A1, A2, Select, In Sel, Out 0V, Out 10V, Break, In, Out, Output). All text inside panel; artwork secondary.
- Widget creation order is the §4 tab order, independent of coordinates.

## 3. Architecture summary

Each of four identical sections: two CV inputs A1/A2 are crossfaded by a selector knob (or multiplied when A1 is unpatched, §7), then the result passes through a piecewise-linear transfer function defined by Output at 0 Volts, optional Breakpoint (In/Out), and Output at 10 Volts. Default settings are transparent.

## 4. Tab order (creation order, exact)

Per section A, B, C, D: Input A1 port, Input A2 port, Selector knob, In Select CV Input port, In Select CV Attenuverter knob, Output at 0 Volts knob, Output at 10 Volts knob, Breakpoint switch, Breakpoint In knob, Breakpoint Out knob, Output port.

Totals: **28 parameters, 12 inputs, 4 outputs** (44 tab stops).

## 5. Parameters (IDs are build contract)

Per section block of seven: Selector = base+0, InSelectAtten = base+1, Out0 = base+2, Out10 = base+3, BreakpointOn = base+4, BreakpointIn = base+5, BreakpointOut = base+6, base = channel×7. `PARAMS_LEN = 28`.

| Parameter | Widget | Range | Default | Randomize |
|---|---|---|---|---|
| Selector | RoundBlackKnob | 0…1 (0% = A1 only, 100% = A2 only) | 0.5 (50%) | On |
| In Select CV attenuverter | RoundBlackKnob | −1…+1 | +1 | On |
| Output at 0 Volts | RoundBlackKnob | 0…10 V | 0 V | On |
| Output at 10 Volts | RoundBlackKnob | 0…10 V | 10 V | On |
| Breakpoint on | CKSS switch | Off/On | Off | **Off** |
| Breakpoint In | RoundBlackKnob | 0…10 V | 5 V | On |
| Breakpoint Out | RoundBlackKnob | 0…10 V | 5 V | On |

Names (exact pattern): "Channel A selector", "Channel A in select CV attenuverter", "Channel A output at 0 volts", "Channel A output at 10 volts", "Channel A breakpoint", "Channel A breakpoint in", "Channel A breakpoint out", and equivalents for B, C, D. Selector and attenuverter display percent; endpoint/breakpoint knobs display volts.

## 6. Ports (IDs are build contract)

Inputs per section: A1 = base+0, A2 = base+1, In Select CV = base+2, base = channel×3. `INPUTS_LEN = 12`.
Outputs: section Output = channel index. `OUTPUTS_LEN = 4`.

Names (exact pattern): "Channel A input A1", "Channel A input A2", "Channel A in select CV input", "Channel A output", and equivalents for B, C, D.

## 7. Signal chain (locked model)

Per section, per sample. All inputs sanitised (`isfinite`, non-finite → 0) and clamped to −10…+10 V before use; all parameters sanitised and clamped to §5 ranges.

1. **Selection / multiplication:**
   - If Input A1 is **unconnected**: `selected = clamp(inSelectCv, −10, 10) × clamp(a2, −10, 10) / 10` (product scaled by 10 V, locked). Selector knob ignored. An unpatched In Select reads 0 V, so the result is 0 V.
   - If Input A1 is **connected**: `p = clamp(selectorKnob + (inSelectConnected ? inSelectAtten × clamp(inSelectCv,−10,10)/10 : 0), 0, 1)`; `selected = (1 − p) × a1 + p × a2` (A2 unpatched reads 0 V).
2. **Transfer:** `x = clamp(selected, 0, 10)`. Without breakpoint: `y = out0 + (out10 − out0) × x/10`. With breakpoint: piecewise linear through `(0, out0)`, `(breakIn, breakOut)`, `(10, out10)` — segment 1 for `x ≤ breakIn` with fraction `x/max(breakIn, 1e-4)` clamped 0–1 (degenerate breakIn=0 therefore jumps at the origin and otherwise behaves as a single segment), segment 2 analogously.
3. **Output:** `clamp(y, 0, 10)` — with all point values in 0–10 V the piecewise result already lies within the point range; the clamp is a numerical safeguard only. No negative outputs are produced, matching the hardware endpoint ranges.

## 8. Defaults, reset, randomize

- New module (transparency): Selector 50%, In Select attenuverter +100%, Output at 0 Volts 0 V, Output at 10 Volts 10 V, Breakpoint Off, Breakpoint In 5 V, Breakpoint Out 5 V, for every section.
- No stored JSON state: all behaviour is parameters. `onReset` needs only Rack's default restoration (no transient state exists beyond what `process()` recomputes from inputs each sample).
- Randomize: Selector, attenuverter, endpoints, and breakpoint knobs randomize; the Breakpoint switch has `randomizeEnabled=false`.

## 9. Factory presets (four, locked set)

Files in `presets/SGS307/*.vcvpreset`, identical settings on all four sections:

| Preset | Selector | Out 0 V | Out 10 V | Breakpoint |
|---|---|---|---|---|
| Transparency | 50% | 0 V | 10 V | Off (In 5 V, Out 5 V) |
| Inverter | 50% | 10 V | 0 V | Off |
| Breakpoint Shaper | 50% | 0 V | 10 V | On, In 5 V, Out 0 V (holds 0 V to midpoint, then rises) |
| Scaled Offset | 50% | 2 V | 8 V | Off |

Multiplication mode (§7) needs no preset: it is a patching state (A1 unpatched), and Transparency settings already give unity transfer for its result.

## 10. Package file structure and verification (build contract)

```
SGS307/
  Makefile
  plugin.json               (slug SGS307, name "SGS 307", brand Warrior Audio Labs, version 2.0.0, GPL-3.0-or-later)
  src/plugin.cpp
  src/SGS307.cpp            (module + widget per §§2–8; transfer logic inline or in a small Rack-free header)
  res/SGS307.svg            (420×380 panel per §2)
  presets/SGS307/*.vcvpreset (four files per §9)
```

Per `docs/Build-Checklist.md`, plus SGS 307-specific tests (standalone harness if the transfer logic is extracted, else scripted module-logic checks):

1. Crossfade: A1=2 V, A2=8 V, selector 0/50/100% (no CV) → 2/5/8 V at transparency endpoints.
2. Selector CV: selector 50%, In Select +5 V at +100% attenuator → p=1.0 (A2 only); −100% attenuator → p=0.
3. Multiplication: A1 unpatched, In Select 6 V, A2 5 V → selected 3 V → output 3.0 V at transparency; In Select unpatched → 0 V.
4. Transfer: Inverter preset maps 0→10 V, 10→0 V, 5→5 V; Breakpoint Shaper maps 2.5→0 V, 5→0 V, 7.5→5 V, 10→10 V; Scaled Offset maps 0→2 V, 10→8 V, 5→5 V.
5. Clamping: selected −4 V (bipolar inputs at selector 0) outputs the Out-0-Volts value; selected 12 V (from an over-range source) outputs Out-10-Volts value, pre-clamp.
6. Static: 28 params / 12 inputs / 4 outputs once each in §4 order; no duplicate names; widgets inside 420×380.
7. Compile clean + `-Wall -Wextra` syntax clean. Owner VoiceOver/ear test at build-cycle end.

## 11. Clone decisions and deviations summary

- Multiplication scaling (product ÷ 10 V) and additive In Select CV behaviour (§7) are clone choices where the hardware manual describes the modes without publishing the internal scaling.
- Selector is proportioned 0–100% with an added attenuverter (clone addition for CV depth control; the hardware selector CV arrangement is not fully enumerated in the sources).
- Transfer input clamping to 0–10 V (§7) follows the documented endpoint definitions; bipolar inputs outside that span saturate at the endpoints rather than extrapolating.
- Endpoint/breakpoint knobs are manual-only as documented; CV control of endpoints would be a clone addition and is not included in v1.

## 12. Acceptance criteria

Complete when implemented exactly as above, Build Checklist Gates 1–8 pass (including §10 tests), the four presets load, packaging/installation is hash-verified on go-ahead, and the plain-English completion report is delivered with owner runtime testing pending at build-cycle end.
