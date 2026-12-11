# release loop

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3). It makes the synth sampler **keep playing its loop after you let go of the key**, so single-cycle waveforms and other short loops work with a release.

Stock, the sampler loops only while a key is held. Once the key is let go, playback runs on past the loop end towards the end point while the release envelope fades it. So a single-cycle loop goes silent (or plays whatever follows it) as soon as you lift your finger.

## Use

1. Put `release-loop.pack` in `packs/` on the unit, next to `base.pack`, and restart.
2. On a synth sound that uses the **sampler**, open its page (T1) and **hold shift**. The top line shows ▶ / TUNE / FADE / +12. Between TUNE and FADE, nearer FADE, there is a small loop sign:
   - **dim**: stock behaviour;
   - **white**: release loop is on.
3. With shift held, **click the grey knob** to switch between the two.

While release loop is on, a note that is let go stays inside the loop for the whole release, and the OP-1's own release envelope fades it out. Set the release (T2's envelope) for how long you want the tail. A sound with no loop set plays as it always does.

The setting belongs to the sound:

- It is kept in the sound's file under the key `rloop`, so a sampler preset you save with it on keeps it.
- Loading a sound that has no `rloop` turns it off for that slot.
- It survives a restart.
- Without the pack, or on stock firmware, the sound plays stock and the extra key is ignored.

Shift + grey click does nothing on the stock sampler page, so the pack takes it only there: on a sampler sound, on its T1 page, with shift held. Everywhere else the click goes to the firmware as before.

## How it works

`rloop/profile.json` names one place in the firmware: inside the sampler voice's render, the point where it decides, once a block, whether the voice stays in its loop. Stock, the answer is "a loop is set and the key is still held". The key-up only sets one byte on the voice, and this is the only place that byte is read.

The loader puts a jump there to `rloop_stay` (`rloop/rloop.s`):

- It gives the same answer stock gives.
- After the key is let go, it still answers "stay" when release loop is on for the synth slot the voices were built for.
- It costs a few instructions per sampler voice per block, with no call and no stack.

`rloop/rloop.cpp` is a level 7 card:

- It takes the shift + grey click on the sampler page.
- It draws the sign over the stock page each frame while shift is held.
- It keeps the setting with each synth sound (`keeps`, key `rloop`).
- It hands the hook one word: a bit per synth slot.

The sign is our own drawing (`tools/gen_icon.py` writes `rloop/rloop_icon.h`); no picture of the unit's is used.

No byte of the firmware is in this repository. `tools/publish_check.py` from open-field passes on every file here, including the full check against the stock image.

## Build

```bash
python3 -I build.py --open-field ../open-field --out <a new folder>
```

`build.py` takes open-field's tree at the commit `open-field.json` names (by `git archive` from your checkout), links in the Blackfin toolchain from open-xy (`--open-xy`, else `open-xy` in the checkout, else `~/open-xy`), makes the table from `rloop/profile.json` and the card from `rloop/recipe.json`, builds with open-field's `tools/pack_build.py build3`, and holds the result to `built.json` and `release-loop.pack`.

- Add `--remake` after changing the recipe or the profile.
- Add `--update` to keep a new build.
- After changing the sign, run `python3 -I tools/gen_icon.py` first.

The pack on the unit is installed as `user/pk/release loop.pack`; a build here gives the same bytes (SHA-256 `032e426d…b7bd`).

## Tested

**In the open-field emulator (OS 1.7.3 image, base and about 80 other packs installed):**
- **Loader:** it applies the one change, with "1 in DDR code" written and read back.
- **Hook:** it runs once per sampler render.
- **Audio, stock:** with a test sample (a tone only inside the loop) and a long release, after key-up the tone plays out the loop and then goes silent at the loop end while the voice is still releasing.
- **Audio, release loop on:** the tone keeps looping and fades only with the envelope.
- **Screen:**
  - the sign shows dim with shift held and turns white after the grey click;
  - it is hidden without shift;
  - on the T2 page there is no sign and the grey click is not taken.
- **Stock shift + grey click** on the sampler page changes nothing: same screen, same values, no log lines.
- **Restart:** the setting comes back on after a restart (the base's cache holds `"rloop": true` for the slot). The sign is white and the note loops through its release.

**Not tested:**
- On an OP-1 Field.
- Saving a sampler preset with it on and loading it into another slot.
- Loading a different sound into the slot (it should turn off).
- Real single-cycle samples.
- The sampler's reverse playback or a loop crossfade (FADE) other than the preset's.
