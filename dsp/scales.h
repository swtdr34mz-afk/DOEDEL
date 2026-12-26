/* SPDX-License-Identifier: MPL-2.0
 * SCALE: only tones of the scale come out of the keyboard. A chanter has nine tones, seven of them in an octave, so every white key is a hole: middle C is the root,
 * the B below it the low seventh that every pipe has. On the black keys lie five of the seven, the ones a tune can rest on. Semitones from the root. */
#pragma once
#include <cstdint>
namespace scales
{
enum { OFF, WHITE, BLACK };
struct Scale { const char *name; int st[7]; int five[5]; };
static const Scale SCALES[] = {
    {"HIGHLAND", {0, 2, 4, 5, 7, 9, 10}, {0, 2, 4, 7, 9}},     /* what a Scottish chanter plays, whether one wants it or not */
    {"MAJOR",    {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 7, 9}},
    {"DORIAN",   {0, 2, 3, 5, 7, 9, 10}, {0, 3, 5, 7, 10}},    /* the Middle Ages */
    {"MINOR",    {0, 2, 3, 5, 7, 8, 10}, {0, 3, 5, 7, 10}},
    {"HARMONIC", {0, 2, 3, 5, 7, 8, 11}, {0, 3, 5, 7, 11}},
    {"PHRYGIAN", {0, 1, 3, 5, 7, 8, 10}, {0, 1, 5, 7, 10}},
    {"EAST",     {0, 1, 4, 5, 7, 8, 10}, {0, 1, 4, 7, 8}},
    {"LYDIAN",   {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 6, 9}},
};
constexpr int NSCALES = (int)(sizeof(SCALES) / sizeof(SCALES[0]));
inline uint32_t mask(int scale) { uint32_t m = 0; for (int s : SCALES[scale].st) m |= 1u << s; return m; }
struct Tone { bool on; int st; };      /* semitones from the root */
inline int floorDiv(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
/* first = the key that plays the root: middle C; for the left hand of SPLIT the C below it. rootKey: SCALE off, every key sounds as itself */
inline Tone map(int key, int mode, int scale, int rootKey, int first = 60)
{
    if (mode == OFF) return {true, key - rootKey};
    static const int W[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6}, B[12] = {-1, 0, -1, 1, -1, -1, 2, -1, 3, -1, 4, -1};
    const int oct = floorDiv(key, 12), c = floorDiv(first, 12), n = (mode == WHITE ? W : B)[key - 12 * oct]; if (n < 0) return {false, 0};
    return {true, 12 * (oct - c) + (mode == WHITE ? SCALES[scale].st[n] : SCALES[scale].five[n])};
}
}
