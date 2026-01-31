
# RGB
0: PREVIOUSE_STAGE OR RASTER_OUT
1: TEXEL 1
2: COLOR 1
3: TEXEL 2
4: COLOR 2
5. GENERAL PERPOSE (can be constant too)
6. GENERAL PERPOSE (can be constant too)
7. GENERAL PERPOSE (can be constant too)
8: PREVIOUSE_STAGE ALPHA
9: TEXEL 1 ALPHA
10: COLOR 1 ALPHA
11: TEXEL 2 ALPHA
12: COLOR 2 ALPHA
13. GENERAL PERPOSE ALPHA (can be constant too)
14. GENERAL PERPOSE ALPHA  (can be constant too)
15. GENERAL PERPOSE ALPHA  (can be constant too)

# PREVIOUSE_STAGE OR RASTER_OUT
0: PREVIOUSE_STAGE ALPHA
1: TEXEL 1 ALPHA
2: COLOR 1 ALPHA
3: TEXEL 2 ALPHA
4: COLOR 2 ALPHA
5. GENERAL PERPOSE ALPHA (can be constant too)
6. GENERAL PERPOSE ALPHA  (can be constant too)
7. GENERAL PERPOSE ALPHA  (can be constant too)

Select Operation:
0: out = mix(A, B, C) + D
1: out = (C @ D) ? A : B;
@ can be, <, >, <=, >=, =
You may or may not clamp the result between 0-255. Otherwise it will clamp at a 16 bit value.
You get up to 8 cycles.