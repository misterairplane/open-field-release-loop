// release loop: the synth's sampler keeps playing its loop after the key is let go, for the sounds the owner switches
// it on for. An open-field pack of level 7 that changes one place of the firmware (rloop/profile.json, rloop.s).
//
// What the owner meets. On the sampler's page of a synth sound, hold shift: the top line shows the sampler's own
// values, and between TUNE and FADE, nearer FADE, a small loop sign of ours. A click of the grey knob there (shift
// held) switches release loop on or off for that sound: on, the sign is white; off, it is dim. While it is on, a note
// that is let go stays in the sound's loop through the whole release, and the unit's release envelope fades it out.
// While it is off, the sampler does what it always does: after the key is let go it plays on past the loop's end
// towards the end point. A sound with no loop set plays as it always does either way.
//
// Where it is kept. With the sound, under the key `rloop` (true or false) in its file: a preset of the sampler saved
// with it on keeps it, and loading a sound that has no `rloop` puts release loop off for that slot. The base keeps
// each slot's value across a restart.
//
// The firmware's words this reads (OS 1.7.3), all single words, read on the display thread and the key thread:
//   0x11904704  the synth slot the owner sees (0 to 7)
//   0x11904714  a synth slot's engine type, a word a slot: 7 is the sampler
// rloop.s reads 0x84a01524, the slot the synth's voices were built for, on the audio thread.

#include "build_r6e_card.h"
#include "rloop_icon.h"

typedef unsigned int u32;

extern "C" const Op1fCard op1f_card_release_loop OP1F_NAMED("op1f_card_release_loop");
#define CARD (&op1f_card_release_loop)

enum : u32 {
    GUI_SLOT = 0x11904704u,
    TYPE_WORDS = 0x11904714u,
};
enum { SLOTS = 8, SAMPLER = 7, MODE_SYNTH = 0, SAMPLER_SCREEN = 8, GREY_CLICK = 56, FRAME_LEVEL_4 = 40 };

// The sign's place on the sampler's page while shift is held: in the top line, between TUNE (its text ends near
// x 205) and FADE (from x 291), nearer FADE; its middle on the line's middle (y 20).
enum { ICON_X = 258, ICON_Y = 14 };
#define ICON_ON  OP1F_COLOUR(0xf2, 0xf2, 0xee)          // white: release loop is on
#define ICON_OFF OP1F_COLOUR(0x4a, 0x4c, 0x4e)          // dim: off, the sampler as it always is

static const char LOG_FILE[] = "../src/main/rloop.cpp";
static const char KEY[] = "rloop";

static inline u32 rd32(u32 a) { return *(volatile const u32*)a; }

// The names the card and rloop.s know these by (the compiler would put an underscore in front of each).
extern "C" void rloop_frame(const Op1fFrame* now) OP1F_NAMED("rloop_frame");
extern "C" int rloop_input(const Op1fInput* e) OP1F_NAMED("rloop_input");
extern "C" void rloop_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("rloop_changed");

// Read by rloop.s on the audio thread: bit `slot` set where release loop is on. Written whole, on the display thread.
extern "C" volatile u32 rloop_mask OP1F_NAMED("rloop_mask");
volatile u32 rloop_mask;

static struct {
    u32 on;                     // the bits as the frame function knows them
    volatile u32 reread;        // slots whose kept value is to be read again (from `changed`)
    volatile u32 toggle;        // slot + 1 whose value the owner asked to switch (from the input function), 0 none
    u32 write;                  // slots whose value is still to be set (op1f_value_set said not now)
} st;

static int on_sampler_page(unsigned mode, unsigned screen, u32* slot) {
    if (mode != (unsigned)MODE_SYNTH || screen != (unsigned)SAMPLER_SCREEN) return 0;
    u32 g = rd32(GUI_SLOT);
    if (g >= (u32)SLOTS || rd32(TYPE_WORDS + 4u * g) != (u32)SAMPLER) return 0;
    *slot = g;
    return 1;
}

extern "C" void rloop_changed(unsigned where, unsigned which, unsigned how) {
    (void)how;
    if (where == (unsigned)OP1F_KEEP_SYNTH && which < (unsigned)SLOTS) st.reread |= 1u << which;
}

extern "C" int rloop_input(const Op1fInput* e) {
    if (e->bytes < (unsigned)FRAME_LEVEL_4) return 0;
    if (e->key != (unsigned)GREY_CLICK) return 0;
    u32 slot;
    if (e->what == (unsigned)OP1F_DOWN_SHIFT && on_sampler_page(e->mode, e->screen, &slot)) {
        st.toggle = slot + 1u;
        return 1;
    }
    return 0;                   // an up comes to us only for a down we took: nothing more to do for it
}

static void read_kept(u32 slot) {
    char text[16];
    int got = op1f_value_get(CARD, OP1F_KEEP_SYNTH, slot, KEY, text, sizeof text);
    if (got == OP1F_NOT_NOW) return;                    // asked again at the next frame
    st.reread &= ~(1u << slot);
    u32 bit = 1u << slot;
    if (got > 0 && text[0] == 't') st.on |= bit;        // "true"
    else st.on &= ~bit;                                 // false, or no value: the sampler as it always is
}

static void write_kept(u32 slot) {
    int answer = op1f_value_set(CARD, OP1F_KEEP_SYNTH, slot, KEY, (st.on >> slot) & 1u ? "true" : "false");
    if (answer == OP1F_NOT_NOW) return;                 // set at the next frame
    st.write &= ~(1u << slot);
    if (answer != 0) op1f_log(2, LOG_FILE, 1, "rloop: synth %u's setting could not be kept with the sound (%d)", slot + 1u, answer);
}

extern "C" void rloop_frame(const Op1fFrame* now) {
    for (u32 s = 0; s < (u32)SLOTS; ++s)
        if (st.reread & (1u << s)) read_kept(s);
    u32 t = st.toggle;
    if (t) {
        st.toggle = 0;
        st.on ^= 1u << (t - 1u);
        st.write |= 1u << (t - 1u);
        st.reread &= ~(1u << (t - 1u));                 // the owner's choice wins over a read still waiting
        op1f_log(3, LOG_FILE, 1, "rloop: synth %u: release loop %s", t, (st.on >> (t - 1u)) & 1u ? "on" : "off");
    }
    for (u32 s = 0; s < (u32)SLOTS; ++s)
        if (st.write & (1u << s)) write_kept(s);
    rloop_mask = st.on;

    if (now->bytes < (unsigned)FRAME_LEVEL_4) return;
    u32 slot;
    if (!now->canvas || !now->shift || !on_sampler_page(now->mode, now->screen, &slot)) return;
    op1f_paint_mask(now->canvas, ICON_X, ICON_Y, RLOOP_ICON_W, RLOOP_ICON_H, RLOOP_ICON, RLOOP_ICON_W,
                    (st.on >> slot) & 1u ? ICON_ON : ICON_OFF);
}
