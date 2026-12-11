# release loop

Keeps the sampler's loop playing after you let go of a key, so short loops and single-cycle waves ring on through the release.

![release loop](thumbs/release-loop.png)

## Turn it on

On a synth sound that uses the sampler, press `T1` to open its page.

hold `shift`, press `grey`

While `shift` is held, a small loop sign sits left of FADE:

- dim: stock. On release the sample plays past the loop end towards its end point.
- white: release loop. On release the note stays inside the loop and the release envelope fades it.

> Set the release on the envelope page (`T2`) for how long the tail rings.

## What it keeps

- The setting belongs to the sound: save a sampler preset with it on and it stays on.
- Loading a sound that never had it turns it off for that slot.
- It comes back after a restart.
- A sound with no loop set plays as it always did.

## Where it listens

The pack takes `shift` + `grey` only on a sampler sound's `T1` page. Everywhere else the click does what it always did.
