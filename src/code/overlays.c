// overlays.c -- what is drawn over the picture during a mission: the counters and meters of each mission, the
// clock, the map, the arrow, the speedometer, messages, and marks over cars and things

#include "common.h"

short OVERLAY_Victory_MPEG = 1;
NUVEC arrow_position = { 0.0f, 0.05f, 0.2f };
NUVEC arrow_scale = { 0.005f, 0.005f, 0.005f };
int overlaytext_width = 475;
float dimsumheightadjustment = -10.0f;
float heightadjustment = -5.0f;
float gfxminz = 2.0f;
float gfxmaxz = 40000.0f;
// One row for each PANELGFX_ name; it stands behind the row. How OVERLAYS_Init completes the row (calcpos), the material,
// the place and size in its texture in pixels, the size, the place and the steps for further copies in sixteenths of a
// pixel, the distance (squared) up to which it is drawn, and the colour. In the row of PANELGFX_REDARROW two values are
// missing, so that the last ones stand in the wrong columns
panel_gfx_struct panel_gfx[] = {
    { 3, MAT_OSD1, 1.0f, 4.0f, 69.0f, 31.0f, 0, 0, 672, 320, 0, 0, 16384.0f, 0x80808080 },    // YAKMETER
    { 3, MAT_OSD1, 1.0f, 36.0f, 60.0f, 4.0f, 0, 0, 580, 135, 0, 0, 16384.0f, 0x80808080 },    // YAKMETERBOX
    { 3, MAT_OSD1, 1.0f, 41.0f, 47.0f, 33.0f, 0, 0, 9000, 3100, 0, 280, 0.0f, 0x80808080 },    // YAKICON
    { 3, MAT_OSD1, 1.0f, 75.0f, 47.0f, 33.0f, 0, 0, 9000, 3100, 0, 280, 0.0f, 0x80808080 },    // YAKICONBLACK
    { 3, MAT_OSD1, 49.0f, 100.0f, 22.0f, 19.0f, 0, 0, 256, 192, 0, -36, 589824.0f, 0x80808080 },    // SMALLARROW
    { 3, MAT_OSD1, 49.0f, 100.0f, 22.0f, 22.0f, 0, 0, 256, 128, 0, -36, 589824.0f, 0x80808080 },    // SMALLARROWTOP
    { 3, MAT_OSD1, 137.0f, 100.0f, 20.0f, 22.0f, 0, 0, 256, 128, 0, -36, 589824.0f, 0x80808080 },    // SMALLARROWLEFT
    { 3, MAT_OSD1, 157.0f, 100.0f, 20.0f, 22.0f, 0, 0, 256, 128, 0, -36, 589824.0f, 0x80808080 },    // SMALLARROWRIGHT
    { 3, MAT_OSD1, 0.0f, 110.0f, 32.0f, 17.0f, 0, 0, 750, 1200, 0, 0, 36864.0f, 0x80808080 },    // BIGARROW
    { 3, MAT_OSD1, 284.0f, 2.0f, 47.0f, 33.0f, 0, 0, 9000, 3300, 0, 280, 16384.0f, 0x80808080 },    // RADTRUCKICON
    { 3, MAT_OSD1, 332.0f, 2.0f, 47.0f, 32.0f, 0, 0, 9000, 3300, 0, 280, 16384.0f, 0x80808080 },    // RADTRUCKICONGOT
    { 3, MAT_OSD1, 0.0f, 128.0f, 49.0f, 33.0f, 0, 0, 9000, 3100, 0, 270, 16384.0f, 0x80808080 },    // PANELPLATE
    { 3, MAT_OSD1, 0.0f, 163.0f, 40.0f, 27.0f, 0, 0, 320, 580, 0, 0, 16384.0f, 0x80808080 },    // YAKPLATE
    { 3, MAT_OSD1, 1.0f, 228.0f, 41.0f, 22.0f, 0, 0, 7650, 3100, 0, 100, 16384.0f, 0x80808080 },    // GOLDCOIN
    { 3, MAT_OSD1, 1.0f, 228.0f, 41.0f, 22.0f, 0, 0, 7650, 3100, 0, 100, 16384.0f, 0x80404040 },    // DARKGOLDCOIN
    { 5, MAT_OSD1, 1.0f, 228.0f, 41.0f, 22.0f, 192, 192, 8200, 3200, 0, 55, 16384.0f, 0x80A0A0A0 },    // SMALLGOLDCOIN
    { 3, MAT_OSD1, 43.0f, 228.0f, 41.0f, 22.0f, 0, 0, 8800, 3100, 0, 100, 16384.0f, 0x80808080 },    // SILVERCOIN
    { 3, MAT_OSD1, 43.0f, 228.0f, 41.0f, 22.0f, 0, 0, 8800, 3100, 0, 100, 16384.0f, 0x80404040 },    // DARKSILVERCOIN
    { 5, MAT_OSD1, 43.0f, 228.0f, 41.0f, 22.0f, 192, 192, 9300, 3200, 0, 55, 16384.0f, 0x80A0A0A0 },    // SMALLSILVERCOIN
    { 3, MAT_OSD1, 85.0f, 228.0f, 41.0f, 22.0f, 0, 0, 7650, 1900, 1150, 0, 16384.0f, 0x80808080 },    // DIMSUM3
    { 3, MAT_OSD1, 127.0f, 228.0f, 41.0f, 22.0f, 0, 0, 7650, 1900, 1150, 0, 16384.0f, 0x80808080 },    // DIMSUM7
    { 3, MAT_OSD1, 169.0f, 228.0f, 41.0f, 22.0f, 0, 0, 7650, 1900, 1150, 0, 16384.0f, 0x80808080 },    // DIMSUM10
    { 3, MAT_OSD1, 48.0f, 41.0f, 58.0f, 58.0f, 0, 0, 450, 725, 0, 100, 16384.0f, 0x80808080 },    // BUS
    { 3, MAT_OSD1, 106.0f, 36.0f, 62.0f, 46.0f, 0, 0, 500, 800, 0, 100, 16384.0f, 0x80808080 },    // RADTRUCK
    { 3, MAT_OSD1, 2.0f, 193.0f, 190.0f, 33.0f, 0, 0, 500, 850, 0, 100, 16384.0f, 0x80808080 },    // BIGBAR
    { 3, MAT_OSD1, 1.0f, 251.0f, 120.0f, 5.0f, 0, 0, 1600, 860, 0, 100, 16384.0f, 0x80808080 },    // BIGBARMETER
    { 3, MAT_OSD1, 49.0f, 169.0f, 130.0f, 20.0f, 0, 0, 1425, 910, 0, 100, 16384.0f, 0x80808080 },    // DAMAGEMETER
    { 3, MAT_OSD1, 49.0f, 149.0f, 114.0f, 20.0f, 0, 0, 1650, 910, 0, 100, 16384.0f, 0x80808080 },    // GEIGERGAUGE
    { 1, MAT_OSD1, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, -36, 589824, 0x80808080, 0.0f, 0 },    // REDARROW
    { 3, MAT_OSD1, 85.0f, 228.0f, 41.0f, 22.0f, 0, 0, 500, -100, 1150, 0, 16384.0f, 0x80808080 },    // DIMSUMPRICE3
    { 3, MAT_OSD1, 127.0f, 228.0f, 41.0f, 22.0f, 0, 0, 500, -100, 1150, 0, 16384.0f, 0x80808080 },    // DIMSUMPRICE7
    { 3, MAT_OSD1, 169.0f, 228.0f, 41.0f, 22.0f, 0, 0, 500, -100, 1150, 0, 16384.0f, 0x80808080 },    // DIMSUMPRICE10
    { 3, MAT_OSD1, 0.0f, 256.0f, 41.0f, 31.0f, 0, 0, 7700, 3500, 1150, 0, 16384.0f, 0x80808080 },    // CARBUGGYICON
    { 3, MAT_OSD1, 0.0f, 256.0f, 41.0f, 31.0f, 0, 0, 8900, 3500, 1150, 0, 16384.0f, 0x80808080 },    // CARYAKUZAICON
    { 1, MAT_OSD1, 0.82031244f, 0.140625f, 0.16015625f, 0.10546875f, 192, 96, -96, -48, 0, 0, 16384.0f, 0x80808080 },    // MAPYAKUZA
    { 1, MAT_OSD1, 0.82031244f, 0.140625f, 0.16015625f, 0.10546875f, 192, 96, -96, -48, 0, 0, 16384.0f, 0x80202080 },    // MAPYAKUZAPLATE
    { 3, MAT_OSD1, 164.0f, 125.0f, 10.0f, 10.0f, 0, 0, 0, 0, 0, 0, 16384.0f, 0x80808080 },    // MAPDIMSUM
    { 3, MAT_OSD1, 194.0f, 193.0f, 13.0f, 22.0f, 0, 0, 5200, 700, -200, 100, 16384.0f, 0x80808080 },    // MICRORADARLEFT
    { 3, MAT_OSD1, 237.0f, 193.0f, 13.0f, 22.0f, 0, 0, 5040, 700, 200, 100, 16384.0f, 0x80808080 },    // MICRORADARRIGHT
    { 3, MAT_OSD1, 329.0f, 311.0f, 47.0f, 34.0f, 0, 0, 6800, 3300, 900, -180, 16384.0f, 0x80808080 },    // MONEYBAGICON
    { 3, MAT_OSD1, 193.0f, 415.0f, 55.0f, 34.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // BOMBICON
    { 3, MAT_OSD1, 193.0f, 380.0f, 55.0f, 34.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // BOMBICONGOT
    { 3, MAT_OSD1, 451.0f, 421.0f, 47.0f, 37.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // NERVEGASICON
    { 3, MAT_OSD1, 450.0f, 382.0f, 47.0f, 36.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // NERVEGASICONGOT
    { 3, MAT_OSD1, 329.0f, 346.0f, 47.0f, 33.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // PICTUREICON
    { 3, MAT_OSD1, 377.0f, 346.0f, 47.0f, 33.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // PICTUREICONGOT
    { 3, MAT_OSD1, 389.0f, 128.0f, 29.0f, 35.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // PICTUREICONDAMAGED
    { 3, MAT_OSD1, 407.0f, 459.0f, 56.0f, 34.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // PASSENGERICON
    { 3, MAT_OSD1, 350.0f, 459.0f, 56.0f, 34.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // PASSENGERICONGOT
    { 3, MAT_OSD1, 377.0f, 276.0f, 47.0f, 34.0f, 0, 0, 9000, 3300, -800, -280, 16384.0f, 0x80808080 },    // SECRETICON
    { 3, MAT_OSD1, 329.0f, 276.0f, 47.0f, 34.0f, 0, 0, 9000, 3300, -800, -280, 16384.0f, 0x80808080 },    // SECRETICONGOT
    { 3, MAT_OSD1, 349.0f, 419.0f, 47.0f, 37.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // BRIEFCASEICON
    { 3, MAT_OSD1, 349.0f, 382.0f, 47.0f, 37.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // BRIEFCASEICONGOT
    { 3, MAT_OSD1, 194.0f, 80.0f, 47.0f, 36.0f, 0, 0, 9100, 3300, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODSHOPICONA
    { 3, MAT_OSD1, 194.0f, 116.0f, 47.0f, 36.0f, 0, 0, 8250, 3300, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODSHOPICONB
    { 3, MAT_OSD1, 194.0f, 154.0f, 47.0f, 37.0f, 0, 0, 7400, 3300, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODSHOPICONC
    { 3, MAT_OSD1, 252.0f, 418.0f, 47.0f, 36.0f, 0, 0, 9100, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODSHOPCROSSA
    { 3, MAT_OSD1, 252.0f, 418.0f, 47.0f, 36.0f, 0, 0, 8250, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODSHOPCROSSB
    { 3, MAT_OSD1, 252.0f, 418.0f, 47.0f, 36.0f, 0, 0, 7400, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODSHOPCROSSC
    { 3, MAT_OSD1, 243.0f, 80.0f, 47.0f, 36.0f, 0, 0, 9100, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMA1
    { 3, MAT_OSD1, 291.0f, 80.0f, 47.0f, 36.0f, 0, 0, 9100, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMA2
    { 3, MAT_OSD1, 341.0f, 80.0f, 47.0f, 36.0f, 0, 0, 9100, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMA3
    { 3, MAT_OSD1, 243.0f, 116.0f, 47.0f, 36.0f, 0, 0, 8250, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMB1
    { 3, MAT_OSD1, 292.0f, 116.0f, 47.0f, 36.0f, 0, 0, 8250, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMB2
    { 3, MAT_OSD1, 341.0f, 116.0f, 47.0f, 36.0f, 0, 0, 8250, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMB3
    { 3, MAT_OSD1, 243.0f, 154.0f, 47.0f, 36.0f, 0, 0, 7400, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMC1
    { 3, MAT_OSD1, 292.0f, 154.0f, 47.0f, 36.0f, 0, 0, 7400, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMC2
    { 3, MAT_OSD1, 341.0f, 154.0f, 47.0f, 36.0f, 0, 0, 7400, 3000, 0, -280, 16384.0f, 0x80808080 },    // FASTFOODITEMC3
    { 3, MAT_OSD1, 152.0f, 453.0f, 32.0f, 34.0f, 0, 0, 350, 600, 0, -280, 16384.0f, 0x80808080 },    // KEYCARD
    { 3, MAT_OSD1, 145.0f, 417.0f, 47.0f, 34.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // KEYCARDICON
    { 3, MAT_OSD1, 145.0f, 382.0f, 47.0f, 34.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // KEYCARDICONGOT
    { 3, MAT_OSD1, 0.0f, 256.0f, 41.0f, 31.0f, 0, 0, 7000, 3350, 0, -200, 16384.0f, 0x80808080 },    // CARICONA
    { 3, MAT_OSD1, 0.0f, 256.0f, 41.0f, 31.0f, 0, 0, 7750, 3350, 0, -200, 16384.0f, 0x80808080 },    // CARICONB
    { 3, MAT_OSD1, 0.0f, 256.0f, 41.0f, 31.0f, 0, 0, 8500, 3350, 0, -200, 16384.0f, 0x80808080 },    // CARICONC
    { 3, MAT_OSD1, 0.0f, 256.0f, 41.0f, 31.0f, 0, 0, 9250, 3350, 0, -200, 16384.0f, 0x80808080 },    // CARICOND
    { 3, MAT_OSD1, 252.0f, 455.0f, 42.0f, 28.0f, 0, 0, 7000, 3100, 750, -220, 16384.0f, 0x30808080 },    // CHECKPOINTDONE
    { 3, MAT_OSD1, 301.0f, 455.0f, 42.0f, 28.0f, 0, 0, 7000, 3100, 750, -220, 16384.0f, 0x20808080 },    // CHECKPOINT
    { 3, MAT_OSD1, 301.0f, 420.0f, 47.0f, 32.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // DYNAMITEICON
    { 3, MAT_OSD1, 301.0f, 383.0f, 47.0f, 34.0f, 0, 0, 9000, 3300, 0, -280, 16384.0f, 0x80808080 },    // DYNAMITEICONGOT
    { 3, MAT_OSD1, 349.0f, 419.0f, 47.0f, 37.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80808080 },    // SAFEITEMICON
    { 3, MAT_OSD1, 349.0f, 382.0f, 47.0f, 37.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80808080 },    // SAFEITEMICONGOT
    { 3, MAT_OSD1, 389.0f, 128.0f, 29.0f, 35.0f, 0, 0, 8450, 3300, 720, -280, 16384.0f, 0x80808080 },    // SAFEITEMICONDAMAGED
    { 1, MAT_OSD1, 130.0f, 126.0f, 14.0f, 8.0f, 80, 320, 8300, 3300, 720, -280, 16384.0f, 0x80000080 },    // YAKUZAMAPBLOCK
    { 3, MAT_OSD1, 129.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80000080 },    // YAKUZAMAPBLOCKUP
    { 3, MAT_OSD1, 143.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80000080 },    // YAKUZAMAPBLOCKRIGHT
    { 3, MAT_OSD1, 115.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80000080 },    // YAKUZAMAPBLOCKDOWN
    { 3, MAT_OSD1, 159.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80000080 },    // YAKUZAMAPBLOCKLEFT
    { 1, MAT_OSD1, 130.0f, 126.0f, 14.0f, 8.0f, 80, 320, 8300, 3300, 720, -280, 16384.0f, 0x80008080 },    // YAKUZAWITHPLATEMAPBLOCK
    { 3, MAT_OSD1, 129.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80008080 },    // YAKUZAWITHPLATEMAPBLOCKUP
    { 3, MAT_OSD1, 143.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80008080 },    // YAKUZAWITHPLATEMAPBLOCKRIGHT
    { 3, MAT_OSD1, 115.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80008080 },    // YAKUZAWITHPLATEMAPBLOCKDOWN
    { 3, MAT_OSD1, 159.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80008080 },    // YAKUZAWITHPLATEMAPBLOCKLEFT
    { 1, MAT_OSD1, 130.0f, 126.0f, 14.0f, 8.0f, 80, 320, 8300, 3300, 720, -280, 16384.0f, 0x80408080 },    // BUSMAPBLOCK
    { 3, MAT_OSD1, 129.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80408080 },    // BUSMAPBLOCKUP
    { 3, MAT_OSD1, 143.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80408080 },    // BUSMAPBLOCKRIGHT
    { 3, MAT_OSD1, 115.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80408080 },    // BUSMAPBLOCKDOWN
    { 3, MAT_OSD1, 159.0f, 136.0f, 13.0f, 13.0f, 0, 0, 8300, 3300, 720, -280, 16384.0f, 0x80408080 },    // BUSMAPBLOCKLEFT
    { 5, MAT_OSDLOC, 0.0f, 0.0f, 160.0f, 127.0f, 128, 128, 8500, 2900, 0, 270, 0.0f, 0x80808080 },    // MICROFILM1
    { 5, MAT_OSDLOC, 160.0f, 0.0f, 160.0f, 127.0f, 128, 128, 8500, 2350, 0, 270, 0.0f, 0x80808080 },    // MICROFILM2
    { 5, MAT_OSDLOC, 320.0f, 0.0f, 160.0f, 127.0f, 128, 128, 8500, 1800, 0, 270, 0.0f, 0x80808080 },    // MICROFILM3
    { 5, MAT_OSDLOC, 0.0f, 128.0f, 160.0f, 127.0f, 128, 128, 8500, 1250, 0, 270, 0.0f, 0x80808080 },    // MICROFILM4
    { 5, MAT_OSDLOC, 0.0f, 0.0f, 160.0f, 127.0f, 256, 256, 6500, 2200, 0, 270, 0.0f, 0x80404040 },    // MICROFILMA
    { 5, MAT_OSDLOC, 160.0f, 0.0f, 160.0f, 127.0f, 256, 256, 3700, 2200, 0, 270, 0.0f, 0x80404040 },    // MICROFILMB
    { 5, MAT_OSDLOC, 320.0f, 0.0f, 160.0f, 127.0f, 256, 256, 6500, 1050, 0, 270, 0.0f, 0x80404040 },    // MICROFILMC
    { 5, MAT_OSDLOC, 0.0f, 128.0f, 160.0f, 127.0f, 256, 256, 3700, 1050, 0, 270, 0.0f, 0x80404040 },    // MICROFILMD
    { 3, MAT_OSD1, 213.0f, 229.0f, 56.0f, 25.0f, 0, 0, 400, 3400, 720, -128, 16384.0f, 0x80808080 },    // ROCKETICON
    { 3, MAT_OSD1, 344.0f, 37.0f, 57.0f, 40.0f, 0, 0, 500, 800, 720, -128, 16384.0f, 0x80808080 },    // BIGDUMPTRUCK
    { 3, MAT_OSD1, 381.0f, 3.0f, 47.0f, 31.0f, 0, 0, 8750, 3000, 0, 400, 16384.0f, 0x80808080 },    // BIGDUMPTRUCKICON
    { 3, MAT_OSD1, 390.0f, 84.0f, 53.0f, 44.0f, 0, 0, 560, 800, 720, -128, 16384.0f, 0x80808080 },    // NERVEGAS
    { 3, MAT_OSD1, 1.0f, 493.0f, 126.0f, 20.0f, 0, 0, 1480, 920, 0, 100, 16384.0f, 0x80808080 },    // NERVEGASTEXT
    { 3, MAT_OSD1, 389.0f, 128.0f, 29.0f, 35.0f, 0, 0, 9150, 3300, 720, -280, 16384.0f, 0x80808080 },    // NERVEGASICONDESTROYED
    { 3, MAT_OSD1, 389.0f, 128.0f, 29.0f, 35.0f, 0, 0, 9150, 3300, 720, -280, 16384.0f, 0x80808080 },    // RADTRUCKICONDESTROYED
    { 3, MAT_OSD1, 252.0f, 380.0f, 47.0f, 36.0f, 0, 0, 9000, 3300, 720, -280, 16384.0f, 0x80808080 },    // BLOODPACKICON
    { 3, MAT_OSD1, 252.0f, 418.0f, 47.0f, 36.0f, 0, 0, 9000, 3300, 720, -280, 16384.0f, 0x80808080 },    // BLOODPACKICONDAMAGED
    { 3, MAT_OSD1, 450.0f, 382.0f, 47.0f, 36.0f, 0, 0, 400, 2000, 720, -280, 16384.0f, 0x80808080 },    // ADRENALINEICON
    { 3, MAT_OSD1, 245.0f, 487.0f, 25.0f, 25.0f, 0, 0, 400, 2000, 720, -280, 16384.0f, 0x80808080 },    // CROSS_BUTTON
    { 3, MAT_OSD1, 192.0f, 487.0f, 25.0f, 25.0f, 0, 0, 400, 2000, 720, -280, 16384.0f, 0x80808080 },    // SQUARE_BUTTON
    { 3, MAT_OSD1, 272.0f, 487.0f, 25.0f, 25.0f, 0, 0, 400, 2000, 720, -280, 16384.0f, 0x80808080 },    // TRIANGLE_BUTTON
    { 3, MAT_OSD1, 218.0f, 487.0f, 25.0f, 25.0f, 0, 0, 400, 2000, 720, -280, 16384.0f, 0x80808080 },    // CIRCLE_BUTTON
    { 1, MAT_OSD1, 0.0f, 380.0f, 144.0f, 112.0f, 2352, 1792, 7360, 250, 0, 0, 16384.0f, 0x80808080 },    // MAP_OVERLAY
    { 3, MAT_OSD1, 258.0f, 191.0f, 21.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_0
    { 3, MAT_OSD1, 281.0f, 191.0f, 15.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_1
    { 3, MAT_OSD1, 299.0f, 191.0f, 21.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_2
    { 3, MAT_OSD1, 322.0f, 191.0f, 20.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_3
    { 3, MAT_OSD1, 344.0f, 191.0f, 23.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_4
    { 3, MAT_OSD1, 367.0f, 191.0f, 20.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_5
    { 3, MAT_OSD1, 390.0f, 191.0f, 21.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_6
    { 3, MAT_OSD1, 412.0f, 191.0f, 22.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_7
    { 3, MAT_OSD1, 436.0f, 191.0f, 21.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_8
    { 3, MAT_OSD1, 459.0f, 191.0f, 21.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_9
    { 3, MAT_OSD1, 481.0f, 191.0f, 11.0f, 38.0f, 0, 0, 5120, 200, 320, -280, 16384.0f, 0x802A5B72 },    // LARGE_COLON
    { 3, MAT_OSD1, 169.0f, 37.0f, 54.0f, 39.0f, 0, 0, 500, 825, 0, 0, 16384.0f, 0x80808080 },    // BIGYAKUZA
    { 3, MAT_OSD1, 452.0f, 41.0f, 60.0f, 39.0f, 0, 0, 500, 825, 0, 0, 16384.0f, 0x80808080 },    // BIGVAN
    { 3, MAT_OSD1, 146.0f, 4.0f, 69.0f, 31.0f, 0, 0, 672, 320, 0, 0, 16384.0f, 0x80808080 },    // ENEMYMETER
    { 3, MAT_OSD1, 283.0f, 39.0f, 60.0f, 33.0f, 0, 0, 500, 850, 0, 100, 16384.0f, 0x80808080 },    // TIGER
    { 3, MAT_OSD1, 252.0f, 418.0f, 47.0f, 36.0f, 0, 0, 9100, 3300, 0, 0, 16384.0f, 0x80808080 },    // SHOPCROSS1
    { 3, MAT_OSD1, 252.0f, 418.0f, 47.0f, 36.0f, 0, 0, 8250, 3300, 0, 0, 16384.0f, 0x80808080 },    // SHOPCROSS2
    { 3, MAT_OSD1, 252.0f, 418.0f, 47.0f, 36.0f, 0, 0, 7400, 3300, 0, 0, 16384.0f, 0x80808080 },    // SHOPCROSS3
    { 3, MAT_OSD1, 252.0f, 418.0f, 47.0f, 36.0f, 0, 0, 9150, 3300, 720, -280, 16384.0f, 0x80808080 }     // RADTRUCKICONCROSS
};
float scale = 0.0f;
int game_clock;    // the time that is left, in frames
int stop_game_clock;
int game_status;
int overlay_gfx;    // which counters OVERLAYS_draw shows for this mission
NUVEC overlay_arrowtarget;
int dimsumhit_1;
int dimsumhit_2;
int total_yakuza_vehicles;
dimnum_struct dimnum[2];
int mapicon;
map_icons_struct map_icons[64];
int timer;    // the time since the start, in frames
int master_seconds;
int game_seconds;
int game_minutes;
int game_milli;    // hundredths of a second
int pts_map[8][2];    // the corners of the map on the screen, and from 4 on for the mirrored picture
float uvs_map[4][2];
float pivot_point[2];
NUANG rotation_of_arrow;
OVERLAY_message_struct OVERLAY_message[8];

/*
================
OVERLAYS_Init

Sets up the corners of the map and completes panel_gfx. calcpos says whether the places in the texture are
turned from pixels into parts of it (1), and whether the size on the screen is worked out from them (2), or as w
and h times as much, where 256 stands for 1 (4). The heights are halved, since the screen has 224 lines.
================
*/
void OVERLAYS_Init(void)
{
    int lp;
    int entries;
    panel_gfx_struct *pg;

    uvs_map[0][0] = 0.0f;
    uvs_map[0][1] = 0.0f;
    uvs_map[1][0] = 1.0f;
    uvs_map[1][1] = 0.0f;
    uvs_map[2][0] = 0.0f;
    uvs_map[2][1] = 1.0f;
    uvs_map[3][0] = 1.0f;
    uvs_map[3][1] = 1.0f;

    pts_map[0][0] = 460 * 16;
    pts_map[0][1] = 238;
    pts_map[1][0] = 608 * 16;
    pts_map[1][1] = 238;
    pts_map[2][0] = 460 * 16;
    pts_map[2][1] = 1060;
    pts_map[3][0] = 608 * 16;
    pts_map[3][1] = 1060;

    pts_map[4][0] = 608 * 16;
    pts_map[4][1] = 238;
    pts_map[5][0] = 460 * 16;
    pts_map[5][1] = 238;
    pts_map[6][0] = 608 * 16;
    pts_map[6][1] = 1060;
    pts_map[7][0] = 460 * 16;
    pts_map[7][1] = 1060;

    over2_init();
    entries = sizeof(panel_gfx) / sizeof(panel_gfx[0]);

    pg = panel_gfx;

    for (lp = 0; lp < entries; lp++) {
        if (pg->calcpos & 1) {
            pg->u0 /= 512.0f;
            pg->v0 /= 512.0f;
            pg->u1 /= 512.0f;
            pg->v1 /= 512.0f;
        }
        if (pg->calcpos & 2) {
            pg->w = pg->u1 * 512.0f * 16.0f;
            pg->h = pg->v1 * 512.0f * 16.0f;
        }
        if (pg->calcpos & 4) {
            pg->w = pg->w * (pg->u1 * 512.0f * 16.0f) / 256.0f;
            pg->h = pg->h * (pg->v1 * 512.0f * 16.0f) / 256.0f;
        }
        pg->h /= 2;
        pg++;
    }
}

/*
================
OVERLAYS_NuRndrRectUV2di_480

Draws a part of a material in sixteenths of a pixel, with y and h for a screen of 240 lines instead of 224.
Things that begin more than 100 pixels off the screen are left out.
================
*/
void OVERLAYS_NuRndrRectUV2di_480(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 col,
        NUMTL *mtl)
{
    if (x < -100 * 16 || x > 740 * 16 || y < -100 * 16 || y > 340 * 16) {
        return;
    }
    y = y * 224 / 240;
    h = h * 224 / 240;
    NuRndrRectUV2di(x, y, w, h, u0, v0, u1, v1, col, mtl);
}

/*
================
OVERLAYS_NuRndrRectUV2di_480_Rot

Draws a part of a material turned by yrot (0x10000 is a circle) around x, y, which is its middle. w and h are
half the size. The heights are flattened for the map.
================
*/
void OVERLAYS_NuRndrRectUV2di_480_Rot(int x, int y, int w, int h, float u0, float v0, float u1, float v1,
        NUCOLOUR32 col, NUMTL *mtl, int yrot)
{
    float uvs[4][2];
    int pts[4][2];
    float sn;
    float cs;
    float x1;
    float y1;
    float x2;
    float y2;

    // this cheat mirrors the picture
    if (cheats[CHEAT_FISH_EYE].activated == 1) {
        yrot = -yrot;
    }

    sn = SIN16(yrot);
    cs = COS16(yrot);

    h = h * 224 / 240;
    x1 = w * cs + h * sn;
    y1 = (-(w * sn) + h * cs) * 0.35f;
    x2 = -w * cs + h * sn;
    y2 = (-(-w * sn) + h * cs) * 0.35f;

    y1 = (int) (y1 * 224.0f / 240.0f);
    y2 = (int) (y2 * 224.0f / 240.0f);

    uvs[0][0] = u0;
    uvs[0][1] = v0;
    uvs[1][0] = u0;
    uvs[1][1] = v1;
    uvs[2][0] = u1;
    uvs[2][1] = v0;
    uvs[3][0] = u1;
    uvs[3][1] = v1;

    pts[0][0] = x - x1;
    pts[0][1] = y - y1;
    pts[1][0] = x + x2;
    pts[1][1] = y + y2;
    pts[2][0] = x - x2;
    pts[2][1] = y - y2;
    pts[3][0] = x + x1;
    pts[3][1] = y + y1;

    NuRndrTriStrip2di(pts[0], uvs[0], 4, col, mtl);
}

/*
================
OVERLAYS_clearmessage

Takes a message off the screen. The text's address counts, not its letters.
================
*/
void OVERLAYS_clearmessage(char *text)
{
    int lp;

    for (lp = 0; lp < 8; lp++) {
        if (OVERLAY_message[lp].timer) {
            if (OVERLAY_message[lp].text == text) {
                OVERLAY_message[lp].timer = 0;
            }
        }
    }
}

/*
================
OVERLAYS_addmessage

Shows a text for timer frames. x, y and box_width are in pixels. Only 8 messages at a time; more are ignored.
The colour is kept, but not used for drawing.
================
*/
void OVERLAYS_addmessage(char *text, int box_width, int size, int x, int y, int shadow, int timer,
        unsigned int colour, int justification)
{
    int lp;

    for (lp = 0; lp < 8; lp++) {
        if (OVERLAY_message[lp].timer == 0) {
            OVERLAY_message[lp].size = size;
            OVERLAY_message[lp].xpos = x;
            OVERLAY_message[lp].ypos = y;
            OVERLAY_message[lp].box_width = box_width;
            OVERLAY_message[lp].shadow = shadow;
            OVERLAY_message[lp].timer = timer;
            OVERLAY_message[lp].colour = colour;
            OVERLAY_message[lp].justification = justification;

            OVERLAY_message[lp].text = text;
            break;
        }
    }
}

/*
================
OVERLAYS_clearmessages

Takes all messages off the screen and forgets the things to be drawn on the map
================
*/
void OVERLAYS_clearmessages(void)
{
    int lp;

    for (lp = 0; lp < 8; lp++) {
        OVERLAY_message[lp].timer = 0;
    }
    mapicon = 0;
    for (lp = 0; lp < 32; lp++) {
        map_icons[lp].type = -1;
    }
}

char position_string[][4] = {
    "1st",
    "2nd",
    "3rd",
    "4th",
    "5th",
    "6th",
    "7th",
    "8th"
};
char french_position_string[][4] = {
    "1  ",
    "2  ",
    "3  ",
    "4  ",
    "5  ",
    "6  ",
    "7  ",
    "8  ",
    "er ",
    "eme"
};
char german_position_string[][3] = {
    "1.",
    "2.",
    "3.",
    "4.",
    "5.",
    "6.",
    "7.",
    "8."
};
// OVERLAYS_draw writes the number of the lap in front. Because of the braces the compiler records a size of 0, as in
// the original
char lap_string[] = { "1/2" };
int xstack = 500;
int ystack = 190;
int xstack2 = 570;
int coffx = 10;
int coffy = 0;
int csize = 16;
int cheight = 6;

/*
================
OVERLAYS_drawcoinstack

Draws a counter as a stack of up to ten large coins for the tens and small ones for the rest, with the number,
and for a while the price of the last thing that was hit. The pictures are given by their PANELGFX_ names. id is
0 for the player and 1 for the yakuza.
================
*/
void OVERLAYS_drawcoinstack(int xs, int ys, int c, int coingfx, int darkcoingfx, int smallcoingfx, int id)
{
    int lp;
    int cn;
    panel_gfx_struct *pg;
    char string[8];

    lp = 0;
    if (c >= 100) {
        string[lp++] = c / 100 + '0';
    }
    if (c >= 10) {
        string[lp++] = c / 10 % 10 + '0';
    }
    string[lp++] = c % 10 + '0';
    string[lp] = '\0';

    pg = &panel_gfx[darkcoingfx];
    cn = c / 10;
    for (lp = cn; lp < 10; lp++) {
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy - pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }
    pg = &panel_gfx[coingfx];
    for (lp = 0; lp < cn; lp++) {
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy - pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }
    pg = &panel_gfx[smallcoingfx];
    cn = c % 10;
    for (lp = 0; lp < cn; lp++) {
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy - pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }
    FONT_WriteStringFlash(string, 20, (xs + coffx + 4) * 16, (ys + coffy + 2) * 16, 0x80000000, CENTRE);
    FONT_WriteStringFlash(string, 20, (xs + coffx) * 16, (ys + coffy) * 16, 0x80808080, CENTRE);

    if (dimnum[id].timer) {
        switch (dimnum[id].gfx) {
        case 1:
        default:
            pg = &panel_gfx[PANELGFX_DIMSUM3];
            break;
        case 2:
            pg = &panel_gfx[PANELGFX_DIMSUM7];
            break;
        case 3:
            pg = &panel_gfx[PANELGFX_DIMSUM10];
            break;
        }
        dimnum[id].timer--;
        OVERLAYS_NuRndrRectUV2di_480(pg->sx + pg->x_off * id, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }
}

/*
================
OVERLAYS_drawyakuzastack

Draws six cars above each other, the first c in colour, for those that are destroyed. xs and ys aren't used.
================
*/
void OVERLAYS_drawyakuzastack(int xs, int ys, int c)
{
    int lp;
    panel_gfx_struct *pg;

    for (lp = 0; lp < 6; lp++) {
        if (lp < c) {
            pg = &panel_gfx[PANELGFX_YAKICON];
        } else {
            pg = &panel_gfx[PANELGFX_YAKICONBLACK];
        }
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy - pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }
}

/*
================
OVERLAYS_drawyakuzastack3

The same as OVERLAYS_drawyakuzastack, with number plates for the first c
================
*/
void OVERLAYS_drawyakuzastack3(int xs, int ys, int c)
{
    int lp;
    panel_gfx_struct *pg;

    for (lp = 0; lp < 6; lp++) {
        if (lp < c) {
            pg = &panel_gfx[PANELGFX_PANELPLATE];
        } else {
            pg = &panel_gfx[PANELGFX_YAKICONBLACK];
        }
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy - pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }
}

/*
================
OVERLAYS_drawyakuzastack2

Draws total_num cars above each other, the first ones, as many as are destroyed, in colour
================
*/
void OVERLAYS_drawyakuzastack2(int xs, int ys, int destroyed, int total_num)
{
    int lp;
    panel_gfx_struct *pg;

    for (lp = 0; lp < total_num; lp++) {
        if (lp < destroyed) {
            pg = &panel_gfx[PANELGFX_YAKICON];
        } else {
            pg = &panel_gfx[PANELGFX_YAKICONBLACK];
        }
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy - pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }
}

/*
================
OVERLAYS_drawdumptruckstack

Draws total_num trucks above each other: collected of them as reached, globals[13] as destroyed and
globals[11] with a cross
================
*/
void OVERLAYS_drawdumptruckstack(int xs, int ys, int collected, int total_num)
{
    int lp;
    panel_gfx_struct *pg;

    for (lp = 0; lp < total_num; lp++) {
        if (lp < collected) {
            pg = &panel_gfx[PANELGFX_RADTRUCKICONGOT];
        } else {
            pg = &panel_gfx[PANELGFX_RADTRUCKICON];
        }
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy - pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        if (lp < (int) globals[13]) {
            pg = &panel_gfx[PANELGFX_RADTRUCKICONDESTROYED];
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        if (lp < (int) globals[11]) {
            pg = &panel_gfx[PANELGFX_RADTRUCKICONCROSS];
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
    }
}

/*
================
OVERLAYS_MissionOverScreen

Runs the end of a mission: starts the music and the speech once, draws the page with the results, and waits
for a button: square starts again, cross goes back to the menus, and triangle shows the replay. In a demo the
level ends at once.
================
*/
void OVERLAYS_MissionOverScreen(void)
{
    int b;

    b = 128 - game_exit_counter * 2;
    if (b < 0) {
        b = 0;
    }
    if (b >= 128) {
        b = 128;
        // the countdown is over: everything stops
        if (game_status != GAMESTATUS_RUNNING) {
            moveallowed = 0;
            anim_spd_for_scene_n = 0;
        }
    }

    switch (game_status) {
    case GAMESTATUS_RUNNING:
    default:
        break;
    case GAMESTATUS_TIMEOUT:
    case GAMESTATUS_FAILED:
        OVERLAYS_clearmessages();
        break;
    case GAMESTATUS_SUCCESS:
        OVERLAYS_clearmessages();
        if (TWO_PLAYER == 0) {
            if (OVERLAY_Victory_MPEG) {
                Wreckless_Sound.Menu.Manual_Upkeep.play_sonar = 1;
                Wreckless_Sound.Menu.Extra.Sonar_Pitch = 0.0f;
                Wreckless_Sound.Music.Fire_And_Forget.play_music_success = 1;
                OVERLAY_Victory_MPEG = 0;
                Wreckless_Sound.Speech.Generic.Fire_And_Forget.play_generic_mission_complete = 1;
            }
        }
        break;
    }

    if (game_status == GAMESTATUS_SUCCESS || game_status == GAMESTATUS_TIMEOUT || game_status == GAMESTATUS_FAILED) {
        if (demo_mode) {
            demo_mode = 4;
            INGAME_exit_level();
        }
        stop_game_clock = 1;
        OVER_2_CalculatePerformanceUnlockGoodies(game_status);

        if (OVERLAY_Victory_MPEG) {
            Wreckless_Sound.Menu.Manual_Upkeep.play_sonar = 1;
            Wreckless_Sound.Menu.Extra.Sonar_Pitch = 0.0f;
            Wreckless_Sound.Music.Fire_And_Forget.play_music_failed = 1;
            OVERLAY_Victory_MPEG = 0;
            Wreckless_Sound.Speech.Generic.Fire_And_Forget.play_generic_mission_failed = 1;
        }

        if (disallow_pad == 0) {
            if (game_exit_counter == 0 && ((pad0->paddata_db & SCE_PADRleft) || (TWO_PLAYER && (pad1->paddata_db & SCE_PADRleft)))) {
                SS_game_state = INGAME_START;
                norms_lets_goto_replay_mode = 0;
                game_status = GAMESTATUS_RUNNING;
                OVERLAY_Victory_MPEG = 1;
                game_exit_counter = 0;
            }

            if (game_exit_counter == 0) {
                if ((pad0->paddata_db & SCE_PADRdown) || (TWO_PLAYER && (pad1->paddata_db & SCE_PADRdown))) {
                    SNDMAN_ClearSound();
                    g1 = 4;
                    SS_game_state = RETURN_FRONTEND;
                    frames_used = 0;
                    frames_done = 0;
                    nodraw = 0;
                    framecompensation = 0;
                    demo_mode = 0;
                    demo_clock = 0;
                }
                if ((pad0->paddata_db & SCE_PADRup) && TWO_PLAYER == 0) {
                    SS_game_state = INGAME_START;
                    norms_lets_goto_replay_mode = 1;
                    paused = 0;
                    pausedby = 0;
                    pause_stage = 0;
                    moveallowed = 1;
                    game_status = GAMESTATUS_RUNNING;
                    game_exit_counter = 0;
                }
            }
        } else {
            disallow_pad--;
        }
    }
}

/*
================
OVERLAYS_DrawPlate

Draws a number plate over yakuza car i if it is near enough
================
*/
void OVERLAYS_DrawPlate(int i)
{
    NUVEC pos;
    NUVEC scrpos;
    panel_gfx_struct *pg;
    float dist;

    if (yakuza[i].processdistance > 0.0f) {
        dist = yakuza[i].vehdist;
        pos.x = yakuza[i].veh->pos.x;
        pos.y = yakuza[i].veh->pos.y - heightadjustment;
        pos.z = yakuza[i].veh->pos.z;
        OVERLAYS_GetScreenCoord(&pos, &scrpos);
        if (scrpos.z > gfxminz && scrpos.z < gfxmaxz) {
            pg = &panel_gfx[PANELGFX_YAKPLATE];
            if (dist < pg->drawdist) {
                OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy, pg->w, pg->h, pg->u0, pg->v0,
                        pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            }
        }
    }
}

/*
================
OVERLAYS_draw2dicon

Draws a picture of panel_gfx over yakuza car i if it is near enough
================
*/
void OVERLAYS_draw2dicon(int i, int gfx)
{
    NUVEC pos;
    NUVEC scrpos;
    panel_gfx_struct *pg;
    float dist;

    if (yakuza[i].processdistance > 0.0f) {
        dist = yakuza[i].vehdist;
        pos.x = yakuza[i].veh->pos.x;
        pos.y = yakuza[i].veh->pos.y - heightadjustment;
        pos.z = yakuza[i].veh->pos.z;
        OVERLAYS_GetScreenCoord(&pos, &scrpos);
        if (scrpos.z > gfxminz && scrpos.z < gfxmaxz) {
            pg = &panel_gfx[gfx];
            if (dist < pg->drawdist) {
                OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy, pg->w, pg->h, pg->u0, pg->v0,
                        pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            }
        }
    }
}

/*
================
OVERLAYS_drawvan

Draws the van's meter: how much the first yakuza car can still take. Nothing once it is destroyed (movetype 1).
================
*/
void OVERLAYS_drawvan(void)
{
    panel_gfx_struct *pg;
    float str;

    if (yakuza[0].movetype == 1) {
        return;
    }
    if (yakuza[0].total_damage > 0.0f) {
        str = 1.0f - yakuza[0].total_damage / yakuza[0].maxdamage;
    } else {
        str = 1.0f;
    }
    if (str < 0.0f) {
        str = 0.0f;
    }
    if (str > 1.0f) {
        str = 1.0f;
    }
    pg = &panel_gfx[PANELGFX_BIGBAR];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGVAN];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGBARMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w * str, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_DAMAGEMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);
}

/*
================
OVERLAYS_drawbus

Draws the bus's meter: how many collisions are still allowed
================
*/
void OVERLAYS_drawbus(void)
{
    panel_gfx_struct *pg;
    float str;

    str = (float) yakuza[0].collisionsallowed - yakuza[0].collisionsremaining;
    if (str < 0.0f) {
        str = 0.0f;
    }
    str = 1.0f - str / yakuza[0].collisionsallowed;

    pg = &panel_gfx[PANELGFX_BIGBAR];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BUS];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGBARMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w * str, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_DAMAGEMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);
}

/*
================
OVERLAYS_drawtiger

Draws the tiger's meter, like the van's in OVERLAYS_drawvan
================
*/
void OVERLAYS_drawtiger(void)
{
    panel_gfx_struct *pg;
    float str;

    if (yakuza[0].movetype == 1) {
        return;
    }
    if (yakuza[0].total_damage > 0.0f) {
        str = 1.0f - yakuza[0].total_damage / yakuza[0].maxdamage;
    } else {
        str = 1.0f;
    }
    if (str < 0.0f) {
        str = 0.0f;
    }
    if (str > 1.0f) {
        str = 1.0f;
    }
    pg = &panel_gfx[PANELGFX_BIGBAR];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_TIGER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGBARMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w * str, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_DAMAGEMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);
}

/*
================
OVERLAYS_drawenemy

Draws the enemy's meter: how much the first yakuza car can still take
================
*/
void OVERLAYS_drawenemy(void)
{
    panel_gfx_struct *pg;
    float str;

    if (yakuza[0].total_damage > 0.0f) {
        str = 1.0f - yakuza[0].total_damage / yakuza[0].maxdamage;
    } else {
        str = 1.0f;
    }
    if (str < 0.0f) {
        str = 0.0f;
    }
    if (str > 1.0f) {
        str = 1.0f;
    }
    pg = &panel_gfx[PANELGFX_BIGBAR];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGYAKUZA];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGBARMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w * str, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_DAMAGEMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);
}

/*
================
OVERLAYS_drawbigdumptruck

Draws the large dump truck's meter: how many of its three barrels are left
================
*/
void OVERLAYS_drawbigdumptruck(void)
{
    panel_gfx_struct *pg;
    float str;

    if (yakuza[0].veh->number_of_barrels_remaining) {
        str = 1.0f / (3.0f / yakuza[0].veh->number_of_barrels_remaining);
    } else {
        str = 0.0f;
    }

    pg = &panel_gfx[PANELGFX_BIGBAR];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGDUMPTRUCK];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGBARMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w * str, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_DAMAGEMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);
}

/*
================
OVERLAYS_drawradtruck

Draws the geiger counter of the truck, globals[3] of globals[4], and sets the pitch of its sound
================
*/
void OVERLAYS_drawradtruck(void)
{
    panel_gfx_struct *pg;
    float str;

    str = globals[3] / globals[4];

    pg = &panel_gfx[PANELGFX_BIGBAR];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_RADTRUCK];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGBARMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w * str, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_GEIGERGAUGE];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    if (game_status == GAMESTATUS_RUNNING) {
        Wreckless_Sound.Menu.Manual_Upkeep.play_sonar = 1;
        Wreckless_Sound.Menu.Extra.Sonar_Pitch = str * 2.0f;
        Wreckless_Sound.Menu.Extra.Sonar_Type = GEIGER;
    } else {
        Wreckless_Sound.Menu.Manual_Upkeep.play_sonar = 1;
        Wreckless_Sound.Menu.Extra.Sonar_Pitch = 0.0f;
    }
}

/*
================
OVERLAYS_drawnervegas

Draws the meter of the nerve gas, globals[3] of globals[4]
================
*/
void OVERLAYS_drawnervegas(void)
{
    panel_gfx_struct *pg;
    float str;

    str = globals[3] / globals[4];

    pg = &panel_gfx[PANELGFX_BIGBAR];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_NERVEGAS];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_BIGBARMETER];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w * str, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_NERVEGASTEXT];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);
}

// where OVERLAYS_drawmicrofilmpositions draws the films: 0 at the edge, 1 in the middle of the screen
float pauseposition = 0.0f;
float desiredpauseposition = 0.0f;
int flashspd = 3000;

/*
================
OVERLAYS_drawflashingradar

Draws the radar with four marks at each side, globals[7] of them flashing, and sets the pitch of its sound.
Nothing in a pause.
================
*/
void OVERLAYS_drawflashingradar(void)
{
    int lp;
    int c;
    int flash;
    unsigned int col;
    panel_gfx_struct *pg1;
    panel_gfx_struct *pg2;

    if (paused) {
        return;
    }
    flash = globals[7];
    pg1 = &panel_gfx[PANELGFX_MICRORADARLEFT];
    pg2 = &panel_gfx[PANELGFX_MICRORADARRIGHT];
    for (lp = 1; lp < 5; lp++) {
        if (lp <= flash) {
            c = SIN16(SS_clock * flashspd) * 64.0f + 64.0f;
            col = COLOUR32(c, c, c, 0x80);
        } else {
            col = pg1->col;
        }
        OVERLAYS_NuRndrRectUV2di_480(pg1->sx + pg1->x_off * lp, pg1->sy, pg1->w, pg1->h, pg1->u0, pg1->v0,
                pg1->u0 + pg1->u1, pg1->v0 + pg1->v1, col, materials[pg1->mat]);
        OVERLAYS_NuRndrRectUV2di_480(pg2->sx + pg2->x_off * lp, pg2->sy, pg2->w, pg2->h, pg2->u0, pg2->v0,
                pg2->u0 + pg2->u1, pg2->v0 + pg2->v1, col, materials[pg2->mat]);
    }

    if (game_status == GAMESTATUS_RUNNING) {
        Wreckless_Sound.Menu.Manual_Upkeep.play_sonar = 1;
        if (flash == 1) {
            Wreckless_Sound.Menu.Extra.Sonar_Pitch = 0.5f;
        } else if (flash - 1 > 0) {
            Wreckless_Sound.Menu.Extra.Sonar_Pitch = flash - 1;
        } else {
            Wreckless_Sound.Menu.Extra.Sonar_Pitch = 0.0f;
        }
    } else {
        Wreckless_Sound.Menu.Manual_Upkeep.play_sonar = 1;
        Wreckless_Sound.Menu.Extra.Sonar_Pitch = 0.0f;
    }

    Wreckless_Sound.Menu.Extra.Sonar_Type = RADAR;
}

// the places of the twelve pictures of microfilms in their texture, in pixels
float micro_pos[] = {
    0.0f, 0.0f, 160.0f, 0.0f, 320.0f, 0.0f,
    0.0f, 128.0f, 160.0f, 128.0f, 320.0f, 128.0f,
    0.0f, 256.0f, 160.0f, 256.0f, 320.0f, 256.0f,
    0.0f, 384.0f, 160.0f, 384.0f, 320.0f, 384.0f
};

/*
================
OVERLAYS_drawmicrofilmpositions

Draws the four microfilms and the radar. In a pause the films move from the edge into the middle of the
screen, and back afterwards.
================
*/
void OVERLAYS_drawmicrofilmpositions(void)
{
    int lp;
    int icon;
    float pos1;
    float pos2;
    panel_gfx_struct *pg1;
    panel_gfx_struct *pg2;
    float u0;
    float v0;
    float u1;
    float v1;

    if (pauseposition < desiredpauseposition) {
        pauseposition += 0.025f;
        if (pauseposition > desiredpauseposition) {
            pauseposition = desiredpauseposition;
        }
    }
    if (pauseposition > desiredpauseposition) {
        pauseposition -= 0.1f;
        if (pauseposition < desiredpauseposition) {
            pauseposition = desiredpauseposition;
        }
    }
    pos2 = pauseposition;
    pos1 = 1.0f - pos2;
    for (lp = 0; lp < 4; lp++) {
        pg1 = &panel_gfx[PANELGFX_MICROFILM1 + lp];
        pg2 = &panel_gfx[PANELGFX_MICROFILMA + lp];
        icon = globals[lp + 14] - 1.0f;
        u0 = micro_pos[icon * 2] / 512.0f;
        v0 = micro_pos[icon * 2 + 1] / 512.0f;
        u1 = 0.3125f;
        v1 = 0.25f;
        if (!SCRIPT_specialworldobject[lp].hit) {
            OVERLAYS_NuRndrRectUV2di_480(pg1->sx * pos1 + pg2->sx * pos2, pg1->sy * pos1 + pg2->sy * pos2,
                    pg1->w * pos1 + pg2->w * pos2, pg1->h * pos1 + pg2->h * pos2, u0, v0, u0 + u1, v0 + v1, pg1->col,
                    materials[pg1->mat]);
        } else {
            OVERLAYS_NuRndrRectUV2di_480(pg1->sx * pos1 + pg2->sx * pos2, pg1->sy * pos1 + pg2->sy * pos2,
                    pg1->w * pos1 + pg2->w * pos2, pg1->h * pos1 + pg2->h * pos2, u0, v0, u0 + u1, v0 + v1, pg2->col,
                    materials[pg1->mat]);
        }
    }
    OVERLAYS_drawflashingradar();
}

/*
================
OVERLAYS_drawpause

Draws the microfilms in a pause, if this mission has them
================
*/
void OVERLAYS_drawpause(void)
{
    desiredpauseposition = 1.0f;
    if (overlay_gfx == 11) {
        OVERLAYS_drawmicrofilmpositions();
    }
}

int debug_posx1 = 96;
int debug_posx2 = 210;
int debug_posy1 = 194;
int debug_posy2 = 202;
int debug_posy3 = 210;
int debug_pos_size = 10;

/*
================
OVERLAYS_draw

Draws the rockets and boosts that are left, the counters and meters of this mission (overlay_gfx, set by its
script), and the messages. The numbers come from the script's globals: mostly 12 is how many things there are,
and 11 how many are done.
================
*/
void OVERLAYS_draw(void)
{
    int lp;
    int lap;
    int a;
    int b;
    float u;
    float v;
    float t;
    panel_gfx_struct *pg;
    char id;

    desiredpauseposition = 0.0f;

    for (lp = 0; lp < rocket_num; lp++) {
        pg = &panel_gfx[PANELGFX_ROCKETICON];
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }

    for (lp = 0; lp < adren_num; lp++) {
        pg = &panel_gfx[PANELGFX_ADRENALINEICON];
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }

    switch (overlay_gfx) {
    case 0:
    default:
        break;
    case 29:
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_BRIEFCASEICON];
            } else {
                pg = &panel_gfx[PANELGFX_BRIEFCASEICONGOT];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        break;
    case 25:
        for (lp = 0; lp < (int) globals[12] / 2; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_SAFEITEMICON];
            } else {
                pg = &panel_gfx[PANELGFX_SAFEITEMICONGOT];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);

            if (lp >= (int) globals[13]) {
                pg = &panel_gfx[PANELGFX_SAFEITEMICON];
            } else {
                pg = &panel_gfx[PANELGFX_SAFEITEMICON];
                OVERLAYS_NuRndrRectUV2di_480(pg->sx + pg->x_off, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0,
                        pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);

                pg = &panel_gfx[PANELGFX_SAFEITEMICONDAMAGED];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx + pg->x_off, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0,
                    pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }

        break;
    case 24:
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_DYNAMITEICON];
            } else {
                pg = &panel_gfx[PANELGFX_DYNAMITEICONGOT];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        break;
    case 19:
        for (lp = 0; lp < 4; lp++) {
            if (lp == 0) {
                id = vehicle[0].ctemplate->bmp_index;
            } else {
                id = yakuza[lp + 1].veh->ctemplate->bmp_index;
            }
            // the picture of the car: eight to a row, 41 by 31 pixels each, from line 256 of the texture on
            a = id / 8;
            b = id - a * 8;
            u = b * 41;
            v = a * 31 + 256;
            pg = &panel_gfx[PANELGFX_CARICONA + lp];
            pg->u0 = u / 512.0f;
            pg->v0 = v / 512.0f;
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                    pg->col, materials[pg->mat]);
            for (a = 0; a < 8; a++) {
                pg = &panel_gfx[PANELGFX_CHECKPOINT];
                OVERLAYS_NuRndrRectUV2di_480(pg->sx + pg->x_off * lp, pg->sy + pg->y_off * a, pg->w, pg->h, pg->u0,
                        pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                if (a < (int) globals[lp + 14]) {
                    pg = &panel_gfx[PANELGFX_CHECKPOINTDONE];
                    OVERLAYS_NuRndrRectUV2di_480(pg->sx + pg->x_off * lp, pg->sy + pg->y_off * a, pg->w, pg->h, pg->u0,
                            pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                }
            }
        }
        break;
    case 23:
        for (lp = 0; lp < 3; lp++) {
            pg = &panel_gfx[PANELGFX_FASTFOODSHOPICONA + lp];
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                    pg->col, materials[pg->mat]);
            if (lp <= globals[17]) {
                pg = &panel_gfx[PANELGFX_SHOPCROSS1 + lp];
                OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                        pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            }
            for (a = 0; a < 3; a++) {
                pg = &panel_gfx[lp * 3 + PANELGFX_FASTFOODITEMA1 + a];
                OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * a, pg->w, pg->h, pg->u0, pg->v0,
                        pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                if (lp <= globals[17] || (((int) globals[lp + 14] >> a) & 1)) {
                    pg = &panel_gfx[PANELGFX_FASTFOODSHOPCROSSA + lp];
                    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * a, pg->w, pg->h, pg->u0, pg->v0,
                            pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                }
            }
        }
        break;
    case 22:
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_KEYCARDICON];
            } else {
                pg = &panel_gfx[PANELGFX_KEYCARDICONGOT];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        for (lp = 0; lp < 16; lp++) {
            if (yakuza[lp].veh->flashing == 0 && (yakuza[lp].activated & 0x2)) {
                OVERLAYS_draw2dicon(lp, PANELGFX_KEYCARD);
            }
        }

        break;
    case 18:
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_BRIEFCASEICON];
            } else {
                pg = &panel_gfx[PANELGFX_BRIEFCASEICONGOT];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        break;
    case 17:
        OVERLAYS_drawflashingradar();
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_SECRETICON];
            } else {
                pg = &panel_gfx[PANELGFX_SECRETICONGOT];
            }
            if (lp >= 8) {
                OVERLAYS_NuRndrRectUV2di_480(pg->sx + pg->x_off, pg->sy + pg->y_off * (lp - 8), pg->w, pg->h, pg->u0,
                        pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            } else {
                OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0,
                        pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            }
        }
        break;
    case 16:
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_PASSENGERICON];
            } else {
                pg = &panel_gfx[PANELGFX_PASSENGERICONGOT];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        break;
    case 26:
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[13]) {
                pg = &panel_gfx[PANELGFX_BLOODPACKICON];
            } else {
                pg = &panel_gfx[PANELGFX_BLOODPACKICONDAMAGED];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        break;
    case 15:
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                a = globals[12];
                b = globals[13];
                if (lp >= a - b) {
                    pg = &panel_gfx[PANELGFX_PICTUREICONDAMAGED];
                } else {
                    pg = &panel_gfx[PANELGFX_PICTUREICONGOT];
                }
            } else {
                pg = &panel_gfx[PANELGFX_PICTUREICON];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        break;
    case 13:
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_BOMBICON];
            } else {
                pg = &panel_gfx[PANELGFX_BOMBICONGOT];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        break;
    case 14:
        OVERLAYS_drawnervegas();
        for (lp = 0; lp < (int) globals[12]; lp++) {
            if (lp >= (int) globals[11]) {
                pg = &panel_gfx[PANELGFX_NERVEGASICON];
            } else {
                pg = &panel_gfx[PANELGFX_NERVEGASICONGOT];
            }
            OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            if (lp < (int) globals[13]) {
                pg = &panel_gfx[PANELGFX_NERVEGASICONDESTROYED];
                OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy + pg->y_off * lp, pg->w, pg->h, pg->u0, pg->v0,
                        pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            }
        }
        break;
    case 12:
        a = globals[9];
        a *= 200;
        pg = &panel_gfx[PANELGFX_MONEYBAGICON];
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                pg->col, materials[pg->mat]);
        FONT_WriteNumberFlash(a, 18, pg->sx + pg->x_off, pg->sy + pg->y_off, 0x8020C0C0, LEFT_JUSTIFY);
        break;
    case 11:
        OVERLAYS_drawmicrofilmpositions();
        break;
    case 10:
        OVERLAYS_drawbigdumptruck();
        pg = &panel_gfx[PANELGFX_BIGDUMPTRUCKICON];
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                pg->col, materials[pg->mat]);
        break;
    case 28:
        if (globals[11] != 0.0f) {
            pg = &panel_gfx[PANELGFX_BRIEFCASEICONGOT];
        } else {
            pg = &panel_gfx[PANELGFX_BRIEFCASEICON];
        }
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                pg->col, materials[pg->mat]);
        break;
    case 9:
        t = total_yakuza_vehicles;
        for (lp = 0; lp < 16; lp++) {
            if (yakuza[lp].veh->flashing == 0 && (yakuza[lp].activated & 0x2)) {
                t -= 1.0f;
            }
        }
        OVERLAYS_drawyakuzastack2(xstack2, ystack, t, total_yakuza_vehicles);
        break;
    case 21:
        OVERLAYS_drawvan();
        break;
    case 7:
        t = total_yakuza_vehicles;
        for (lp = 0; lp < 16; lp++) {
            if (yakuza[lp].veh->flashing == 0 && (yakuza[lp].activated & 0x2)) {
                t -= 1.0f;
            }
        }
        OVERLAYS_drawyakuzastack2(xstack2, ystack, t, total_yakuza_vehicles);
        break;
    case 1:
        OVERLAYS_drawenemy();
        break;
    case 2:
        OVERLAYS_drawbus();
        break;
    case 27:
        OVERLAYS_drawtiger();
        break;
    case 4:
        OVERLAYS_drawcoinstack(xstack, ystack, dimsumhit_1, PANELGFX_GOLDCOIN, PANELGFX_DARKGOLDCOIN,
                PANELGFX_SMALLGOLDCOIN, 0);
        OVERLAYS_drawcoinstack(xstack2, ystack, dimsumhit_2, PANELGFX_SILVERCOIN, PANELGFX_DARKSILVERCOIN,
                PANELGFX_SMALLSILVERCOIN, 1);

        // the pictures of both cars, as in case 19
        id = vehicle[0].ctemplate->bmp_index;
        a = id / 8;
        b = id - a * 8;
        u = b * 41;
        v = a * 31 + 256;
        pg = &panel_gfx[PANELGFX_CARBUGGYICON];
        pg->u0 = u / 512.0f;
        pg->v0 = v / 512.0f;
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                pg->col, materials[pg->mat]);

        id = yakuza[0].veh->ctemplate->bmp_index;
        a = id / 8;
        b = id - a * 8;
        u = b * 41;
        v = a * 31 + 256;
        pg = &panel_gfx[PANELGFX_CARYAKUZAICON];
        pg->u0 = u / 512.0f;
        pg->v0 = v / 512.0f;
        OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                pg->col, materials[pg->mat]);
        break;
    case 5:
        t = 6.0f;
        for (lp = 0; lp < 16; lp++) {
            if (yakuza[lp].veh->flashing == 0 && (yakuza[lp].activated & 0x1)) {
                OVERLAYS_DrawPlate(lp);
                t -= 1.0f;
            }
        }
        OVERLAYS_drawyakuzastack3(xstack2, ystack, t);
        break;
    case 8:
        OVERLAYS_drawradtruck();
        t = total_yakuza_vehicles;
        for (lp = 0; lp < 16; lp++) {
            if (yakuza[lp].activated & 0x10) {
                t -= 1.0f;
            }
        }
        OVERLAYS_drawdumptruckstack(xstack2, ystack, t, total_yakuza_vehicles);
        break;
    case 6:
        t = 6.0f;
        for (lp = 0; lp < 16; lp++) {
            if (yakuza[lp].activated & 0x4) {
                OVERLAYS_DrawPlate(lp);
                t -= 1.0f;
            }
        }
        OVERLAYS_drawyakuzastack3(xstack2, ystack, t);
        break;
    case 3:
        switch (language) {
        case 0:
        default:
            FONT_WriteStringFlash(position_string[bestpos_sortedpos], 32, 124 * 16, 58 * 16, 0x80000000, CENTRE);
            FONT_WriteStringFlash(position_string[bestpos_sortedpos], 32, 120 * 16, 56 * 16, 0x802A5B72, CENTRE);
            break;
        case 2:
            FONT_WriteStringFlash(german_position_string[bestpos_sortedpos], 32, 124 * 16, 58 * 16, 0x80000000, CENTRE);
            FONT_WriteStringFlash(german_position_string[bestpos_sortedpos], 32, 120 * 16, 56 * 16, 0x802A5B72, CENTRE);
            break;
        case 1:
            if (bestpos_sortedpos == 0) {
                FONT_WriteStringFlash(french_position_string[8], 16, 136 * 16, 56 * 16, 0x80000000, CENTRE);
                FONT_WriteStringFlash(french_position_string[8], 16, 132 * 16, 54 * 16, 0x802A5B72, CENTRE);
            } else {
                FONT_WriteStringFlash(french_position_string[9], 20, 150 * 16, 65 * 16, 0x80000000, CENTRE);
                FONT_WriteStringFlash(french_position_string[9], 20, 146 * 16, 63 * 16, 0x802A5B72, CENTRE);
            }
            FONT_WriteStringFlash(french_position_string[bestpos_sortedpos], 32, 124 * 16, 58 * 16, 0x80000000, CENTRE);
            FONT_WriteStringFlash(french_position_string[bestpos_sortedpos], 32, 120 * 16, 56 * 16, 0x802A5B72, CENTRE);
            break;
        }

        lap = bestpos_lap;
        if (lap <= 0) {
            lap = 1;
        }
        if (lap >= 3) {
            lap = 2;
        }
        lap_string[0] = lap + '0';
        FONT_WriteStringFlash(lap_string, 40, 564 * 16, 177 * 16, 0x80000000, CENTRE);
        FONT_WriteStringFlash(lap_string, 40, 560 * 16, 175 * 16, 0x802A5B72, CENTRE);
        break;
    }

    for (lp = 0; lp < 8; lp++) {
        if (OVERLAY_message[lp].timer) {
            if (OVERLAY_message[lp].shadow) {
                FONT_WriteQuestion(OVERLAY_message[lp].text, OVERLAY_message[lp].size,
                        (OVERLAY_message[lp].xpos + 4) * 16, (OVERLAY_message[lp].ypos + 2) * 16, 0x80000000,
                        OVERLAY_message[lp].justification, OVERLAY_message[lp].box_width, OVERLAY_message[lp].size);
            }
            FONT_WriteQuestion(OVERLAY_message[lp].text, OVERLAY_message[lp].size, OVERLAY_message[lp].xpos * 16,
                    OVERLAY_message[lp].ypos * 16, 0x802A5B72, OVERLAY_message[lp].justification,
                    OVERLAY_message[lp].box_width, OVERLAY_message[lp].size);
            OVERLAY_message[lp].timer--;
        }
    }
}

/*
================
OVERLAYS_drawlargeclock

Draws a time in frames as minutes and seconds with large figures
================
*/
void OVERLAYS_drawlargeclock(int clock)
{
    int mins;
    int secs;
    int digit;
    panel_gfx_struct *pg;

    secs = clock / 60;
    mins = secs / 60;
    secs %= 60;
    if (mins >= 10) {
        digit = mins / 10;
        pg = &panel_gfx[PANELGFX_LARGE_0 + digit];
        OVERLAYS_NuRndrRectUV2di_480(pg->sx - pg->w / 2 - pg->x_off * 2, pg->sy, pg->w, pg->h, pg->u0, pg->v0,
                pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    }
    digit = mins % 10;
    pg = &panel_gfx[PANELGFX_LARGE_0 + digit];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx - pg->w / 2 - pg->x_off, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
            pg->v0 + pg->v1, pg->col, materials[pg->mat]);

    pg = &panel_gfx[PANELGFX_LARGE_COLON];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx - pg->w / 2, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
            pg->v0 + pg->v1, pg->col, materials[pg->mat]);

    digit = secs / 10;
    pg = &panel_gfx[PANELGFX_LARGE_0 + digit];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx - pg->w / 2 + pg->x_off, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
            pg->v0 + pg->v1, pg->col, materials[pg->mat]);
    digit = secs % 10;
    pg = &panel_gfx[PANELGFX_LARGE_0 + digit];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx - pg->w / 2 + pg->x_off * 2, pg->sy, pg->w, pg->h, pg->u0, pg->v0,
            pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
}

/*
================
OVERLAYS_DrawClock

Counts game_clock down and timer up by a frame while the game runs, and draws the time since the start and, with
large figures, the time that is left
================
*/
void OVERLAYS_DrawClock(void)
{
    int x_offset;

    if (paused == 0 && game_status == GAMESTATUS_RUNNING && stop_game_clock == 0 && game_clock > 0) {
        if (cheats[CHEAT_UNLIMITED_TIME].activated != 1) {
            game_clock--;
        }
        timer++;
    }

    master_seconds = game_clock / 60;

    game_minutes = timer / 3600;
    game_seconds = timer / 60 - game_minutes * 60;
    game_milli = timer % 60 * 1.6666667;

    if (nodraw == 0) {
        x_offset = 0;
        switch (language) {
        case 0:
        default:
            FONT_WriteStringFlash("Time:", 18, 40 * 16, 15 * 16, 0x802A5B72, LEFT_JUSTIFY);
            break;
        case 1:
            FONT_WriteStringFlash("Temps :", 18, 40 * 16, 15 * 16, 0x802A5B72, LEFT_JUSTIFY);
            x_offset = 32;
            break;
        case 2:
            FONT_WriteStringFlash("Zeit:", 18, 40 * 16, 15 * 16, 0x802A5B72, LEFT_JUSTIFY);
            break;
        }

        if (game_minutes >= 10) {
            FONT_WriteNumberFlash(game_minutes, 18, (x_offset + 100) * 16, 15 * 16, 0x802A5B72, LEFT_JUSTIFY);
        } else {
            FONT_WriteStringNumberFlash("0", game_minutes, 18, (x_offset + 100) * 16, 15 * 16, 0x802A5B72,
                    LEFT_JUSTIFY);
        }

        if (game_seconds >= 10) {
            FONT_WriteStringNumberFlash(":", game_seconds, 18, (x_offset + 130) * 16, 15 * 16, 0x802A5B72,
                    LEFT_JUSTIFY);
        } else {
            FONT_WriteStringNumberFlash(":0", game_seconds, 18, (x_offset + 130) * 16, 15 * 16, 0x802A5B72,
                    LEFT_JUSTIFY);
        }
        if (game_milli >= 10) {
            FONT_WriteStringNumberFlash(",", game_milli, 18, (x_offset + 165) * 16, 15 * 16, 0x802A5B72, LEFT_JUSTIFY);
        } else {
            FONT_WriteStringNumberFlash(",0", game_milli, 18, (x_offset + 165) * 16, 15 * 16, 0x802A5B72, LEFT_JUSTIFY);
        }

        OVERLAYS_drawlargeclock(game_clock);
    }
}

int bounce = 0;
int bouncemul = 768;
int bouncedif = 0x2000;
int bouncespd = 1;
float bounceamp = 64.0f;
int bouncespd2 = 1024;
float bounceamp2 = 384.0f;
// for each map two points on its picture, and where they lie in the world
_map2d_struc map2d_info[] = {
    { 89.0f, 367.0f, -2550.0f, -252.0f, 280.0f, 13.0f, 2596.0f, 9295.0f },
    { 44.0f, 280.0f, -2930.873f, 505.824f, 492.0f, 142.0f, 4810.1694f, 2871.9575f },
    { 94.0f, 321.0f, -1438.2919f, 5208.419f, 250.0f, 208.0f, 695.9133f, 6777.2373f },
    { 64.0f, 256.0f, -207.0f, 0.0f, 180.0f, 140.0f, 0.0f, 207.0f },
    { 236.0f, 190.0f, -2197.049f, 1550.1294f, 352.0f, 282.0f, -1268.3103f, 774.87354f },
    { 170.0f, 482.0f, 2267.7715f, 1397.5721f, 446.0f, 202.0f, 6224.3833f, 5257.444f },
    { 82.0f, 212.0f, -3216.6187f, 1972.2651f, 268.0f, 494.0f, 552.50824f, -3808.0208f },
    { 34.0f, 450.0f, -2553.731f, -1081.1779f, 314.0f, 360.0f, 4098.9785f, 1077.0011f },
    { 82.0f, 212.0f, -3216.6187f, 1972.2651f, 268.0f, 494.0f, 552.50824f, -3808.0208f },
    { 82.0f, 212.0f, -3216.6187f, 1972.2651f, 268.0f, 494.0f, 552.50824f, -3808.0208f },
    { 20.0f, 48.0f, -4440.0f, 7798.0f, 188.0f, 348.0f, -27.8f, 28.35f },
    { 276.0f, 196.0f, 2983.52f, 1696.34f, 194.0f, 266.0f, 2738.16f, 1488.54f },
    { 466.0f, 102.0f, 2474.0f, 2146.0f, 364.0f, 168.0f, 1257.0f, 1374.0f },
    { 120.0f, 60.0f, -3417.0f, 2688.0f, 475.0f, 252.0f, -265.0f, 996.0f }
};
int map2d = 0;
float map2da = 0.31f;

/*
================
OVERLAYS_DrawMap

Draws the map around the first car, which turns with it and shows more the faster the car is, with the yakuza
cars and other things on it. Also draws the meters and marks over the yakuza cars.
================
*/
void OVERLAYS_DrawMap(void)
{
    NUVEC vector;
    NUVEC result_vector;
    int i;
    int arrowgfx;
    int gfx;
    int bargfx;
    float dist;
    float uvs[4][2];
    NUVEC pos;
    NUVEC scrpos;
    float str;
    int y;
    int t;
    panel_gfx_struct *pg;

    scale = 0.45f - car_speed * 0.028f;
    if (map2d == 3 || map2d == 11) {
        scale = 0.25f;
    }

    pivot_point[0] = map2d_info[map2d].mx1 / 512.0f + (vehicle[0].pos.x - map2d_info[map2d].vx1)
            / (map2d_info[map2d].vx2 - map2d_info[map2d].vx1)
            * ((map2d_info[map2d].mx2 - map2d_info[map2d].mx1) / 512.0f);
    pivot_point[1] = map2d_info[map2d].my1 / 512.0f + (vehicle[0].pos.z - map2d_info[map2d].vz1)
            / (map2d_info[map2d].vz2 - map2d_info[map2d].vz1)
            * ((map2d_info[map2d].my2 - map2d_info[map2d].my1) / 512.0f);

    uvs_map[0][0] = pivot_point[0] - 0.5 + scale;
    uvs_map[0][1] = pivot_point[1] - 0.5 + scale;
    uvs_map[1][0] = pivot_point[0] + 0.5 - scale;
    uvs_map[1][1] = pivot_point[1] - 0.5 + scale;
    uvs_map[2][0] = pivot_point[0] - 0.5 + scale;
    uvs_map[2][1] = pivot_point[1] + 0.5 - scale;
    uvs_map[3][0] = pivot_point[0] + 0.5 - scale;
    uvs_map[3][1] = pivot_point[1] + 0.5 - scale;

    for (i = 0; i < 4; i++) {
        vector.x = uvs_map[i][0] - pivot_point[0];
        vector.y = uvs_map[i][1] - pivot_point[1];
        vector.z = 0.0f;
        NuVecRotateZ(&result_vector, &vector, car_y_angle);
        uvs[i][0] = result_vector.x + pivot_point[0];
        uvs[i][1] = result_vector.y + pivot_point[1];
    }

    if (cheats[CHEAT_FISH_EYE].activated == 1) {
        NuRndrTriStrip2di(pts_map[4], uvs[0], 4, 0x80808080, materials[MAT_MAP1]);
    } else {
        NuRndrTriStrip2di(pts_map[0], uvs[0], 4, 0x80808080, materials[MAT_MAP1]);
    }

    if (collide_dim_sums) {
        DRAW_DrawCollidablesOnMap();
    }

    bounce += bouncespd;

    for (i = 15; i >= 0; i--) {
        if (yakuza[i].activated && yakuza[i].processdistance > 0.0f && yakuza[i].vehdist <= yakuza[i].processdistance) {
            t = yakuza[i].drawonmap;
            if (t) {
                if (t == 3) {
                    if (yakuza[i].activated & 0x4) {
                        t = 6;
                    }
                }
                OVERLAYS_AddPositionsOfOtherObjects(&yakuza[i].veh->pos, t, &yakuza[i]);
            }

            if (yakuza[i].draw2dgfx) {
                pos.x = yakuza[i].veh->pos.x;
                pos.y = yakuza[i].veh->pos.y - heightadjustment;
                pos.z = yakuza[i].veh->pos.z;
                OVERLAYS_GetScreenCoord(&pos, &scrpos);

                str = 0.0f;
                arrowgfx = -1;
                gfx = -1;
                bargfx = -1;
                dist = -1.0f;
                switch (yakuza[i].draw2dgfx) {
                default:
                    break;
                case 1:
                    break;
                case 2:
                case 5:
                    gfx = PANELGFX_YAKMETER;
                    bargfx = PANELGFX_YAKMETERBOX;
                    arrowgfx = PANELGFX_SMALLARROW;
                    dist = yakuza[i].vehdist;

                    if (yakuza[i].total_damage > 0.0f) {
                        str = 1.0f - yakuza[i].total_damage / yakuza[i].maxdamage;
                    } else {
                        str = 1.0f;
                    }
                    break;
                case 7:
                    gfx = PANELGFX_ENEMYMETER;
                    bargfx = PANELGFX_YAKMETERBOX;
                    arrowgfx = PANELGFX_SMALLARROW;
                    dist = yakuza[i].vehdist;

                    if (yakuza[i].total_damage > 0.0f) {
                        str = 1.0f - yakuza[i].total_damage / yakuza[i].maxdamage;
                    } else {
                        str = 1.0f;
                    }
                    break;
                case 3:
                    gfx = PANELGFX_RADTRUCKICON;
                    arrowgfx = PANELGFX_SMALLARROW;
                    dist = yakuza[i].vehdist;
                    break;
                case 4:
                    arrowgfx = PANELGFX_SMALLARROW;
                    dist = yakuza[i].vehdist;
                    break;
                }

                if (scrpos.z > gfxminz && scrpos.z < gfxmaxz) {
                    if (arrowgfx >= 0) {
                        pg = &panel_gfx[arrowgfx];
                        if (dist < pg->drawdist) {
                            y = SIN16(bounce * bouncemul + i * bouncedif) * bounceamp;
                            OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy + y, pg->w, pg->h, pg->u0,
                                    pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                        }
                    }
                    if (gfx >= 0) {
                        pg = &panel_gfx[gfx];
                        if (dist < pg->drawdist) {
                            OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy, pg->w, pg->h, pg->u0,
                                    pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                        }
                    }
                    if (bargfx >= 0) {
                        if (str < 0.0f) {
                            str = 0.0f;
                        }
                        if (str > 1.0f) {
                            str = 1.0f;
                        }
                        pg = &panel_gfx[bargfx];
                        if (dist < pg->drawdist) {
                            OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy, pg->w * str, pg->h,
                                    pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                        }
                    }
                }
            }
        }
    }
    for (i = 0; i < mapicon; i++) {
        if (map_icons[i].type >= 0) {
            OVERLAYS_DrawPositionsOfOtherObjects(&map_icons[i].pos, map_icons[i].type, map_icons[i].yak);
            map_icons[i].type = -1;
        }
    }

    pg = &panel_gfx[PANELGFX_MAP_OVERLAY];
    OVERLAYS_NuRndrRectUV2di_480(pg->sx, pg->sy, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);

    mapicon = 0;
}

float d_xmax = 400.0f;
float d_xmul = 0.006f;
float d_ymax = 400.0f;
float d_ymul = 0.006f;
float map_left = 465.0f;
float map_right = 602.0f;
float map_top = 19.0f;
float map_bottom = 63.0f;
float map_botfrig = -6.0f;

/*
================
OVERLAYS_AddPositionsOfOtherObjects

Keeps a thing to be drawn on the map in this frame. yak is its yakuza car or NULL.
================
*/
void OVERLAYS_AddPositionsOfOtherObjects(NUVEC *obj_position, int type, YAKUZA_yakuza_struct *yak)
{
    map_icons[mapicon].pos.x = obj_position->x;
    map_icons[mapicon].pos.y = obj_position->y;
    map_icons[mapicon].pos.z = obj_position->z;
    map_icons[mapicon].type = type;
    map_icons[mapicon].yak = yak;
    mapicon++;
    if (mapicon >= 32) {
        mapicon = 0;
    }
}

/*
================
OVERLAYS_DrawPositionsOfOtherObjects

Draws a thing on the map. A yakuza car beyond the map's edge is an arrow at the edge; other things out there
are left out.
================
*/
void OVERLAYS_DrawPositionsOfOtherObjects(NUVEC *obj_position, int type, YAKUZA_yakuza_struct *yak)
{
    NUVEC rotated_vector;
    NUVEC offset_vector;
    NUVEC unit_vector;
    NUVEC screen_coord;
    int offset;
    float scale_x;
    panel_gfx_struct *pg;

    offset_vector.x = (obj_position->x - vehicle[0].pos.x) / (map2d_info[map2d].vx2 - map2d_info[map2d].vx1)
            * ((map2d_info[map2d].mx2 - map2d_info[map2d].mx1) / 512.0f);
    offset_vector.z = (obj_position->z - vehicle[0].pos.z) / (map2d_info[map2d].vz2 - map2d_info[map2d].vz1)
            * ((map2d_info[map2d].my2 - map2d_info[map2d].my1) / 512.0f);
    offset_vector.y = obj_position->y - vehicle[0].pos.y;
    NuVecRotateY(&rotated_vector, &offset_vector, car_y_angle);

    scale_x = (0.5f - scale) * 2.0f;

    unit_vector.x = rotated_vector.x * 148.0f / scale_x;
    unit_vector.z = rotated_vector.z * (55.0f * 224.0f / 240.0f) / scale_x;

    if (cheats[CHEAT_FISH_EYE].activated == 1) {
        screen_coord.x = -unit_vector.x + 534.0f;
    } else {
        screen_coord.x = unit_vector.x + 534.0f;
    }
    screen_coord.y = unit_vector.z + 16.0f + 55.0f * 224.0f / 240.0f / 2.0f;

    if (yak) {
        // beyond the edge offset picks one of the four arrows that stand behind the block in panel_gfx
        offset = 0;
        if (screen_coord.x < map_left) {
            screen_coord.x = map_left;
            offset = 2;
        }
        if (screen_coord.x > map_right) {
            screen_coord.x = map_right;
            offset = 4;
        }
        if (screen_coord.y < map_top) {
            screen_coord.y = map_top;
            offset = 1;
        }
        if (screen_coord.y > map_bottom) {
            screen_coord.y = map_bottom - map_botfrig;
            offset = 3;
        }
        switch (type) {
        default:
        case 1:
        case 2:
            pg = &panel_gfx[PANELGFX_BUSMAPBLOCK + offset];
            break;
        case 3:
            pg = &panel_gfx[PANELGFX_YAKUZAMAPBLOCK + offset];
            break;
        case 6:
            pg = &panel_gfx[PANELGFX_YAKUZAWITHPLATEMAPBLOCK + offset];
            break;
        }
        if (offset == 0) {
            OVERLAYS_NuRndrRectUV2di_480_Rot(screen_coord.x * 16.0f, screen_coord.y * 16.0f, pg->w, pg->h, pg->u0,
                    pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat],
                    -yak->veh->rot.y + car_y_angle);
        } else {
            OVERLAYS_NuRndrRectUV2di_480(screen_coord.x * 16.0f - pg->w / 2.0f,
                    screen_coord.y * 16.0f - pg->h / 2.0f * 224.0f / 240.0f, pg->w, pg->h, pg->u0, pg->v0,
                    pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
        }
        return;
    }

    if (screen_coord.x > 460.0f && screen_coord.x < 608.0f && screen_coord.y > 15.0f && screen_coord.y < 67.0f) {
        switch (type) {
        default:
            break;
        case 4:
            pg = &panel_gfx[PANELGFX_MAPDIMSUM];
            OVERLAYS_NuRndrRectUV2di_480(pg->sx + screen_coord.x * 16.0f - pg->w / 2.0f,
                    pg->sy + screen_coord.y * 16.0f - pg->h / 2.0f * 224.0f / 240.0f, pg->w, pg->h, pg->u0, pg->v0,
                    pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            break;
        case 5:
            pg = &panel_gfx[PANELGFX_MAPDIMSUM];
            OVERLAYS_NuRndrRectUV2di_480(pg->sx + screen_coord.x * 16.0f - pg->w / 2.0f,
                    pg->sy + screen_coord.y * 16.0f - pg->h / 2.0f * 224.0f / 240.0f, pg->w, pg->h, pg->u0, pg->v0,
                    pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            break;
        case 7:
            pg = &panel_gfx[PANELGFX_MAPDIMSUM];
            OVERLAYS_NuRndrRectUV2di_480(pg->sx + screen_coord.x * 16.0f - pg->w / 2.0f,
                    pg->sy + screen_coord.y * 16.0f - pg->h / 2.0f * 224.0f / 240.0f, pg->w, pg->h, pg->u0, pg->v0,
                    pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            break;
        }
    }
}

/*
================
OVERLAYS_DrawArrow

Draws the arrow that points to overlay_arrowtarget, and the speedometer: miles per hour in English, kilometres
in French and German
================
*/
void OVERLAYS_DrawArrow(void)
{
    NUMTX new_matrix;
    NUMTX matrix;
    float dx;
    float dz;
    float u;
    short mph;

    dx = camera_1.pos.x - overlay_arrowtarget.x;
    dz = camera_1.pos.z - overlay_arrowtarget.z;

    rotation_of_arrow = NuAtan2D(dx, dz);
    rotation_of_arrow -= camera_1.rot.y + 0x8000;
    if (cheats[CHEAT_FISH_EYE].activated == 1) {
        rotation_of_arrow = -rotation_of_arrow;
    }

    if (drawdirectionarrow) {
        NUVEC amb_light = { 5.73f, 1.73f, 0.5f };
        NUCOLOUR3 col = { 0.0955f, 0.0355f, 0.05f };
        NUCOLOUR3 dummy_col = { 0.0f };
        NUVEC light_dir1 = { 0.0f, 10.0f, 0.0f };

        SS_SetWorldCamera(&camera_2);

        matrix = numtx_identity;
        NuMtxRotateY(&matrix, rotation_of_arrow);
        NuMtxScale(&matrix, &arrow_scale);
        matrix._30 = arrow_position.x;
        matrix._31 = arrow_position.y;
        matrix._32 = arrow_position.z;

        new_matrix = arrow_obj.special->instance->mtx;
        NuMtxMul(&new_matrix, &new_matrix, &matrix);

        NuRndrSetAmbientLight(&amb_light);
        NuRndrSetDirectionalLights(&light_dir1, &col, &ZERO_VECTOR, &dummy_col, &ZERO_VECTOR, &dummy_col);

        NuSpecialDrawAt(&arrow_obj, &new_matrix);

        SS_RestoreWorldCamera();
    }

    NuRndrRect2di(40 * 16, 30 * 16, 256 * 16, 16 * 16, 0x80808080, materials[MAT_BLACK_REV]);

    u = car_speed * 0.23f;

    NuRndrRectUV2di(40 * 16, 30 * 16, u * 256.0f * 16.0f, 16 * 16, 0.0f, 0.0f, u, 1.0f, 0x80808080,
            materials[MAT_COLOUR_REV]);

    switch (language) {
    case 0:
    default:
        mph = car_speed * 30.0f;
        FONT_WriteNumberFlash(mph, 20, 90 * 16, 37 * 16, 0x802A5B72, LEFT_JUSTIFY);
        FONT_WriteStringFlash("MPH", 16, 130 * 16, 39 * 16, 0x802A5B72, LEFT_JUSTIFY);
        break;
    case 1:
    case 2:
        mph = car_speed * 48.280415f;
        FONT_WriteNumberFlash(mph, 20, 84 * 16, 37 * 16, 0x802A5B72, LEFT_JUSTIFY);
        FONT_WriteStringFlash("Km/h", 16, 130 * 16, 39 * 16, 0x802A5B72, LEFT_JUSTIFY);
        break;
    }
}

/*
================
OVERLAYS_Draw2DTargetsOverCollidableObjects

Draws marks over a thing on the ground. With collide_dim_sums these are for the dim sum stands (types 30 to 35):
a jumping arrow, three arrows around the stand from further away, one from still further, and the price.
Otherwise it is only a jumping arrow, over the briefcase (58) and the jade cane (62).
================
*/
void OVERLAYS_Draw2DTargetsOverCollidableObjects(NUVEC *position, short object_type)
{
    NUVEC pos;
    NUVEC scrpos;
    panel_gfx_struct *pg;
    float dist;
    float dx;
    float dz;
    float y;

    if (collide_dim_sums) {
        if (object_type >= 30 && object_type < 36) {
            pos.x = position->x;
            pos.y = position->y - dimsumheightadjustment;
            pos.z = position->z;
            OVERLAYS_GetScreenCoord(&pos, &scrpos);
            if (scrpos.z > gfxminz && scrpos.z < gfxmaxz) {
                dx = position->x - vehicle[0].pos.x;
                dz = position->z - vehicle[0].pos.z;
                dist = dx * dx + dz * dz;
                pg = &panel_gfx[PANELGFX_SMALLARROW];
                if (dist < 16000.0f) {
                    y = SIN16(bounce * 1024) * bounceamp;
                    OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy + y, pg->w, pg->h, pg->u0, pg->v0,
                            pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                } else if (dist < 32000.0f) {
                    y = dist;
                    // above, and a third of a circle to both sides
                    dx = SIN16(0) * y * arrowscale;
                    dz = COS16(0) * y * arrowscale * arrowaspect;
                    pg = &panel_gfx[PANELGFX_SMALLARROWTOP];
                    OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx + dx, scrpos.y - pg->sy - dz, pg->w, pg->h, pg->u0,
                            pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                    pg = &panel_gfx[PANELGFX_SMALLARROWRIGHT];
                    dx = SIN16(0x10000 / 3) * y * arrowscale;
                    dz = COS16(0x10000 / 3) * y * arrowscale * arrowaspect;
                    OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx + dx, scrpos.y - pg->sy - dz, pg->w, pg->h, pg->u0,
                            pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                    pg = &panel_gfx[PANELGFX_SMALLARROWLEFT];
                    OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx - dx, scrpos.y - pg->sy - dz, pg->w, pg->h, pg->u0,
                            pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                } else if (dist < pg->drawdist) {
                    OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy, pg->w, pg->h, pg->u0, pg->v0,
                            pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                }
                pg = &panel_gfx[PANELGFX_DIMSUMPRICE3];
                if (dist < pg->drawdist) {
                    switch (object_type) {
                    default:
                        break;
                    case 31:
                    case 34:
                        pg = &panel_gfx[PANELGFX_DIMSUMPRICE7];
                        break;
                    case 32:
                    case 35:
                        pg = &panel_gfx[PANELGFX_DIMSUMPRICE10];
                        break;
                    }
                    OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy, pg->w, pg->h, pg->u0, pg->v0,
                            pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                }
            }
        }
        return;
    }

    switch (object_type) {
    default:
        break;
    case 58:
    case 62:
        pos.x = position->x;
        pos.y = position->y;
        pos.z = position->z;
        OVERLAYS_GetScreenCoord(&pos, &scrpos);
        if (scrpos.z > gfxminz && scrpos.z < gfxmaxz) {
            dx = position->x - vehicle[0].pos.x;
            dz = position->z - vehicle[0].pos.z;
            dist = dx * dx + dz * dz;
            pg = &panel_gfx[PANELGFX_SMALLARROW];
            if (dist < 16000.0f) {
                y = SIN16(bounce * 1024) * bounceamp;
                OVERLAYS_NuRndrRectUV2di_480(scrpos.x - pg->sx, scrpos.y - pg->sy + y, pg->w, pg->h, pg->u0, pg->v0,
                        pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            }
        }
        break;
    }
}

/*
================
OVERLAYS_Draw2DTargetsOverVehicles

Works out where the first car is on the screen, and does nothing with it
================
*/
void OVERLAYS_Draw2DTargetsOverVehicles(void)
{
    NUVEC pos_2d;
    NUVEC position;

    position = vehicle[0].pos;

    position.y += 10.0f;
    OVERLAYS_GetScreenCoord(&position, &pos_2d);
}

/*
================
OVERLAYS_GetScreenCoord

Works out where a place in the world is on the screen, in sixteenths of a pixel. z is the distance from the
camera.
================
*/
void OVERLAYS_GetScreenCoord(NUVEC *position, NUVEC *screen_coord)
{
    NuCameraTransformScreen(screen_coord, position, 1, NULL);
    screen_coord->x = -(32767.0f - screen_coord->x);
    screen_coord->y = -(32767.0f - screen_coord->y);
    screen_coord->x += 320.0f * 16.0f;
    screen_coord->y += 112.0f * 16.0f;
}
