/* release loop: the one routine of ours that the firmware's own code runs. No instruction of the firmware stands here.
 *
 * The synth's sampler renders a voice a block at a time (128 frames). Once a block, before it fills the block, its
 * render works out whether the voice is to stay in the sound's loop: only when a loop is set and the key is still
 * held. When the key is let go, the voice's release method sets one byte of the voice (its +0x15), and from then on
 * the render plays on past the loop's end towards the end point while the unit's release envelope fades it.
 *
 * The loader writes a jump over the eight bytes of the render where it reads that byte (rloop/profile.json names the
 * place, rloop_table.s is made from it). The jump lands here. At that point:
 *
 *   P4      the voice
 *   R0      free: the render puts what it works out here into a word of its frame, the instruction behind the place
 *   R1, P1  free: the render loads both again before it reads them
 *   CC      free: set again before it is tested
 *
 * We give the render the same answer it worked out itself, 1 while the key is held and 0 after, except that after
 * the key is let go the answer is 1 when the owner has switched release loop on for the synth slot the voices were
 * built for (bit `slot` of rloop_mask, which rloop.cpp keeps; the slot is the firmware's word at 0x84a01524). Then we
 * go on at the instruction behind the place, 0x8f01a5f0. Every register but R0, R1, P1 and CC is as it came.
 *
 * It runs on the audio thread, once a block of a sampler voice: a few cycles, no call, no stack.
 */
.text
.align 2

.global rloop_stay
.type rloop_stay, STT_FUNC
rloop_stay:
    R0 = B[P4 + 0x15] (Z);              /* not 0 once the key was let go */
    CC = R0 == 0;
    R0 = 1;
    IF CC JUMP rloop_back;              /* the key is held: stay in the loop, as the firmware does */
    P1.H = rloop_mask;
    P1.L = rloop_mask;
    R0 = [P1];                          /* a bit a synth slot, 1 where release loop is on */
    P1.H = 0x84a0;
    P1.L = 0x1524;
    R1 = [P1];                          /* the synth slot the voices were built for, 0 to 7 */
    R0 >>= R1;
    R1 = 1;
    R0 = R0 & R1;
rloop_back:
    P1.H = 0x8f01;
    P1.L = 0xa5f0;
    JUMP (P1);                          /* the instruction behind the place */
.size rloop_stay, .-rloop_stay
