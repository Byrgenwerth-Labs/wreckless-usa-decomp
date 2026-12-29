#include "nu2.h"
#include "edtools.h"

#define EDUI_FILE "..\\nu2.ps2\\edtools\\edui.c"
#define EDUI_FONT_H ((NuFntHeight + (NuFntHeight >> 2)) >> 3)
/* Our names for strict float min/max macros matching RGBtoHSV. */
#define EDUI_FMAX(a, b) ((a) > (b) ? (a) : (b))
#define EDUI_FMIN(a, b) ((a) < (b) ? (a) : (b))

NUMTL *uimtls[4];
int item_width;
int ui_bgmtl = 0; /* guess */
float cliph = 0.0f; /* guess */
float clips = 0.0f; /* guess */
float clipv = 0.0f; /* guess */
float clipg = 0.0f; /* guess */
char *textcaps[4] = { "0123456789", "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ_ .-" }; /* guess */
char *textlow[4] = { "0123456789", "abcdefghij", "klmnopqrst", "uvwxyz_ .-" }; /* guess */
char *textrow[4];
EdUIItem *edui_last_item = NULL;

/* Converts an HSV colour (h in [0, 360], s and v in [0, 1]) to RGB. */
static inline void HSVtoRGB(float h, float s, float v, float *r, float *g, float *b)
{
    int i;
    float f;
    float p;
    float q;
    float t;

    if (s == 0.0f) {
        *r = v;
        *g = v;
        *b = v;
    } else {
        if (h == 360.0f) {
            h = 0.0f;
        }
        h /= 60.0f;
        i = (int)NuFloor(h);
        f = h - (float)i;
        p = v * (1.0f - s);
        q = v * (1.0f - (s * f));
        t = v * (1.0f - (s * (1.0f - f)));
        switch (i) {
        case 0:
            *r = v;
            *g = t;
            *b = p;
            break;
        case 1:
            *r = q;
            *g = v;
            *b = p;
            break;
        case 2:
            *r = p;
            *g = v;
            *b = t;
            break;
        case 3:
            *r = p;
            *g = q;
            *b = v;
            break;
        case 4:
            *r = t;
            *g = p;
            *b = v;
            break;
        case 5:
            *r = v;
            *g = p;
            *b = q;
            break;
        }
    }
}

/* Converts an RGB colour to HSV (h in [0, 360], s in [0, 1], v = max(r, g, b)). */
static inline void RGBtoHSV(float r, float g, float b, float *h, float *s, float *v)
{
    float max;
    float min;
    float delta;

    max = EDUI_FMAX(r, EDUI_FMAX(g, b));
    min = EDUI_FMIN(r, EDUI_FMIN(g, b));
    *v = max;
    if (max != 0.0f) {
        *s = (max - min) / max;
    } else {
        *s = 0.0f;
    }
    if (*s == 0.0f) {
        *h = 0.0f;
    } else {
        delta = max - min;
        if (r == max) {
            *h = (g - b) / delta;
        } else if (g == max) {
            *h = 2.0f + ((b - r) / delta);
        } else if (b == max) {
            *h = 4.0f + ((r - g) / delta);
        }
        *h *= 60.0f;
        if (*h < 0.0f) {
            *h += 360.0f;
        }
    }
}

/* Allocates and initializes a menu with its geometry, font, cancel callback, and optional title string. */
EdUIMenu *eduiMenuCreate(int x, int y, int w, int h, NUFNT *font, EdUIMenuCancelFn *cancelCb, char *title)
{
    int size;
    EdUIMenu *menu;

    size = sizeof(EdUIMenu);
    if (title != NULL) {
        size += NuStrLen(title) + 1;
    }
    menu = NuMemAllocFn(size, EDUI_FILE, 0x1b6);
    if (menu != NULL) {
        memset(menu, 0, size);
        menu->x = x;
        menu->y = y;
        menu->w = w;
        menu->h = h;
        menu->font = font;
        menu->cancel = cancelCb;
        menu->title = (char *)(menu + 1);
        if (title != NULL) {
            NuStrCpy(menu->title, title);
        }
    }
    return menu;
}

/* Attaches a child menu to the end of a parent menu's child chain; returns 1 on success or 0 if already attached. */
int eduiMenuAttach(EdUIMenu *parent, EdUIMenu *child)
{
    if (child->parent == NULL) {
        while (parent->child != NULL) {
            parent = parent->child;
        }
        child->parent = parent;
        parent->child = child;
        return 1;
    }
    return 0;
}

/* Detaches a menu and any attached child menus from its parent; returns 1 if detached or 0 if not attached. */
int eduiMenuDetach(EdUIMenu *menu)
{
    if (menu->parent != NULL) {
        if (menu->child != NULL) {
            eduiMenuDetach(menu->child);
        }
        menu->parent->child = NULL;
        menu->parent = NULL;
        return 1;
    }
    return 0;
}

/* Appends an item to a menu's doubly linked list, resets the visible scroll start, and records it as edui_last_item. */
EdUIItem *eduiMenuAddItem(EdUIMenu *menu, EdUIItem *item)
{
    EdUIItem *tail;

    tail = menu->tail;
    if (tail != NULL) {
        tail->succ = item;
    } else {
        menu->items = item;
    }
    menu->sel = menu->items;
    menu->tail = item;
    edui_last_item = item;
    item->prev = tail;
    menu->pad10 = NULL;
    item->succ = NULL;
    return item;
}

/* Sets a menu's width to the widest title or item label plus margin. */
void eduiMenuFitWidth(EdUIMenu *menu, int margin)
{
    EdUIItem *item;
    int maxw;
    int w;
    int h;

    maxw = 0;
    item = menu->items;
    NuFntSet(menu->font);
    if (menu->title != NULL) {
        w = NuFntPrintLen(menu->title) >> 4;
        if (w > maxw) {
            maxw = w;
        }
    }
    while (item != NULL) {
        switch (item->type) {
        case 1:
            h = EDUI_FONT_H;
            w = h * 10;
            break;
        case 2:
        case 3:
            if (item->text != NULL) {
                h = EDUI_FONT_H;
                w = (NuFntPrintLen(item->text) >> 4) + h;
            }
            break;
        default:
            if (item->text != NULL) {
                w = NuFntPrintLen(item->text) >> 4;
            }
            break;
        }
        if (w > maxw) {
            maxw = w;
        }
        item = item->succ;
    }
    maxw += margin;
    menu->w = maxw;
}

/* Sets or replaces a menu item's label text, reallocating its buffer if needed; returns 1 on success or 0 on allocation failure. */
int eduiItemSetText(EdUIItem *item, char *text)
{
    if (item->text != NULL && NuStrLen(item->text) < NuStrLen(text)) {
        NuMemFreeFn(item->text, EDUI_FILE, 0x265);
        item->text = NULL;
    }
    if (item->text == NULL) {
        item->text = NuMemAllocFn(NuStrLen(text) + 1, EDUI_FILE, 0x26a);
    }
    if (item->text != NULL) {
        NuStrCpy(item->text, text);
        return 1;
    }
    return 0;
}

/* Allocates and initializes a selectable menu item (type 0) with its colours, callbacks, and label text. */
EdUIItem *eduiItemSelCreate(void *data, EdUIColours *colours, int flags, int param, EdUIItemCbFn *cb, char *text)
{
    EdUISel *sel;

    sel = NuMemAllocFn(sizeof(EdUISel), EDUI_FILE, 0x27f);
    if (sel != NULL) {
        memset(sel, 0, sizeof(EdUISel));
        sel->hdr.type = 0;
        sel->hdr.data = data;
        sel->hdr.colours = *colours;
        sel->hdr.align = FNT_CENTRE;
        sel->hdr.flags = flags;
        sel->hdr.pad14 = param;
        sel->hdr.process = eduicbProcessSel;
        sel->hdr.render = eduicbRenderSel;
        sel->hdr.destroy = eduicbItemDestroy;
        eduiItemSetText((EdUIItem *)sel, text);
        sel->cb = cb;
        return (EdUIItem *)sel;
    }
    return NULL;
}

/* Allocates and initializes a selectable menu item that renders a clipboard colour preview swatch. */
EdUIItem *eduiItemSelWithClipColourCreate(void *data, EdUIColours *colours, int flags, int param, EdUIItemCbFn *cb, char *text)
{
    EdUIItem *item;

    item = eduiItemSelCreate(data, colours, flags, param, cb, text);
    if (item != NULL) {
        item->render = eduicbRenderSelWithClipColour;
    }
    return item;
}

/* Allocates and initializes a checkbox menu item (type 2). */
EdUIItem *eduiItemCheckCreate(void *data, EdUIColours *colours, int state, int param, EdUIItemCbFn *cb, char *text)
{
    EdUIItem *item;

    item = eduiItemSelCreate(data, colours, state, param, cb, text);
    if (item != NULL) {
        item->process = eduicbProcessSel;
        item->type = 2;
        item->render = eduicbRenderCheck;
    }
    return item;
}

/* Allocates and initializes a toggle menu item (type 3). */
EdUIItem *eduiItemToggleCreate(void *data, EdUIColours *colours, int state, int param, EdUIItemCbFn *cb, char *text)
{
    EdUIItem *item;

    item = eduiItemSelCreate(data, colours, state, param, cb, text);
    if (item != NULL) {
        item->process = eduicbProcessSel;
        item->type = 3;
        item->render = eduicbRenderCheck;
    }
    return item;
}

/* Creates and configures the four UI background materials with different alpha blend modes. */
void eduiInitMaterials(void)
{
    uimtls[0] = NuMtlCreate(1);
    uimtls[0]->diffuse.r = 0.5f;
    uimtls[0]->diffuse.g = 0.5f;
    uimtls[0]->diffuse.b = 0.5f;
    uimtls[0]->attrib.cull = 2;
    uimtls[0]->attrib.zmode = 3;
    uimtls[0]->alpha = 1.0f;
    uimtls[0]->attrib.alpha = 0;
    NuMtlUpdate(uimtls[0]);

    uimtls[1] = NuMtlCreate(1);
    uimtls[1]->diffuse.r = 0.2f;
    uimtls[1]->diffuse.g = 0.2f;
    uimtls[1]->diffuse.b = 0.2f;
    uimtls[1]->attrib.cull = 2;
    uimtls[1]->attrib.zmode = 3;
    uimtls[1]->alpha = 0.999f;
    uimtls[1]->attrib.alpha = 3;
    NuMtlUpdate(uimtls[1]);

    uimtls[2] = NuMtlCreate(1);
    uimtls[2]->diffuse.r = 0.2f;
    uimtls[2]->diffuse.g = 0.2f;
    uimtls[2]->diffuse.b = 0.2f;
    uimtls[2]->attrib.cull = 2;
    uimtls[2]->attrib.zmode = 3;
    uimtls[2]->alpha = 0.999f;
    uimtls[2]->attrib.alpha = 2;
    NuMtlUpdate(uimtls[2]);

    uimtls[3] = NuMtlCreate(1);
    uimtls[3]->diffuse.r = 0.2f;
    uimtls[3]->diffuse.g = 0.2f;
    uimtls[3]->diffuse.b = 0.2f;
    uimtls[3]->attrib.cull = 2;
    uimtls[3]->attrib.zmode = 3;
    uimtls[3]->alpha = 0.999f;
    uimtls[3]->attrib.alpha = 1;
    NuMtlUpdate(uimtls[3]);
}

/* Destroys all items in a menu and frees the menu structure. */
void eduiMenuDestroy(EdUIMenu *menu)
{
    EdUIItem *item;
    EdUIItem *next;

    while (menu->items != NULL) {
        item = menu->items;
        next = item->succ;
        item->destroy(menu, item);
        menu->items = next;
    }
    NuMemFreeFn(menu, EDUI_FILE, 0x1a7);
}

/* Draws four diagonal hatch lines across an item rectangle when the item is disabled. */
void eduiDrawDisabled(EdUIItem *item, int x, int y, int w, int h)
{
    if (item->disabled != 0) {
        x <<= 4;
        y <<= 3;
        w <<= 4;
        h <<= 3;
        NuRndrLine2di(x, y, x + (w >> 2), y + h, item->colours.fg[0], uimtls[ui_bgmtl]);
        NuRndrLine2di(x + (w >> 2), y, x + (w >> 1), y + h, item->colours.fg[0], uimtls[ui_bgmtl]);
        NuRndrLine2di(x + (w >> 1), y, x + ((w * 3) >> 2), y + h, item->colours.fg[0], uimtls[ui_bgmtl]);
        NuRndrLine2di(x + ((w * 3) >> 2), y, x + w, y + h, item->colours.fg[0], uimtls[ui_bgmtl]);
    }
}

/* Renders a selectable menu item with its background rectangle and aligned label text. */
int eduicbRenderSel(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    int h;
    int yoff;

    h = EDUI_FONT_H;
    item->x = x;
    item->y = y;
    yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 3, item->colours.bg[item->flags], uimtls[ui_bgmtl]);
    NuFntSetPen(item->colours.fg[item->flags]);
    switch (item->align) {
    case FNT_LEFT:
        NuFntPrintEx(x << 4, (y << 3) + yoff, FNT_LEFT, item->text);
        break;
    case FNT_RIGHT:
        NuFntPrintEx((x + w) << 4, (y << 3) + yoff, FNT_RIGHT, item->text);
        break;
    case FNT_CENTRE:
    default:
        NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, item->align, item->text);
        break;
    }
    return h;
}

/* Renders a selectable menu item together with a preview swatch of the clipboard colour or grey value. */
int eduicbRenderSelWithClipColour(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    NUCOLOUR32 cols[4];
    float r;
    float g;
    float b;
    int h;
    int yoff;
    NUCOLOUR32 col;

    h = EDUI_FONT_H;
    item->x = x;
    item->y = y;
    yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 3, item->colours.bg[item->flags], uimtls[ui_bgmtl]);
    NuFntSetPen(item->colours.fg[item->flags]);
    NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, FNT_CENTRE, item->text);
    if (item->type == 7) {
        HSVtoRGB(cliph, clips, clipv, &r, &g, &b);
    } else {
        r = clipg;
        g = clipg;
        b = clipg;
    }
    col = 0x80000000 + ((int)(b * 255.0f) << 16) + ((int)(g * 255.0f) << 8) + (int)(r * 255.0f);
    cols[0] = col;
    cols[1] = col;
    cols[2] = col;
    cols[3] = col;
    NuRndrGradRect2di(((x + w) - 45) << 4, y << 3, 40 << 4, h << 3, cols, uimtls[ui_bgmtl]);
    return h;
}

/* Renders a checkbox menu item with its label and a filled or outlined checkmark. */
int eduicbRenderCheck(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    int h;
    int yoff;
    int x1;
    int y1;

    h = EDUI_FONT_H;
    item->x = x;
    item->y = y;
    yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 3, item->colours.bg[0], uimtls[ui_bgmtl]);
    NuFntSetPen(item->colours.fg[0]);
    NuFntPrintEx(x << 4, (y << 3) + yoff, FNT_LEFT, item->text);

    x = ((x + w - h) << 4) - 16;
    y <<= 3;
    y += 16;
    x1 = x + ((h - 2) << 4) - 16;
    y1 = y + ((h - 2) << 3) - 8;

    if (item->flags != 0) {
        int pts[10];
        int xm;
        int ym;
        int xm2;
        int ym2;

        ym = (y + y1) >> 1;
        xm = (x + x1) >> 1;
        ym2 = (ym + y1) >> 1;
        xm2 = (x + xm) >> 1;
        pts[0] = x;
        pts[1] = ym;
        pts[2] = xm2;
        pts[3] = ym2;
        pts[4] = xm2;
        pts[5] = y1;
        pts[6] = x1;
        pts[7] = y;
        NuRndrTriStrip2di(pts, NULL, 4, item->colours.fg[0], uimtls[0]);
    } else {
        int pts[10];
        int xm;
        int ym;
        int xm2;
        int ym2;

        ym = (y + y1) >> 1;
        xm = (x + x1) >> 1;
        ym2 = (ym + y1) >> 1;
        xm2 = (x + xm) >> 1;
        pts[0] = x;
        pts[1] = ym;
        pts[2] = xm2;
        pts[3] = ym2;
        pts[4] = x1;
        pts[5] = y;
        pts[6] = xm2;
        pts[7] = y1;
        pts[8] = x;
        pts[9] = ym;
        NuRndrLineStrip2di(pts, NULL, 5, item->colours.fg[0], uimtls[0]);
    }
    return h;
}

/* Allocates and initializes a text-picker menu item and resets the on-screen keyboard rows to uppercase. */
EdUIItem *eduiItemTextPickCreate(void *data, EdUIColours *colours, EdUITextPickCbFn *cb, char *text)
{
    EdUITextPick *tp;

    tp = NuMemAllocFn(sizeof(EdUITextPick), EDUI_FILE, 0x37a);
    if (tp != NULL) {
        memset(tp, 0, sizeof(EdUITextPick));
        tp->hdr.data = data;
        tp->hdr.type = 1;
        tp->hdr.colours = *colours;
        tp->hdr.align = FNT_CENTRE;
        tp->hdr.process = eduicbProcessTextPick;
        tp->hdr.render = eduicbRenderTextPick;
        tp->hdr.destroy = eduicbItemDestroy;
        tp->hdr.pad14 = 0;
        eduiItemSetText((EdUIItem *)tp, text);
        tp->max_len = 255;
        tp->cb = cb;
        textrow[0] = textcaps[0];
        textrow[1] = textcaps[1];
        textrow[2] = textcaps[2];
        textrow[3] = textcaps[3];
        return (EdUIItem *)tp;
    }
    return NULL;
}

/* Popup text-entry confirmation callback that copies the edited buffer back and closes the popup menu. */
void tpentOnEnter(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
    EdUITextPick *tp;
    EdUITextPick *src;

    tp = (EdUITextPick *)item;
    src = (EdUITextPick *)tp->hdr.data;
    NuStrCpy(src->buf, tp->buf);
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Creates and attaches the popup text-entry submenu for editing a text-picker item's string.
 * guess: the 16-byte colours initializer at 0x0047ab88 and empty string at 0x0047aba8 are not in the listing. */
void eduiAddTextPickEnt(EdUIMenu *menu, EdUIItem *item)
{
    static EdUIMenu *tpent;
    EdUIColours colours = { 0x80ffffff, 0x80ffff00, 0x80808080, 0x80404040 }; /* guess */
    EdUITextPick *src;
    EdUITextPick *tp;

    src = (EdUITextPick *)item;
    tpent = eduiMenuCreate(item->x + 10, item->y + 10, 180, 50, menu->font, NULL, "Enter Text");
    if (tpent != NULL) {
        tp = (EdUITextPick *)eduiMenuAddItem(tpent, eduiItemTextPickCreate(item, &colours, tpentOnEnter, ""));
        eduiMenuAttach(menu, tpent);
        tp->hdr.colours = item->colours;
        NuStrCpy(tp->buf, src->buf);
        tp->active = 1;
        tp->max_len = src->max_len;
        eduiMenuFitWidth(tpent, 8);
    }
}

/* Handles pad input for a text-picker item, either opening its popup editor or navigating the character grid. */
int eduicbProcessTextPick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad)
{
    EdUITextPick *tp;

    tp = (EdUITextPick *)item;
    if (tp->active) {
        static int up_rept;
        static int down_rept;
        static int left_rept;
        static int right_rept;
        int up;
        int down;
        int left;
        int right;

        up = down = left = right = 0;

        if (pad->paddata_db & SCE_PADLup) {
            up_rept = 20;
            up = 1;
        }
        if (pad->paddata & SCE_PADLup) {
            if (up_rept != 0) {
                up_rept--;
                if (up_rept == 0) {
                    up = 1;
                    up_rept = 10;
                }
            }
        }

        if (pad->paddata_db & SCE_PADLdown) {
            down_rept = 20;
            down = 1;
        }
        if (pad->paddata & SCE_PADLdown) {
            if (down_rept != 0) {
                down_rept--;
                if (down_rept == 0) {
                    down = 1;
                    down_rept = 10;
                }
            }
        }

        if (pad->paddata_db & SCE_PADLleft) {
            left_rept = 20;
            left = 1;
        }
        if (pad->paddata & SCE_PADLleft) {
            if (left_rept != 0) {
                left_rept--;
                if (left_rept == 0) {
                    left = 1;
                    left_rept = 10;
                }
            }
        }

        if (pad->paddata_db & SCE_PADLright) {
            right_rept = 20;
            right = 1;
        }
        if (pad->paddata & SCE_PADLright) {
            if (right_rept != 0) {
                right_rept--;
                if (right_rept == 0) {
                    right = 1;
                    right_rept = 10;
                }
            }
        }

        if (down) {
            tp->cur_y++;
            if (tp->cur_y >= 4) {
                tp->cur_y = 0;
            }
        }
        if (up) {
            tp->cur_y--;
            if (tp->cur_y < 0) {
                tp->cur_y = 3;
            }
        }
        if (left) {
            tp->cur_x--;
            if (tp->cur_x < 0) {
                tp->cur_x = NuStrLen(textrow[tp->cur_y]) - 1;
            }
        }
        if (right) {
            tp->cur_x++;
            if (tp->cur_x >= strlen(textrow[tp->cur_y])) {
                tp->cur_x = 0;
            }
        }

        if (pad->paddata_db & SCE_PADRdown) {
            char ch[2] = " "; /* guess: initial placeholder char at 0x0047abb0 */

            if (NuStrLen(tp->buf) < tp->max_len) {
                ch[0] = textrow[tp->cur_y][tp->cur_x];
                NuStrCat(tp->buf, ch);
            }
        }
        if (pad->paddata_db & SCE_PADRleft) {
            if (tp->buf[0] != '\0') {
                tp->buf[NuStrLen(tp->buf) - 1] = '\0';
            }
        }
        if (pad->paddata_db & SCE_PADRup) {
            if (tp->cb != NULL) {
                tp->cb(menu, item, pad->paddata);
            }
        }
        if (pad->paddata_db & SCE_PADRright) {
            if (textrow[1] == textcaps[1]) {
                textrow[0] = textlow[0];
                textrow[1] = textlow[1];
                textrow[2] = textlow[2];
                textrow[3] = textlow[3];
            } else {
                textrow[0] = textcaps[0];
                textrow[1] = textcaps[1];
                textrow[2] = textcaps[2];
                textrow[3] = textcaps[3];
            }
        }
        return 1;
    } else {
        if (pad->paddata_db & SCE_PADRdown) {
            eduiAddTextPickEnt(menu, item);
        }
        if (pad->paddata_db & SCE_PADRup) {
            if (tp->cb != NULL) {
                tp->cb(menu, item, pad->paddata);
            }
        }
        return 0;
    }
}

/* Renders a text-picker item as either an active 4x10 character grid with input buffer or a two-line label and value.
 * guess: the 2-byte char initializer at 0x0047abb8 is not in the listing. */
int eduicbRenderTextPick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    EdUITextPick *tp;
    int h;
    int yoff;
    char ch[2] = " "; /* guess */

    tp = (EdUITextPick *)item;
    h = EDUI_FONT_H;
    item->x = x;
    item->y = y;
    yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
    if (tp->active) {
        int row;
        int col;

        w = MAX(h * 10, w);
        item_width = w;
        NuRndrRect2di(x << 4, y << 3, w << 4, (h * 5) << 3, item->colours.bg[0], uimtls[ui_bgmtl]);
        for (row = 0; row < 4; row++) {
            for (col = 0; col < 10; col++) {
                if (row == tp->cur_y && col == tp->cur_x) {
                    NuFntSetPen(item->colours.fg[1]);
                } else {
                    NuFntSetPen(item->colours.fg[0]);
                }
                ch[0] = textrow[row][col];
                NuFntPrintEx((x + (h * col)) << 4, ((y + (h * row)) << 3) + yoff, FNT_LEFT, ch);
            }
        }
        NuFntSetPen(item->colours.fg[1]);
        NuFntPrintEx(x << 4, ((y + (h * row)) << 3) + yoff, FNT_LEFT, tp->buf);
        return h * 5;
    } else {
        NuRndrRect2di(x << 4, y << 3, w << 4, (h * 2) << 3, item->colours.bg[item->flags], uimtls[ui_bgmtl]);
        NuFntSetPen(item->colours.fg[item->flags]);
        NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, FNT_CENTRE, item->text);
        NuFntPrintEx(((x << 1) + w) << 3, ((y + h) << 3) + yoff, FNT_CENTRE, "\"%s\"", tp->buf);
        return h * 2;
    }
}

/* Gradient-picker config callback that inserts a new colour stop halfway after the current stop and closes the popup. */
void cbgpcfgAdd(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
    EdUIGradPick *gp;
    float pos;
    float h;
    float s;
    float v;

    gp = (EdUIGradPick *)item->data;
    if (gp->cur == NULL) {
        h = 0.0f;
        v = 1.0f;
        pos = 0.0f;
        s = 0.0f;
    } else {
        if (gp->cur->succ != NULL) {
            pos = (gp->cur->succ->pos + gp->cur->pos) * 0.5f;
        } else {
            pos = (gp->cur->pos + 1.0f) * 0.5f;
        }
        h = gp->cur->h;
        s = gp->cur->s;
        v = gp->cur->v;
    }
    gp->cur = eduiGradStageAdd(gp, pos, h, s, v);
    if (gp->cb_add != NULL) {
        gp->cb_add(menu, item, buttons);
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Gradient-picker config callback that notifies the delete hook, removes the current stop, and closes the popup. */
void cbgpcfgDel(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
    EdUIGradPick *gp;

    gp = (EdUIGradPick *)item->data;
    if (gp->cb_del != NULL) {
        gp->cb_del(menu, item, buttons);
    }
    if (gp->cur != NULL) {
        eduiGradStageDelete(gp, gp->cur);
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Gradient-picker config callback that copies the current stop's colour or grey value to the clipboard and closes the popup. */
void cbgpcfgCopy(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
    EdUIGradPick *gp;

    gp = (EdUIGradPick *)item->data;
    if (gp->cur != NULL) {
        if (item->type == 7) {
            cliph = gp->cur->h;
            clips = gp->cur->s;
            clipv = gp->cur->v;
        }
        if (item->type == 8) {
            clipg = gp->cur->v;
        }
        if (gp->cb_copy != NULL) {
            gp->cb_copy(menu, item, buttons);
        }
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Gradient-picker config callback that pastes the clipboard colour or grey value into the current stop and closes the popup. */
void cbgpcfgPaste(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
    EdUIGradPick *gp;

    gp = (EdUIGradPick *)item->data;
    if (gp->cur != NULL) {
        if (item->type == 7) {
            eduiGradStageSetHSV(gp->cur, cliph, clips, clipv);
        }
        if (item->type == 8) {
            eduiGradStageSetHSV(gp->cur, 0.0f, 0.0f, clipg);
        }
        if (gp->cb_paste != NULL) {
            gp->cb_paste(menu, item, buttons);
        }
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Gradient-picker config callback that applies a picked colour/grey value to the current stop, invokes the edit hook, and closes the popup. */
void cbgpcfgCPPress(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
    EdUIGradPick *gp;

    gp = (EdUIGradPick *)item->data;
    if (gp->cur != NULL) {
        if (item->type == 10 || item->type == 11) {
            EdUIColourPick *cp;

            cp = (EdUIColourPick *)item;
            eduiGradStageSetHSV(gp->cur, cp->h, cp->s, cp->v);
        }
        if (gp->cb_edit != NULL) {
            gp->cb_edit(menu, item, buttons);
        }
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Cancel callback for the gradient-picker configuration popup that destroys the menu. */
void eduicbPickCFGCancel(EdUIMenu *menu)
{
    eduiMenuDestroy(menu);
}

/* Creates and attaches the gradient-picker configuration popup menu with edit/colour, add, delete, copy, and paste actions.
 * guess: the 16-byte colours initializer at 0x0047ab88 is not in the listing. */
void eduiAddGradPickCFG(EdUIMenu *menu, EdUIItem *item)
{
    static EdUIMenu *gpcfg;
    EdUIColours colours = { 0x80ffffff, 0x80ffff00, 0x80808080, 0x80404040 }; /* guess */
    EdUIGradPick *gp;
    EdUIItem *newitem;

    gp = (EdUIGradPick *)item;
    gpcfg = eduiMenuCreate(item->x + 10, item->y + 10, 180, 250, menu->font, eduicbPickCFGCancel, "GradPick Adjust");
    if (gpcfg != NULL) {
        switch (item->type) {
        case 7:
        default:
            newitem = eduiItemColourPickCreate(item, &colours, cbgpcfgCPPress, "Colourpick");
            if (gp->cur != NULL) {
                eduiItemColourPickSetHSV(newitem, gp->cur->h, gp->cur->s, gp->cur->v);
            }
            break;
        case 8:
            newitem = eduiItemGreyPickCreate(item, &colours, cbgpcfgCPPress, "Colourpick");
            if (gp->cur != NULL) {
                eduiItemColourPickSetHSV(newitem, gp->cur->h, gp->cur->s, gp->cur->v);
            }
            break;
        case 9:
            newitem = eduiItemSelCreate(item, &colours, 0, 0, cbgpcfgCPPress, "Edit");
            break;
        }
        eduiMenuAddItem(gpcfg, newitem);
        eduiMenuAddItem(gpcfg, eduiItemSelCreate(item, &colours, 0, 0, cbgpcfgAdd, "Add"));
        eduiMenuAddItem(gpcfg, eduiItemSelCreate(item, &colours, 0, 0, cbgpcfgDel, "Del"));
        newitem = eduiMenuAddItem(gpcfg, eduiItemSelCreate(item, &colours, 0, 0, cbgpcfgCopy, "Copy"));
        newitem->type = item->type;
        newitem = eduiMenuAddItem(gpcfg, eduiItemSelWithClipColourCreate(item, &colours, 0, 0, cbgpcfgPaste, "Paste"));
        newitem->type = item->type;
        eduiMenuAttach(menu, gpcfg);
    }
}

/* Sets a gradient stop's HSV components and packed 32-bit colour from RGB inputs. */
void eduiGradStageSetRGB(EdUIGradStage *stage, float r, float g, float b)
{
    float h;
    float s;
    float v;

    RGBtoHSV(r, g, b, &h, &s, &v);
    stage->col = 0x80000000 | ((int)b << 16) | ((int)g << 8) | (int)r;
    stage->h = h;
    stage->s = s;
    stage->v = v;
}

/* Sets a gradient stop's HSV components and converts them to a packed 32-bit ABGR colour. */
void eduiGradStageSetHSV(EdUIGradStage *stage, float h, float s, float v)
{
    float r;
    float g;
    float b;

    HSVtoRGB(h, s, v, &r, &g, &b);
    r *= 255.0f;
    g *= 255.0f;
    b *= 255.0f;
    stage->col = 0x80000000 | ((int)b << 16) | ((int)g << 8) | (int)r;
    stage->h = h;
    stage->s = s;
    stage->v = v;
}

/* Allocates a new gradient stop with the given HSV colour, inserts it sorted by pos, and selects it. */
EdUIGradStage *eduiGradStageAdd(EdUIGradPick *gp, float pos, float h, float s, float v)
{
    EdUIGradStage *stage;
    EdUIGradStage *next;
    EdUIGradStage *prev;

    stage = NuMemAllocFn(sizeof(EdUIGradStage), EDUI_FILE, 0x567);
    if (stage != NULL) {
        memset(stage, 0, sizeof(EdUIGradStage));
        prev = NULL;
        next = gp->stages;
        while (next != NULL) {
            if (next->pos > pos) {
                break;
            }
            prev = next;
            next = next->succ;
        }
        if (prev != NULL) {
            prev->succ = stage;
        } else {
            gp->stages = stage;
        }
        if (next != NULL) {
            next->prev = stage;
        }
        stage->pos = pos;
        stage->prev = prev;
        stage->succ = next;
        eduiGradStageSetHSV(stage, h, s, v);
        gp->cur = stage;
    }
    return stage;
}

/* Converts an RGB colour to HSV and inserts a new colour stop into a gradient picker at pos. */
EdUIGradStage *eduiGradStageAddRGB(EdUIGradPick *gp, float pos, float r, float g, float b)
{
    float h;
    float s;
    float v;

    RGBtoHSV(r, g, b, &h, &s, &v);
    return eduiGradStageAdd(gp, pos, h, s, v);
}

/* Unlinks a colour stop from a gradient picker, updates the selected stop, and frees the stop. */
void eduiGradStageDelete(EdUIGradPick *gp, EdUIGradStage *stage)
{
    if (stage->prev != NULL) {
        stage->prev->succ = stage->succ;
    } else {
        gp->stages = stage->succ;
    }
    if (stage->succ != NULL) {
        stage->succ->prev = stage->prev;
    }
    if (stage->succ != NULL) {
        gp->cur = stage->succ;
    } else {
        gp->cur = stage->prev;
    }
    NuMemFreeFn(stage, EDUI_FILE, 0x5a1);
}

/* Copies up to max gradient stops (including RGB and packed colour) into entries and returns the total stop count. */
int eduiGradPickRead(EdUIGradPick *gp, EdUIGradEntry *entries, int max)
{
    EdUIGradStage *stage;
    int count;

    stage = gp->stages;
    count = 0;
    while (stage != NULL) {
        if (count < max) {
            float r;
            float g;
            float b;

            entries[count].pos = stage->pos;
            entries[count].h = stage->h;
            entries[count].s = stage->s;
            entries[count].v = stage->v;
            HSVtoRGB(stage->h, stage->s, stage->v, &r, &g, &b);
            entries[count].r = r;
            entries[count].g = g;
            entries[count].b = b;
            entries[count].col = 0x80000000 + ((int)(b * 255.0f) << 16) + ((int)(g * 255.0f) << 8) + (int)(r * 255.0f);
            entries[count].data = stage->data;
        }
        stage = stage->succ;
        count++;
    }
    return count;
}

/* Deletes all colour stops of a gradient-picker item and frees the item structure. */
void eduicbItemGradPickDestroy(EdUIMenu *menu, EdUIItem *item)
{
    EdUIGradPick *gp;

    gp = (EdUIGradPick *)item;
    while (gp->stages != NULL) {
        eduiGradStageDelete(gp, gp->stages);
    }
    NuMemFreeFn(gp, EDUI_FILE, 0x5d3);
}

/* Handles pad input for a gradient-picker item: opens its config popup, selects stops, or slides the selected stop's position. */
int eduicbProcessGradPick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad)
{
    EdUIGradPick *gp;
    EdUIGradStage *stage;
    unsigned int buttons;
    float min;
    float max;
    float pos;

    gp = (EdUIGradPick *)item;
    if (gp->cb != NULL) {
        gp->cb(menu, item, pad->paddata);
    }
    buttons = pad->paddata_db;
    if (buttons & SCE_PADRdown) {
        eduiAddGradPickCFG(menu, item);
        return 0;
    }
    if (gp->cur == NULL) {
        gp->cur = gp->stages;
        if (gp->cur == NULL) {
            return 0;
        }
    }
    if (buttons & SCE_PADLleft) {
        if (gp->cur->prev != NULL) {
            gp->cur = gp->cur->prev;
        }
        return 1;
    }
    if (buttons & SCE_PADLright) {
        if (gp->cur->succ != NULL) {
            gp->cur = gp->cur->succ;
        }
        return 1;
    }
    if (pad->paddata & (SCE_PADLleft | SCE_PADLright)) {
        return 1;
    }

    stage = gp->cur;
    min = 0.0f;
    max = 1.0f;
    if (stage->prev != NULL) {
        min = stage->prev->pos;
    }
    if (stage->succ != NULL) {
        max = stage->succ->pos;
    }
    if (pad->l2_alg != 0) {
        pos = stage->pos - ((float)pad->l2_alg / 15360.0f);
        if (pos < min) {
            pos = min;
        }
        stage->pos = pos;
        gp->pos_timer = 60;
    } else if (pad->r2_alg != 0) {
        pos = stage->pos + ((float)pad->r2_alg / 15360.0f);
        if (pos > max) {
            pos = max;
        }
        stage->pos = pos;
        gp->pos_timer = 60;
    }
    return 0;
}

/* Renders a gradient-picker item with its label or active stop position, colour gradient bar, and stop markers. */
int eduicbRenderGradPick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    NUCOLOUR32 cols[4];
    EdUIGradPick *gp;
    EdUIGradStage *stage;
    int h;
    int yoff;

    gp = (EdUIGradPick *)item;
    h = (NuFntHeight + (NuFntHeight >> 2)) >> 2;
    item->x = x;
    item->y = y;
    yoff = (((h << 2) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 3, item->colours.bg[item->flags], uimtls[ui_bgmtl]);
    NuFntSetPen(item->colours.fg[item->flags]);
    if (gp->pos_timer != 0 && gp->cur != NULL) {
        NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, FNT_CENTRE, "%1.03f", gp->cur->pos);
        gp->pos_timer--;
    } else {
        NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, FNT_CENTRE, item->text);
    }

    stage = gp->stages;
    if (stage != NULL) {
        float pos0;
        NUCOLOUR32 col0;

        pos0 = stage->pos;
        col0 = stage->col;
        stage = stage->succ;
        while (stage != NULL) {
            float pos1;
            NUCOLOUR32 col1;
            int x0;
            int x1;

            pos1 = stage->pos;
            col1 = stage->col;
            x0 = (int)((float)(w << 4) * pos0);
            x1 = (int)((float)(w << 4) * pos1);
            cols[0] = cols[2] = col0;
            cols[1] = cols[3] = col1;
            NuRndrGradRect2di((x << 4) + x0, (y + (h >> 1)) << 3, x1 - x0, (h >> 1) << 3, cols, uimtls[ui_bgmtl]);
            pos0 = stage->pos;
            col0 = stage->col;
            stage = stage->succ;
        }
    }

    for (stage = gp->stages; stage != NULL; stage = stage->succ) {
        int mx;
        int my;
        int mh;

        mx = ((int)(stage->pos * (float)w) + x - 2) << 4;
        my = (y + (h >> 1) - 2) << 3;
        mh = ((h >> 1) + 2) << 3;
        NuRndrRect2di(mx, my, 5 << 4, mh, stage->col, uimtls[0]);
        if (stage == gp->cur) {
            NuRndrLineRect2di(mx, my, 5 << 4, mh, 0x80ffffff, uimtls[0]);
        } else {
            NuRndrLineRect2di(mx, my, 5 << 4, mh, 0x80000000, uimtls[0]);
        }
    }
    return h;
}

/* Handles pad input for a colour-picker item: moves the hue/value cursor with the left stick, adjusts saturation with L2/R2, updates RGB, and invokes the callback on Cross. */
int eduicbProcessColourPick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad)
{
    EdUIColourPick *cp;
    int dx;
    int dy;

    cp = (EdUIColourPick *)item;
    dx = (int)pad->l_alg_x - 128;
    if (dx > 0) {
        if (dx < 32) {
            dx = 0;
        } else {
            dx = ((dx - 32) * 255) / (255 - 32);
        }
    } else {
        if (dx > -32) {
            dx = 0;
        } else {
            dx = ((dx + 32) * 255) / (255 - 32);
        }
    }

    dy = (int)pad->l_alg_y - 128;
    if (dy > 0) {
        if (dy < 32) {
            dy = 0;
        } else {
            dy = ((dy - 32) * 255) / (255 - 32);
        }
    } else {
        if (dy > -32) {
            dy = 0;
        } else {
            dy = ((dy + 32) * 255) / (255 - 32);
        }
    }

    cp->cur_x += (float)dx * (1.0f / 8192.0f);
    cp->cur_y += (float)dy * (1.0f / 8192.0f);
    cp->cur_x = EDUI_FMIN(1.0f, EDUI_FMAX(0.0f, cp->cur_x));
    cp->cur_y = EDUI_FMIN(1.0f, EDUI_FMAX(0.0f, cp->cur_y));

    if (pad->l2_alg != 0) {
        float s;

        s = cp->s - ((float)pad->l2_alg / 4192.0f);
        if (s < 0.0f) {
            s = 0.0f;
        }
        cp->s = s;
        return 1;
    } else if (pad->r2_alg != 0) {
        float s;

        s = cp->s + ((float)pad->r2_alg / 4192.0f);
        if (s > 1.0f) {
            s = 1.0f;
        }
        cp->s = s;
        return 1;
    }

    cp->h = cp->cur_x * 360.0f;
    cp->v = cp->cur_y;
    HSVtoRGB(cp->h, cp->s, cp->v, &cp->r, &cp->g, &cp->b);
    if (pad->paddata_db & SCE_PADRdown) {
        if (cp->cb != NULL) {
            cp->cb(menu, item, pad->paddata_db);
        }
    }
    return 0;
}

/* Draws a horizontal [f0, f1] slice of a gradient rectangle, optionally subdivided vertically into steps strips.
 * guess: helper name and exact signature are ours, inferred from inlined calls in eduicbRenderColourPick. */
static inline void eduiDrawGradBox(int x, int y, int w, int h, float f0, float f1,
                                   NUCOLOUR32 c0, NUCOLOUR32 c1, NUCOLOUR32 c2, NUCOLOUR32 c3,
                                   int steps)
{
    RGBA cols[4];
    RGBA stripcols[4];
    int x0;
    int x1;

    x <<= 4;
    y <<= 3;
    w <<= 4;
    h <<= 3;
    cols[0].all = c0;
    cols[1].all = c1;
    cols[2].all = c2;
    cols[3].all = c3;
    x0 = (int)((float)w * f0);
    x1 = (int)((float)w * f1);
    x += x0;
    w = x1 - x0;
    if (steps <= 1) {
        NuRndrGradRect2di(x, y, w, h, (NUCOLOUR32 *)cols, uimtls[ui_bgmtl]);
    } else {
        int i;

        stripcols[0].all = cols[0].all;
        stripcols[1].all = cols[1].all;
        for (i = 0; i < steps; i++) {
            int sy;
            int sh;

            sy = y + (i * h) / steps;
            sh = h / steps;
            stripcols[2].comp.r = cols[0].comp.r + (i * (cols[2].comp.r - cols[0].comp.r)) / steps;
            stripcols[2].comp.g = cols[0].comp.g + (i * (cols[2].comp.g - cols[0].comp.g)) / steps;
            stripcols[2].comp.b = cols[0].comp.b + (i * (cols[2].comp.b - cols[0].comp.b)) / steps;
            stripcols[2].comp.a = cols[0].comp.a + (i * (cols[2].comp.a - cols[0].comp.a)) / steps;
            stripcols[3].comp.r = cols[1].comp.r + (i * (cols[3].comp.r - cols[1].comp.r)) / steps;
            stripcols[3].comp.g = cols[1].comp.g + (i * (cols[3].comp.g - cols[1].comp.g)) / steps;
            stripcols[3].comp.b = cols[1].comp.b + (i * (cols[3].comp.b - cols[1].comp.b)) / steps;
            stripcols[3].comp.a = cols[1].comp.a + (i * (cols[3].comp.a - cols[1].comp.a)) / steps;
            NuRndrGradRect2di(x, sy, w, sh, (NUCOLOUR32 *)stripcols, uimtls[ui_bgmtl]);
            stripcols[0].all = stripcols[2].all;
            stripcols[1].all = stripcols[3].all;
        }
    }
}

/* Renders a colour-picker item: a 6-band HSV hue/value gradient with crosshair, a saturation bar with cursor, and a colour preview swatch. */
int eduicbRenderColourPick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    EdUIColourPick *cp;
    float r;
    float g;
    float b;
    int main_h;
    int bar_h;
    int bar_y;
    NUCOLOUR32 col0;
    NUCOLOUR32 col1;
    NUCOLOUR32 col;

    cp = (EdUIColourPick *)item;
    item->x = x;
    item->y = y;
    main_h = (w * 3) / 4;

    eduiDrawGradBox(x, y, w, main_h, 0.0f / 6.0f, 1.0f / 6.0f, 0x80000000, 0x80000000, 0x800000ff, 0x8000ffff, 8);
    eduiDrawGradBox(x, y, w, main_h, 1.0f / 6.0f, 2.0f / 6.0f, 0x80000000, 0x80000000, 0x8000ffff, 0x8000ff00, 8);
    eduiDrawGradBox(x, y, w, main_h, 2.0f / 6.0f, 3.0f / 6.0f, 0x80000000, 0x80000000, 0x8000ff00, 0x80ffff00, 8);
    eduiDrawGradBox(x, y, w, main_h, 3.0f / 6.0f, 4.0f / 6.0f, 0x80000000, 0x80000000, 0x80ffff00, 0x80ff0000, 8);
    eduiDrawGradBox(x, y, w, main_h, 4.0f / 6.0f, 5.0f / 6.0f, 0x80000000, 0x80000000, 0x80ff0000, 0x80ff00ff, 8);
    eduiDrawGradBox(x, y, w, main_h, 5.0f / 6.0f, 6.0f / 6.0f, 0x80000000, 0x80000000, 0x80ff00ff, 0x800000ff, 8);

    NuRndrLine2di(x << 4, (int)(y + (int)(float)main_h * cp->cur_y) << 3,
                  (x + w - 1) << 4, (int)(y + (float)main_h * cp->cur_y) << 3,
                  0x80ffffff, uimtls[0]);
    NuRndrLine2di((int)(x + (float)w * cp->cur_x) << 4, y << 3,
                  (int)(x + (float)w * cp->cur_x) << 4, (y + main_h - 1) << 3,
                  0x80ffffff, uimtls[0]);

    bar_y = y + main_h;
    bar_h = w / 8;
    HSVtoRGB(cp->h, 1.0f, cp->v, &r, &g, &b);
    col1 = 0x80000000 + ((int)(b * 255.0f) << 16) + ((int)(g * 255.0f) << 8) + (int)(r * 255.0f);
    HSVtoRGB(cp->h, 0.0f, cp->v, &r, &g, &b);
    col0 = 0x80000000 + ((int)(b * 255.0f) << 16) + ((int)(g * 255.0f) << 8) + (int)(r * 255.0f);
    eduiDrawGradBox(x, bar_y, w, bar_h, 0.0f, 1.0f, col0, col1, col0, col1, 1);

    NuRndrLine2di((int)((x + 1) + (float)(w - 2) * cp->s) << 4, bar_y << 3,
                  (int)((x + 1) + (float)(w - 2) * cp->s) << 4, (bar_y + (bar_h >> 1) - 1) << 3,
                  0x80ffffff, uimtls[0]);
    NuRndrLine2di((int)(x + (float)(w - 2) * cp->s) << 4, bar_y << 3,
                  (int)(x + (float)(w - 2) * cp->s) << 4, (bar_y + (bar_h >> 1) - 1) << 3,
                  0x80ffffff, uimtls[0]);
    NuRndrLine2di((int)((x - 1) + (float)(w - 2) * cp->s) << 4, bar_y << 3,
                  (int)((x - 1) + (float)(w - 2) * cp->s) << 4, (bar_y + (bar_h >> 1) - 1) << 3,
                  0x80ffffff, uimtls[0]);
    NuRndrLine2di((int)((x + 1) + (float)(w - 2) * cp->s) << 4, (bar_y + (bar_h >> 1)) << 3,
                  (int)((x + 1) + (float)(w - 2) * cp->s) << 4, (bar_y + bar_h - 1) << 3,
                  0x80000000, uimtls[0]);
    NuRndrLine2di((int)(x + (float)(w - 2) * cp->s) << 4, (bar_y + (bar_h >> 1)) << 3,
                  (int)(x + (float)(w - 2) * cp->s) << 4, (bar_y + bar_h - 1) << 3,
                  0x80000000, uimtls[0]);
    NuRndrLine2di((int)((x - 1) + (float)(w - 2) * cp->s) << 4, (bar_y + (bar_h >> 1)) << 3,
                  (int)((x - 1) + (float)(w - 2) * cp->s) << 4, (bar_y + bar_h - 1) << 3,
                  0x80000000, uimtls[0]);

    HSVtoRGB(cp->h, cp->s, cp->v, &r, &g, &b);
    col = 0x80000000 + ((int)(b * 255.0f) << 16) + ((int)(g * 255.0f) << 8) + (int)(r * 255.0f);
    eduiDrawGradBox(x, bar_y + bar_h, w, bar_h, 0.0f, 1.0f, col, col, col, col, 1);

    return w;
}

/* Draws a horizontal [f0, f1] slice of a single-step gradient rectangle.
 * guess: helper name and signature are ours, inferred from the inlined call in eduicbRenderGreyPick. */
static inline void eduiDrawGradSlice(int x, int y, int w, int h, float f0, float f1,
                                     NUCOLOUR32 c0, NUCOLOUR32 c1, NUCOLOUR32 c2, NUCOLOUR32 c3)
{
    NUCOLOUR32 cols[4];
    int x0;
    int x1;

    x <<= 4;
    y <<= 3;
    w <<= 4;
    h <<= 3;
    x0 = (int)((float)w * f0);
    x1 = (int)((float)w * f1);
    x += x0;
    w = x1 - x0;
    cols[0] = c0;
    cols[1] = c1;
    cols[2] = c2;
    cols[3] = c3;
    NuRndrGradRect2di(x, y, w, h, cols, uimtls[ui_bgmtl]);
}

/* Renders a grey-picker item as a black-to-white gradient bar with a vertical value cursor. */
int eduicbRenderGreyPick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    EdUIColourPick *cp;
    int h;

    cp = (EdUIColourPick *)item;
    item->x = x;
    item->y = y;
    h = w / 4;
    eduiDrawGradSlice(x, y, w, h, 0.0f, 1.0f, 0x80000000, 0x80ffffff, 0x80000000, 0x80ffffff);

    NuRndrLine2di((int)((x + 1) + (float)(w - 2) * cp->v) << 4, y << 3,
                  (int)((x + 1) + (float)(w - 2) * cp->v) << 4, (y + (h >> 1) - 1) << 3,
                  0x80ffffff, uimtls[0]);
    NuRndrLine2di((int)(x + (float)(w - 2) * cp->v) << 4, y << 3,
                  (int)(x + (float)(w - 2) * cp->v) << 4, (y + (h >> 1) - 1) << 3,
                  0x80ffffff, uimtls[0]);
    NuRndrLine2di((int)((x - 1) + (float)(w - 2) * cp->v) << 4, y << 3,
                  (int)((x - 1) + (float)(w - 2) * cp->v) << 4, (y + (h >> 1) - 1) << 3,
                  0x80ffffff, uimtls[0]);
    NuRndrLine2di((int)((x + 1) + (float)(w - 2) * cp->v) << 4, (y + (h >> 1)) << 3,
                  (int)((x + 1) + (float)(w - 2) * cp->v) << 4, (y + h - 1) << 3,
                  0x80000000, uimtls[0]);
    NuRndrLine2di((int)(x + (float)(w - 2) * cp->v) << 4, (y + (h >> 1)) << 3,
                  (int)(x + (float)(w - 2) * cp->v) << 4, (y + h - 1) << 3,
                  0x80000000, uimtls[0]);
    NuRndrLine2di((int)((x - 1) + (float)(w - 2) * cp->v) << 4, (y + (h >> 1)) << 3,
                  (int)((x - 1) + (float)(w - 2) * cp->v) << 4, (y + h - 1) << 3,
                  0x80000000, uimtls[0]);

    return h;
}

/* Handles pad input for a texture UV picker: moves the active UV point with the left stick, zooms with L2/R2, snaps to 1/256 texels on Select, switches corner on Square, and invokes the callback on Cross. */
int eduicbProcessTexturePick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad)
{
    EdUITexturePick *tp;
    int dx;
    int dy;

    tp = (EdUITexturePick *)item;
    dx = (int)pad->l_alg_x - 128;
    if (dx > 0) {
        if (dx < 32) {
            dx = 0;
        } else {
            dx = ((dx - 32) * 255) / (255 - 32);
        }
    } else {
        if (dx > -32) {
            dx = 0;
        } else {
            dx = ((dx + 32) * 255) / (255 - 32);
        }
    }

    dy = (int)pad->l_alg_y - 128;
    if (dy > 0) {
        if (dy < 32) {
            dy = 0;
        } else {
            dy = ((dy - 32) * 255) / (255 - 32);
        }
    } else {
        if (dy > -32) {
            dy = 0;
        } else {
            dy = ((dy + 32) * 255) / (255 - 32);
        }
    }

    tp->u[tp->cur] += (float)dx / (tp->zoom * 8192.0f);
    tp->v[tp->cur] += (float)dy / (tp->zoom * 8192.0f);
    tp->u[tp->cur] = EDUI_FMIN(1.0f, EDUI_FMAX(0.0f, tp->u[tp->cur]));
    tp->v[tp->cur] = EDUI_FMIN(1.0f, EDUI_FMAX(0.0f, tp->v[tp->cur]));

    if (pad->l2_alg != 0) {
        float zoom;

        zoom = tp->zoom - ((float)pad->l2_alg / 4192.0f);
        if (zoom < 1.0f) {
            zoom = 1.0f;
        }
        tp->zoom = zoom;
        return 1;
    } else if (pad->r2_alg != 0) {
        float zoom;

        zoom = tp->zoom + ((float)pad->r2_alg / 4192.0f);
        if (zoom > 16.0f) {
            zoom = 16.0f;
        }
        tp->zoom = zoom;
        return 1;
    }

    if (pad->paddata_db & SCE_PADselect) {
        tp->u[tp->cur] = (float)(int)(tp->u[tp->cur] * 256.0f + 0.5) / 256.0f;
        tp->v[tp->cur] = (float)(int)(tp->v[tp->cur] * 256.0f + 0.5) / 256.0f;
    }
    if (pad->paddata_db & SCE_PADRleft) {
        tp->cur = (tp->cur == 1) ? 0 : 1;
    }
    if (pad->paddata_db & SCE_PADRdown) {
        if (tp->cb != NULL) {
            tp->cb(menu, item, pad->paddata_db);
        }
    }
    return 0;
}

/* Renders a texture UV picker: zoomed texture square, crosshairs for both UV points, and a bottom coordinate readout bar. */
int eduicbRenderTexturePick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    EdUITexturePick *tp;
    NUCOLOUR32 linecols[2];
    float px[2];
    float py[2];
    float u0;
    float v0;
    float uw;
    float vh;
    int i;
    int h;
    int th;
    int yoff;

    tp = (EdUITexturePick *)item;
    item->x = x;
    item->y = y;

    u0 = tp->u[tp->cur] - (0.5 / tp->zoom);
    v0 = tp->v[tp->cur] - (0.5 / tp->zoom);
    uw = 1.0 / tp->zoom;
    vh = 1.0 / tp->zoom;
    u0 = EDUI_FMIN(1.0f - uw, EDUI_FMAX(0.0f, u0));
    v0 = EDUI_FMIN(1.0f - vh, EDUI_FMAX(0.0f, v0));

    h = w;
    for (i = 0; i < 2; i++) {
        px[i] = (tp->u[i] - u0) / uw;
        px[i] = EDUI_FMIN(1.0f, EDUI_FMAX(0.0f, px[i]));
        py[i] = (tp->v[i] - v0) / vh;
        py[i] = EDUI_FMIN(1.0f, EDUI_FMAX(0.0f, py[i]));
    }

    linecols[0] = linecols[1] = 0x807f7f7f;
    linecols[tp->cur] = 0x80ffffff;

    NuRndrRectUV2di(x << 4, y << 3, w << 4, h << 3, u0, v0, u0 + uw, v0 + vh, 0x80808080, tp->mtl);
    for (i = 0; i < 2; i++) {
        NuRndrLine2di(x << 4, (int)(y + (int)(float)h * py[i]) << 3,
                      (x + w - 1) << 4, (int)(y + (float)h * py[i]) << 3,
                      linecols[i], uimtls[0]);
        NuRndrLine2di((int)(x + (float)w * px[i]) << 4, y << 3,
                      (int)(x + (float)w * px[i]) << 4, (y + h - 1) << 3,
                      linecols[i], uimtls[0]);
    }

    th = EDUI_FONT_H;
    yoff = (((th << 3) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, (y + h) << 3, w << 4, th << 3, item->colours.bg[item->flags], uimtls[ui_bgmtl]);
    NuFntSetPen(item->colours.fg[item->flags]);
    NuFntPrintEx(((x << 1) + w) << 3, ((y + h) << 3) + yoff, FNT_CENTRE, "%1.03f,%1.03f",
                 tp->u[tp->cur] * 256.0f, tp->v[tp->cur] * 256.0f);
    return th + h;
}

/* Sets a slider item's display format string, reallocating its buffer if needed. */
void eduiItemSliderSetFmt(EdUIItem *item, char *fmt)
{
    EdUISlider *sl;

    sl = (EdUISlider *)item;
    if (sl->fmt != NULL) {
        if (NuStrLen(sl->fmt) < NuStrLen(fmt)) {
            NuMemFreeFn(sl->fmt, EDUI_FILE, 0x891);
            sl->fmt = NuMemAllocFn(NuStrLen(fmt) + 1, EDUI_FILE, 0x892);
        }
    } else {
        sl->fmt = NuMemAllocFn(NuStrLen(fmt) + 1, EDUI_FILE, 0x896);
    }
    NuStrCpy(sl->fmt, fmt);
}

/* Handles pad input for a slider item: resets to zero on L1+R1, steps by step on L1/R1 with key repeat, or smoothly adjusts with L2/R2 (and fine accelerating control when holding Circle).
 * guess: initial values of dynascale/rep_timer and the double acceleration factor at 0x0047acd0/0x0047acd8 are not fully shown in the listing. */
int eduicbProcessSlider(EdUIMenu *menu, EdUIItem *item, NUPAD *pad)
{
    static float dynascale = (1.0f / 61440.0f) / 100.0f; /* guess */
    static int rep_timer = 30; /* guess */
    EdUISlider *sl;
    float scale;

    sl = (EdUISlider *)item;
    scale = 1.0f / 61440.0f;
    if ((pad->paddata & SCE_PADL1) && (pad->paddata & SCE_PADR1)) {
        if (sl->min <= 0.0 && (sl->min + sl->range) >= 0.0) {
            sl->val = 0.0f;
            sl->pos = (sl->val - sl->min) / sl->range;
            sl->val_timer = 60;
            if (sl->cb != NULL) {
                sl->cb(menu, item, pad->paddata);
            }
        }
        rep_timer = 30;
        return 0;
    } else if (pad->paddata & SCE_PADL1) {
        rep_timer = MAX(rep_timer - 1, 0);
        if (rep_timer == 0 || (pad->paddata_db & SCE_PADL1)) {
            sl->val = EDUI_FMAX(sl->min, sl->val - sl->step);
            if (sl->val > 0.0f) {
                sl->val += sl->step * 0.5;
            } else {
                sl->val -= sl->step * 0.5;
            }
            sl->val = sl->step * (float)(int)(sl->val / sl->step);
            sl->pos = (sl->val - sl->min) / sl->range;
            sl->val_timer = 60;
            if (sl->cb != NULL) {
                sl->cb(menu, item, pad->paddata);
            }
        }
        return 0;
    } else if (pad->paddata & SCE_PADR1) {
        rep_timer = MAX(rep_timer - 1, 0);
        if (rep_timer == 0 || (pad->paddata_db & SCE_PADR1)) {
            sl->val = EDUI_FMIN(sl->min + sl->range, sl->val + sl->step);
            if (sl->val > 0.0f) {
                sl->val += sl->step * 0.5;
            } else {
                sl->val -= sl->step * 0.5;
            }
            sl->val = sl->step * (float)(int)(sl->val / sl->step);
            sl->pos = (sl->val - sl->min) / sl->range;
            sl->val_timer = 60;
            if (sl->cb != NULL) {
                sl->cb(menu, item, pad->paddata);
            }
        }
        return 0;
    }

    rep_timer = 30;
    if (pad->l2_alg != 0) {
        if (pad->r_algpad_r != 0) {
            float pos;

            dynascale *= 1.05; /* guess */
            pos = sl->pos - ((float)pad->l2_alg * dynascale);
            if (pos < 0.0f) {
                pos = 0.0f;
            }
            sl->pos = pos;
        } else {
            float pos;

            dynascale = (1.0f / 61440.0f) / 100.0f;
            pos = sl->pos - ((float)pad->l2_alg * scale);
            if (pos < 0.0f) {
                pos = 0.0f;
            }
            sl->pos = pos;
        }
        sl->val = sl->min + (sl->pos * sl->range);
        sl->val_timer = 60;
        if (sl->cb != NULL) {
            sl->cb(menu, item, pad->paddata);
        }
        return 0;
    } else if (pad->r2_alg != 0) {
        if (pad->r_algpad_r != 0) {
            float pos;

            dynascale *= 1.05; /* guess */
            pos = sl->pos + ((float)pad->r2_alg * dynascale);
            if (pos > 1.0f) {
                pos = 1.0f;
            }
            sl->pos = pos;
        } else {
            float pos;

            dynascale = (1.0f / 61440.0f) / 100.0f;
            pos = sl->pos + ((float)pad->r2_alg * scale);
            if (pos > 1.0f) {
                pos = 1.0f;
            }
            sl->pos = pos;
        }
        sl->val = sl->min + (sl->pos * sl->range);
        sl->val_timer = 60;
        if (sl->cb != NULL) {
            sl->cb(menu, item, pad->paddata);
        }
        return 0;
    }

    dynascale = (1.0f / 61440.0f) / 100.0f;
    return 0;
}

/* Renders a floating-point slider item with its label or timed value readout and a 3-pixel vertical position cursor. */
int eduicbRenderSlider(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    char buf[512];
    EdUISlider *sl;
    int h;
    int yoff;

    sl = (EdUISlider *)item;
    h = EDUI_FONT_H;
    item->x = x;
    item->y = y;
    yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, y << 3, w << 4, (h * 2) << 3, item->colours.bg[item->flags], uimtls[ui_bgmtl]);
    NuFntSetPen(item->colours.fg[item->flags]);
    if (sl->val_timer != 0) {
        NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, FNT_CENTRE, sl->fmt, sl->val);
        sl->val_timer--;
    } else {
        NuStrCpy(buf, item->text);
        NuStrCat(buf, sl->fmt);
        NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, FNT_CENTRE, buf, sl->val);
    }
    y += h;
    if (sl->pos >= 0.0 && sl->pos <= 1.0) {
        NuRndrLine2di((int)((x + 1) + (float)(w - 2) * sl->pos) << 4, y << 3,
                      (int)((x + 1) + (float)(w - 2) * sl->pos) << 4, (y + h - 1) << 3,
                      item->colours.fg[item->flags], uimtls[0]);
        NuRndrLine2di((int)(x + (float)(w - 2) * sl->pos) << 4, y << 3,
                      (int)(x + (float)(w - 2) * sl->pos) << 4, (y + h - 1) << 3,
                      item->colours.fg[item->flags], uimtls[0]);
        NuRndrLine2di((int)((x - 1) + (float)(w - 2) * sl->pos) << 4, y << 3,
                      (int)((x - 1) + (float)(w - 2) * sl->pos) << 4, (y + h - 1) << 3,
                      item->colours.fg[item->flags], uimtls[0]);
    }
    return h * 2;
}

/* Renders an integer-formatted slider item with its label or timed integer value readout and a 3-pixel vertical position cursor. */
int eduicbRenderSliderInt(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    char buf[512];
    EdUISlider *sl;
    int h;
    int yoff;

    sl = (EdUISlider *)item;
    h = EDUI_FONT_H;
    item->x = x;
    item->y = y;
    yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, y << 3, w << 4, (h * 2) << 3, item->colours.bg[item->flags], uimtls[0]);
    NuFntSetPen(item->colours.fg[item->flags]);
    if (sl->val_timer != 0) {
        NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, FNT_CENTRE, sl->fmt, (int)sl->val);
        sl->val_timer--;
    } else {
        NuStrCpy(buf, item->text);
        NuStrCat(buf, sl->fmt);
        NuFntPrintEx(((x << 1) + w) << 3, (y << 3) + yoff, FNT_CENTRE, buf, (int)sl->val);
    }
    y += h;
    NuRndrLine2di((int)((x + 1) + (float)w * sl->pos) << 4, y << 3,
                  (int)((x + 1) + (float)w * sl->pos) << 4, (y + h - 1) << 3,
                  item->colours.fg[item->flags], uimtls[0]);
    NuRndrLine2di((int)(x + (float)w * sl->pos) << 4, y << 3,
                  (int)(x + (float)w * sl->pos) << 4, (y + h - 1) << 3,
                  item->colours.fg[item->flags], uimtls[0]);
    NuRndrLine2di((int)((x - 1) + (float)w * sl->pos) << 4, y << 3,
                  (int)((x - 1) + (float)w * sl->pos) << 4, (y + h - 1) << 3,
                  item->colours.fg[item->flags], uimtls[0]);
    return h * 2;
}

EdUIMenu *edui_messagemenu = NULL;

/* Creates and attaches a single-item message popup menu offset from the parent menu.
 * guess: the 16-byte colours initializer at 0x0047ace0 is not in the listing. */
void eduiCreateMessageMenu(EdUIMenu *menu, char *msg, int type)
{
    EdUIColours colours = { 0x80ffffff, 0x80ffff00, 0x80808080, 0x80404040 }; /* guess */

    if (type == 1) {
        colours.fg[0] = 0x8000c000;
    }
    edui_messagemenu = eduiMenuCreate(70, 70, 180, 250, menu->font, eduicbCancelMessageMenu, "Message");
    if (edui_messagemenu != NULL) {
        eduiMenuAddItem(edui_messagemenu, eduiItemSelCreate((void *)1, &colours, 0, 0, NULL, msg));
        eduiMenuAttach(menu, edui_messagemenu);
        edui_messagemenu->x = menu->x + 10;
        edui_messagemenu->y = menu->y + 40;
    }
}

/* Renders a menu item, draws its selection highlight border when selected, and overlays disabled hatching if disabled. */
int eduiItemRender(EdUIItem *item, int x, int y, int w, int sel)
{
    int h;

    item_width = w;
    h = item->render(NULL, item, x, y, w, sel);
    if (sel) {
        NuRndrLineRect2di((x + 1) << 4, y << 3, (item_width - 1) << 4, (h - 1) << 3, 0x80ffffff, uimtls[0]);
    }
    eduiDrawDisabled(item, x, y, w, h);
    return h;
}

/* Renders a menu's title bar, scroll arrows, visible items, outer border, and any attached child menu. */
void eduiMenuRender(EdUIMenu *menu)
{
    EdUIItem *item;
    int y;

    NuFntSet(menu->font);
    y = menu->y;
    if (menu->title != NULL) {
        int h;
        int yoff;

        h = EDUI_FONT_H;
        yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
        NuRndrRect2di(menu->x << 4, y << 3, menu->w << 4, h << 3, 0x80000000, uimtls[ui_bgmtl]);
        NuFntSetPen(0x80ffffff);
        NuFntPrintEx((menu->x + 1) << 4, (y << 3) + yoff, FNT_LEFT, menu->title);
        y += h;
    }
    item = menu->sel;
    if (item != NULL) {
        int not_drawn;

        not_drawn = (menu->cur != NULL);
        if (item != menu->items) {
            int ah;

            ah = EDUI_FONT_H >> 1;
            NuRndrRect2di(menu->x << 4, y << 3, menu->w << 4, ah << 3, 0x80000000, uimtls[ui_bgmtl]);
            NuRndrLine2di(((menu->x << 1) + menu->w) << 3, (y + 1) << 3,
                          (((menu->x << 1) + menu->w) << 3) - ((ah - 2) << 4), (y + ah - 2) << 3,
                          0x80ffffff, uimtls[0]);
            NuRndrLine2di(((menu->x << 1) + menu->w) << 3, (y + 1) << 3,
                          (((menu->x << 1) + menu->w) << 3) + ((ah - 2) << 4), (y + ah - 2) << 3,
                          0x80ffffff, uimtls[0]);
            y += ah;
        }
        for (menu->pad10 = item; item != NULL; menu->pad10 = item) {
            int selected;

            selected = 0;
            if (item == menu->cur) {
                not_drawn = 0;
                selected = 1;
                if (menu->child != NULL) {
                    selected = 0;
                }
            }
            y += eduiItemRender(item, menu->x, y, menu->w, selected);
            item = item->succ;
            if (item == NULL) {
                break;
            }
            if (y >= menu->y + menu->h) {
                int ah;

                ah = EDUI_FONT_H >> 1;
                NuRndrRect2di(menu->x << 4, y << 3, menu->w << 4, ah << 3, 0x80000000, uimtls[ui_bgmtl]);
                NuRndrLine2di(((menu->x << 1) + menu->w) << 3, (y + ah - 2) << 3,
                              (((menu->x << 1) + menu->w) << 3) - ((ah - 2) << 4), (y + 1) << 3,
                              0x80ffffff, uimtls[0]);
                NuRndrLine2di(((menu->x << 1) + menu->w) << 3, (y + ah - 2) << 3,
                              (((menu->x << 1) + menu->w) << 3) + ((ah - 2) << 4), (y + 1) << 3,
                              0x80ffffff, uimtls[0]);
                break;
            }
        }
        if (not_drawn) {
            if (menu->sel->succ != NULL) {
                menu->sel = menu->sel->succ;
            }
        }
    }
    NuRndrLineRect2di((menu->x - 1) << 4, (menu->y - 1) << 3,
                      (menu->w + 2) << 4, ((y - menu->y) + 2) << 3,
                      0x80000000, uimtls[0]);
    if (menu->child != NULL) {
        eduiMenuRender(menu->child);
    }
}

/* Processes pad input for a menu (or its active child), dispatching item callbacks and handling navigation, paging, repositioning, and cancellation. */
int eduiMenuProcess(EdUIMenu *menu, NUPAD *pad, float dt)
{
    static int up_rept;
    static int down_rept;
    int up;
    int down;
    int top;
    int bottom;
    int pgup;
    int pgdown;

    if (pad == NULL) {
        return 0;
    }
    if (menu->child != NULL) {
        eduiMenuProcess(menu->child, pad, dt);
        return 0;
    }
    if (menu->cur == NULL) {
        menu->cur = menu->items;
        if (menu->cur == NULL) {
            return 0;
        }
    }
    if (menu->cur->keycb != NULL && pad->paddata != 0 && !menu->cur->disabled) {
        if (menu->cur->keycb(menu, menu->cur, pad->paddata, pad->paddata_db)) {
            return 0;
        }
    }
    if (menu->cur->disabled ? 0 : menu->cur->process(menu, menu->cur, pad, dt)) {
        return 0;
    }

    bottom = 0;
    top = 0;
    down = 0;
    up = 0;
    pgdown = 0;
    pgup = 0;

    if (pad->paddata_db & SCE_PADLup) {
        up_rept = 20;
        up = 1;
    }
    if (pad->paddata & SCE_PADLup) {
        if (up_rept != 0) {
            up_rept--;
            if (up_rept == 0) {
                up = 1;
                up_rept = 10;
            }
        }
    }

    if (pad->paddata & SCE_PADLleft) {
        menu->x--;
    }
    if (pad->paddata & SCE_PADLright) {
        menu->x++;
    }

    if (pad->paddata_db & SCE_PADLdown) {
        down_rept = 20;
        down = 1;
    }
    if (pad->paddata & SCE_PADLdown) {
        if (down_rept != 0) {
            down_rept--;
            if (down_rept == 0) {
                down = 1;
                down_rept = 10;
            }
        }
    }

    if (up && (pad->paddata & SCE_PADL2)) {
        top = 1;
    }
    if (down && (pad->paddata & SCE_PADL2)) {
        bottom = 1;
    }
    if (up && (pad->paddata & SCE_PADR2)) {
        pgup = 1;
    }
    if (down && (pad->paddata & SCE_PADR2)) {
        pgdown = 1;
    }

    if (pgdown && menu->pad10 != NULL) {
        int count;
        EdUIItem *item;

        count = 1;
        item = menu->sel;
        while (item != NULL && item != menu->pad10) {
            item = item->succ;
            count++;
        }
        item = menu->cur;
        while (count != 0 && item->succ != NULL) {
            item = item->succ;
            menu->cur = item;
            count--;
        }
    } else if (pgup && menu->pad10 != NULL) {
        int count;
        EdUIItem *item;

        count = 1;
        item = menu->sel;
        while (item != NULL && item != menu->pad10) {
            item = item->succ;
            count++;
        }
        menu->cur = menu->sel;
        while (count != 0 && menu->cur->prev != NULL) {
            menu->cur = menu->cur->prev;
            menu->sel = menu->cur;
            count--;
        }
    } else if (up && menu->cur->prev != NULL) {
        EdUIItem *item;

        item = menu->cur;
        do {
            if (item == menu->sel) {
                menu->sel = item->prev;
            }
            item = item->prev;
        } while (item->prev != NULL && top);
        menu->cur = item;
    } else if (down && menu->cur->succ != NULL) {
        EdUIItem *item;

        item = menu->cur;
        do {
            item = item->succ;
        } while (item->succ != NULL && bottom);
        menu->cur = item;
        if (bottom) {
            int count;
            EdUIItem *scan;

            count = 1;
            scan = menu->sel;
            while (scan != NULL && scan != menu->pad10) {
                scan = scan->succ;
                count++;
            }
            menu->sel = item;
            while (count != 0 && menu->sel->prev != NULL) {
                menu->sel = menu->sel->prev;
                count--;
            }
        }
    } else if (pad->paddata_db & SCE_PADRup) {
        EdUIMenu *parent;

        parent = menu->parent;
        eduiMenuDetach(menu);
        if (menu->cancel != NULL) {
            menu->cancel(menu, parent);
        }
    }
    return 0;
}

/* Initializes the editor UI subsystem by creating its background materials. */
void eduiInit(void)
{
    eduiInitMaterials();
}

/* Allocates and initializes a colour gradient-picker menu item (type 7). */
EdUIItem *eduiItemGradPickCreate(void *data, EdUIColours *colours, EdUITextPickCbFn *cb, char *text)
{
    EdUIGradPick *gp;

    gp = NuMemAllocFn(sizeof(EdUIGradPick), EDUI_FILE, 0x5de);
    if (gp != NULL) {
        memset(gp, 0, sizeof(EdUIGradPick));
        gp->hdr.data = data;
        gp->hdr.type = 7;
        gp->hdr.colours = *colours;
        gp->hdr.align = FNT_CENTRE;
        gp->hdr.process = eduicbProcessGradPick;
        gp->hdr.render = eduicbRenderGradPick;
        gp->hdr.destroy = eduicbItemGradPickDestroy;
        gp->hdr.pad14 = 0;
        eduiItemSetText((EdUIItem *)gp, text);
        gp->cb = cb;
        gp->pos_timer = 0;
        return (EdUIItem *)gp;
    }
    return NULL;
}

/* Allocates and initializes a greyscale gradient-picker menu item (type 8). */
EdUIItem *eduiItemGreyGradPickCreate(void *data, EdUIColours *colours, EdUITextPickCbFn *cb, char *text)
{
    EdUIItem *item;

    item = eduiItemGradPickCreate(data, colours, cb, text);
    if (item != NULL) {
        item->type = 8;
    }
    return item;
}

EdUIMenu *testmenu0;
EdUIMenu *submenu0;
EdUIMenu *submenu1;

/* Initializes the editor UI and builds the test menu hierarchy with submenus and gradient pickers.
 * guess: the 16-byte colours initializer at 0x0047ab88 is not in the listing. */
void CreateTestMenu(NUFNT *font)
{
    EdUIColours colours = { 0x80ffffff, 0x80ffff00, 0x80808080, 0x80404040 }; /* guess */
    EdUIItem *item;

    eduiInit();
    submenu1 = eduiMenuCreate(90, 90, 180, 50, font, NULL, "SubMenu1");
    if (submenu1 != NULL) {
        eduiMenuAddItem(submenu1, eduiItemSelCreate((void *)0, &colours, 0, 1, cbSel, "Sub Sel 0"));
        eduiMenuAddItem(submenu1, eduiItemSelCreate((void *)1, &colours, 0, 1, cbSel, "Sub Sel 1"));
        eduiMenuAddItem(submenu1, eduiItemSelCreate((void *)2, &colours, 0, 1, cbSel, "Sub Sel 2"));
    }

    submenu0 = eduiMenuCreate(70, 70, 180, 50, font, NULL, "SubMenu0");
    if (submenu0 != NULL) {
        eduiMenuAddItem(submenu0, eduiItemSelCreate((void *)0, &colours, 0, 1, cbSel, "Sub Sel"));
        eduiMenuAddItem(submenu0, eduiItemSelCreate(submenu1, &colours, 0, 0, cbSubMenu, "Sub Menu 1.."));
        eduiMenuAddItem(submenu0, eduiItemSelCreate((void *)2, &colours, 0, 1, cbSel, "Sub Sel"));
    }

    testmenu0 = eduiMenuCreate(50, 50, 180, 50, font, NULL, "Main Menu");
    if (testmenu0 != NULL) {
        eduiMenuAddItem(testmenu0, eduiItemSelCreate(submenu0, &colours, 0, 0, cbSubMenu, "Sub Menu 0.."));

        item = eduiItemGradPickCreate((void *)1, &colours, cbGradChange, "GradPick");
        if (item != NULL) {
            eduiGradStageAdd((EdUIGradPick *)item, 0.0f, 0.0f, 0.0f, 0.0f);
            eduiGradStageAdd((EdUIGradPick *)item, 1.0f, 0.0f, 0.0f, 1.0f);
        }
        eduiMenuAddItem(testmenu0, item);

        item = eduiItemGreyGradPickCreate((void *)1, &colours, cbGradChange, "GreyGradPick");
        if (item != NULL) {
            eduiGradStageAdd((EdUIGradPick *)item, 0.0f, 0.0f, 0.0f, 0.0f);
            eduiGradStageAdd((EdUIGradPick *)item, 1.0f, 0.0f, 0.0f, 1.0f);
        }
        eduiMenuAddItem(testmenu0, item);

        eduiMenuAddItem(testmenu0, eduiItemSelCreate((void *)2, &colours, 0, 1, cbSel, "Sel"));
    }
}

/* Processes pad input for the root test menu at 60 Hz and renders it. */
void TestMenu(NUPAD *pad)
{
    eduiMenuProcess(testmenu0, pad, 1.0f / 60.0f);
    eduiMenuRender(testmenu0);
}

/* Handles pad input for a colour slider item: resets to 0 on L1+R1, sets to 255 on L2+R2, steps on L1/R1 with repeat, or smoothly adjusts with L2/R2 (accelerating fine control with Circle).
 * guess: initial values of dynascale/rep_timer and the double acceleration factor at 0x0047adb0/0x0047adb8 are not fully shown in the listing. */
int eduicbProcessColourSlider(EdUIMenu *menu, EdUIItem *item, NUPAD *pad)
{
    static float dynascale = (1.0f / 61440.0f) / 100.0f; /* guess */
    static int rep_timer = 30; /* guess */
    EdUISlider *sl;
    float scale;

    sl = (EdUISlider *)item;
    scale = 1.0f / 61440.0f;
    if ((pad->paddata & SCE_PADL1) && (pad->paddata & SCE_PADR1)) {
        if (sl->min <= 0.0 && (sl->min + sl->range) >= 0.0) {
            sl->val = 0.0f;
            sl->pos = (sl->val - sl->min) / sl->range;
            sl->val_timer = 60;
            if (sl->cb != NULL) {
                sl->cb(menu, item, pad->paddata);
            }
        }
        rep_timer = 30;
        return 0;
    } else if ((pad->paddata & SCE_PADL2) && (pad->paddata & SCE_PADR2)) {
        if (sl->min <= 255.0 && (sl->min + sl->range) >= 255.0) {
            sl->val = 255.0f;
            sl->pos = (sl->val - sl->min) / sl->range;
            sl->val_timer = 60;
            if (sl->cb != NULL) {
                sl->cb(menu, item, pad->paddata);
            }
        }
        rep_timer = 30;
        return 0;
    } else if (pad->paddata & SCE_PADL1) {
        rep_timer = MAX(rep_timer - 1, 0);
        if (rep_timer == 0 || (pad->paddata_db & SCE_PADL1)) {
            sl->val = EDUI_FMAX(sl->min, sl->val - sl->step);
            if (sl->val > 0.0f) {
                sl->val += sl->step * 0.5;
            } else {
                sl->val -= sl->step * 0.5;
            }
            sl->val = sl->step * (float)(int)(sl->val / sl->step);
            sl->pos = (sl->val - sl->min) / sl->range;
            sl->val_timer = 60;
            if (sl->cb != NULL) {
                sl->cb(menu, item, pad->paddata);
            }
        }
        return 0;
    } else if (pad->paddata & SCE_PADR1) {
        rep_timer = MAX(rep_timer - 1, 0);
        if (rep_timer == 0 || (pad->paddata_db & SCE_PADR1)) {
            sl->val = EDUI_FMIN(sl->min + sl->range, sl->val + sl->step);
            if (sl->val > 0.0f) {
                sl->val += sl->step * 0.5;
            } else {
                sl->val -= sl->step * 0.5;
            }
            sl->val = sl->step * (float)(int)(sl->val / sl->step);
            sl->pos = (sl->val - sl->min) / sl->range;
            sl->val_timer = 60;
            if (sl->cb != NULL) {
                sl->cb(menu, item, pad->paddata);
            }
        }
        return 0;
    }

    rep_timer = 30;
    if (pad->l2_alg != 0) {
        if (pad->r_algpad_r != 0) {
            float pos;

            dynascale *= 1.05; /* guess */
            pos = sl->pos - ((float)pad->l2_alg * dynascale);
            if (pos < 0.0f) {
                pos = 0.0f;
            }
            sl->pos = pos;
        } else {
            float pos;

            dynascale = (1.0f / 61440.0f) / 100.0f;
            pos = sl->pos - ((float)pad->l2_alg * scale);
            if (pos < 0.0f) {
                pos = 0.0f;
            }
            sl->pos = pos;
        }
        sl->val = sl->min + (sl->pos * sl->range);
        sl->val_timer = 60;
        if (sl->cb != NULL) {
            sl->cb(menu, item, pad->paddata);
        }
        return 0;
    } else if (pad->r2_alg != 0) {
        if (pad->r_algpad_r != 0) {
            float pos;

            dynascale *= 1.05; /* guess */
            pos = sl->pos + ((float)pad->r2_alg * dynascale);
            if (pos > 1.0f) {
                pos = 1.0f;
            }
            sl->pos = pos;
        } else {
            float pos;

            dynascale = (1.0f / 61440.0f) / 100.0f;
            pos = sl->pos + ((float)pad->r2_alg * scale);
            if (pos > 1.0f) {
                pos = 1.0f;
            }
            sl->pos = pos;
        }
        sl->val = sl->min + (sl->pos * sl->range);
        sl->val_timer = 60;
        if (sl->cb != NULL) {
            sl->cb(menu, item, pad->paddata);
        }
        return 0;
    }

    dynascale = (1.0f / 61440.0f) / 100.0f;
    return 0;
}

/* Draws a horizontal [f0, f1] slice of a left-to-right gradient rectangle.
 * guess: helper name and signature are ours, inferred from inlining in eduicbRenderColourSlider. */
static inline void eduiDrawHGradSlice(int x, int y, int w, int h, float f0, float f1,
                                      NUCOLOUR32 c0, NUCOLOUR32 c1)
{
    NUCOLOUR32 cols[4];
    int x0;
    int x1;

    x <<= 4;
    y <<= 3;
    w <<= 4;
    h <<= 3;
    x0 = (int)((float)w * f0);
    x1 = (int)((float)w * f1);
    x += x0;
    w = x1 - x0;
    cols[0] = cols[2] = c0;
    cols[1] = cols[3] = c1;
    NuRndrGradRect2di(x, y, w, h, cols, uimtls[ui_bgmtl]);
}

/* Renders a colour slider item with its integer value and label, a gradient bar from black to its channel colour, and a 3-pixel vertical position cursor. */
int eduicbRenderColourSlider(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    EdUIColourSlider *csl;
    int h;
    int yoff;
    NUCOLOUR32 col;

    csl = (EdUIColourSlider *)item;
    h = EDUI_FONT_H;
    item->x = x;
    item->y = y;
    yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 4, item->colours.bg[item->flags], uimtls[0]);
    NuFntSetPen(item->colours.fg[item->flags]);
    NuFntPrintEx(((x + w) + (x << 1)) << 3, (y << 3) + yoff, FNT_CENTRE, csl->sl.fmt, (int)csl->sl.val);
    NuFntPrintEx((x + w) << 3, (y << 3) + yoff, FNT_CENTRE, item->text);
    y += h;
    col = csl->r + (csl->g << 8) + (csl->b << 16);
    eduiDrawHGradSlice(x, y, w, h, 0.0f, 1.0f, 0, col);
    NuRndrLine2di((int)((x + 1) + (float)w * csl->sl.pos) << 4, y << 3,
                  (int)((x + 1) + (float)w * csl->sl.pos) << 4, (y + h - 1) << 3,
                  item->colours.fg[item->flags], uimtls[0]);
    NuRndrLine2di((int)(x + (float)w * csl->sl.pos) << 4, y << 3,
                  (int)(x + (float)w * csl->sl.pos) << 4, (y + h - 1) << 3,
                  item->colours.fg[item->flags], uimtls[0]);
    NuRndrLine2di((int)((x - 1) + (float)w * csl->sl.pos) << 4, y << 3,
                  (int)((x - 1) + (float)w * csl->sl.pos) << 4, (y + h - 1) << 3,
                  item->colours.fg[item->flags], uimtls[0]);
    return h * 2;
}

/* Allocates and initializes a data gradient-picker menu item (type 9) with edit, add, delete, copy, and paste callbacks. */
EdUIItem *eduiItemDataGradPickCreate(void *data, EdUIColours *colours, EdUITextPickCbFn *cb,
                                     EdUITextPickCbFn *cb_edit, EdUITextPickCbFn *cb_add,
                                     EdUITextPickCbFn *cb_del, EdUITextPickCbFn *cb_copy,
                                     EdUITextPickCbFn *cb_paste, char *text)
{
    EdUIGradPick *gp;

    gp = (EdUIGradPick *)eduiItemGradPickCreate(data, colours, cb, text);
    if (gp != NULL) {
        gp->hdr.type = 9;
        gp->cb_edit = cb_edit;
        gp->cb_add = cb_add;
        gp->cb_del = cb_del;
        gp->cb_copy = cb_copy;
        gp->cb_paste = cb_paste;
    }
    return (EdUIItem *)gp;
}

/* Sets a colour-picker item's HSV components and updates its normalized cursor coordinates. */
void eduiItemColourPickSetHSV(EdUIItem *item, float h, float s, float v)
{
    EdUIColourPick *cp;

    cp = (EdUIColourPick *)item;
    cp->h = h;
    cp->s = s;
    cp->v = v;
    cp->cur_x = h / 360.0f;
    cp->cur_y = v;
}

/* Converts an RGB colour to HSV, stores it in a colour-picker item, and updates its normalized cursor coordinates. */
void eduiItemColourPickSetRGB(EdUIItem *item, float r, float g, float b)
{
    EdUIColourPick *cp;

    cp = (EdUIColourPick *)item;
    RGBtoHSV(r, g, b, &cp->h, &cp->s, &cp->v);
    cp->cur_x = cp->h / 360.0f;
    cp->cur_y = cp->v;
}

/* Allocates and initializes a colour-picker menu item (type 10) with default HSV (180, 1, 0.5). */
EdUIItem *eduiItemColourPickCreate(void *data, EdUIColours *colours, EdUIItemCbFn *cb, char *text)
{
    EdUIColourPick *cp;

    cp = NuMemAllocFn(sizeof(EdUIColourPick), EDUI_FILE, 0x6c6);
    if (cp != NULL) {
        memset(cp, 0, sizeof(EdUIColourPick));
        cp->hdr.data = data;
        cp->hdr.type = 10;
        cp->hdr.colours = *colours;
        cp->hdr.align = FNT_CENTRE;
        cp->hdr.process = eduicbProcessColourPick;
        cp->hdr.render = eduicbRenderColourPick;
        cp->hdr.destroy = eduicbItemDestroy;
        cp->hdr.pad14 = 0;
        eduiItemSetText((EdUIItem *)cp, text);
        cp->cb = cb;
        cp->cur_x = 0.5f;
        cp->cur_y = 0.5f;
        cp->h = 180.0f;
        cp->v = 0.5f;
        cp->s = 1.0f;
        return (EdUIItem *)cp;
    }
    return NULL;
}

/* Allocates and initializes a greyscale-picker menu item (type 11) based on a colour picker. */
EdUIItem *eduiItemGreyPickCreate(void *data, EdUIColours *colours, EdUIItemCbFn *cb, char *text)
{
    EdUIItem *item;

    item = eduiItemColourPickCreate(data, colours, cb, text);
    if (item != NULL) {
        item->process = eduicbProcessGreyPick;
        item->type = 11;
        item->render = eduicbRenderGreyPick;
    }
    return item;
}

/* Allocates and initializes a texture UV-picker menu item (type 12) with default UV box [0.4, 0.5] and zoom 1.0. */
EdUIItem *eduiItemTexturePickCreate(void *data, EdUIColours *colours, EdUIItemCbFn *cb, char *text)
{
    EdUITexturePick *tp;

    tp = NuMemAllocFn(sizeof(EdUITexturePick), EDUI_FILE, 0x7b8);
    if (tp != NULL) {
        memset(tp, 0, sizeof(EdUITexturePick));
        tp->hdr.data = data;
        tp->hdr.type = 12;
        tp->hdr.colours = *colours;
        tp->hdr.align = FNT_CENTRE;
        tp->hdr.process = eduicbProcessTexturePick;
        tp->hdr.render = eduicbRenderTexturePick;
        tp->hdr.destroy = eduicbItemDestroy;
        tp->hdr.pad14 = 0;
        eduiItemSetText((EdUIItem *)tp, text);
        tp->cb = cb;
        tp->u[0] = 0.4f;
        tp->v[0] = 0.4f;
        tp->u[1] = 0.5f;
        tp->v[1] = 0.5f;
        tp->zoom = 1.0f;
        tp->cur = 0;
        return (EdUIItem *)tp;
    }
    return NULL;
}

/* Sets a slider item's value, recomputes its normalized position, resets its display timer, and invokes its callback. */
void eduiItemSliderSetVal(EdUIItem *item, float val)
{
    EdUISlider *sl;

    sl = (EdUISlider *)item;
    sl->pos = (val - sl->min) / sl->range;
    sl->val = val;
    sl->val_timer = 60;
    if (sl->cb != NULL) {
        sl->cb(NULL, item, 0);
    }
}

/* Sets a slider item's value and normalized position, optionally resetting its display timer and invoking its callback. */
void eduiItemSliderSetValEx(EdUIItem *item, float val, int show_val, int call_cb)
{
    EdUISlider *sl;

    sl = (EdUISlider *)item;
    sl->val = val;
    sl->pos = (sl->val - sl->min) / sl->range;
    if (show_val) {
        sl->val_timer = 60;
    }
    if (call_cb && sl->cb != NULL) {
        sl->cb(NULL, item, 0);
    }
}

/* Sets the step granularity used when stepping a slider item with L1/R1. */
void eduiItemSliderSetGranularity(EdUIItem *item, float granularity)
{
    EdUISlider *sl;

    sl = (EdUISlider *)item;
    sl->step = granularity;
}

/* Allocates and initializes a floating-point slider menu item (type 6) with default format "(%1.03f)" and granularity 0.001. */
EdUIItem *eduiItemSliderCreate(void *data, EdUIColours *colours, int param, EdUIItemCbFn *cb,
                               float min, float range, float val, char *text)
{
    EdUISlider *sl;

    sl = NuMemAllocFn(sizeof(EdUISlider), EDUI_FILE, 0x8ba);
    if (sl != NULL) {
        memset(sl, 0, sizeof(EdUISlider));
        sl->hdr.data = data;
        sl->hdr.type = 6;
        sl->hdr.colours = *colours;
        sl->hdr.align = FNT_CENTRE;
        sl->hdr.pad14 = param;
        sl->hdr.process = eduicbProcessSlider;
        sl->hdr.render = eduicbRenderSlider;
        sl->hdr.destroy = eduicbItemSliderDestroy;
        eduiItemSetText((EdUIItem *)sl, text);
        sl->cb = cb;
        sl->min = min;
        sl->range = range;
        sl->fmt = NULL;
        eduiItemSliderSetGranularity((EdUIItem *)sl, 0.001f);
        eduiItemSliderSetFmt((EdUIItem *)sl, "(%1.03f)");
        eduiItemSliderSetVal((EdUIItem *)sl, val);
        return (EdUIItem *)sl;
    }
    return NULL;
}

/* Allocates and initializes an integer-formatted slider menu item with format "(%d)" and granularity 1.0. */
EdUIItem *eduiItemSliderCreateInt(void *data, EdUIColours *colours, int param, EdUIItemCbFn *cb,
                                  int min, int range, int val, char *text)
{
    EdUIItem *item;

    item = eduiItemSliderCreate(data, colours, param, cb, (float)min, (float)range, (float)val, text);
    if (item != NULL) {
        eduiItemSliderSetFmt(item, "(%d)");
        item->render = eduicbRenderSliderInt;
        eduiItemSliderSetGranularity(item, 1.0f);
    }
    return item;
}

/* Allocates and initializes a numeric slider menu item that renders using eduicbRenderNumber. */
EdUIItem *eduiItemNumberCreate(void *data, EdUIColours *colours, int param, EdUIItemCbFn *cb,
                               float min, float range, float val, char *text)
{
    EdUIItem *item;

    item = eduiItemSliderCreate(data, colours, param, cb, min, range, val, text);
    if (item != NULL) {
        item->render = eduicbRenderNumber;
    }
    return item;
}

/* Allocates and initializes a colour-channel slider menu item (type 13) with format "(%d)", granularity 1.0, and RGB bar colour.
 * guess: parameter order of (min, range, val) vs (r, g, b) cannot be distinguished from EE EABI registers. */
EdUIItem *eduiItemColourSliderCreate(void *data, EdUIColours *colours, int param, EdUIItemCbFn *cb,
                                     float min, float range, float val,
                                     unsigned char r, unsigned char g, unsigned char b, char *text)
{
    EdUIColourSlider *csl;

    csl = NuMemAllocFn(sizeof(EdUIColourSlider), EDUI_FILE, 0xbf4);
    if (csl != NULL) {
        memset(csl, 0, sizeof(EdUIColourSlider));
        csl->sl.hdr.data = data;
        csl->sl.hdr.type = 13;
        csl->sl.hdr.colours = *colours;
        csl->sl.hdr.align = FNT_CENTRE;
        csl->sl.hdr.pad14 = param;
        csl->sl.hdr.process = eduicbProcessColourSlider;
        csl->sl.hdr.render = eduicbRenderColourSlider;
        csl->sl.hdr.destroy = eduicbItemSliderDestroy;
        eduiItemSetText((EdUIItem *)csl, text);
        csl->sl.cb = cb;
        csl->sl.min = min;
        csl->sl.range = range;
        csl->r = r;
        csl->g = g;
        csl->b = b;
        csl->sl.fmt = NULL;
        eduiItemSliderSetGranularity((EdUIItem *)csl, 1.0f);
        eduiItemSliderSetFmt((EdUIItem *)csl, "(%d)");
        eduiItemSliderSetVal((EdUIItem *)csl, val);
        return (EdUIItem *)csl;
    }
    return NULL;
}

/* Highlights a menu item (or toggles it if type 3) and clears flags on other items sharing its group ID. */
void eduiMenuHighlight(EdUIMenu *menu, EdUIItem *item)
{
    EdUIItem *cur;

    if (item->pad14 != 0) {
        for (cur = menu->items; cur != NULL; cur = cur->succ) {
            if (cur == item) {
                switch (cur->type) {
                case 0:
                case 2:
                default:
                    cur->flags = 1;
                    break;
                case 3:
                    cur->flags = 1 - cur->flags;
                    break;
                }
            } else if (cur->pad14 == item->pad14) {
                cur->flags = 0;
            }
        }
    }
}

/* Handles pad input for a greyscale-picker item: adjusts value with L2/R2, zeroes hue and saturation, and invokes the callback on Cross. */
int eduicbProcessGreyPick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad)
{
    EdUIColourPick *cp;

    cp = (EdUIColourPick *)item;
    if (pad->l2_alg != 0) {
        float v;

        v = cp->v - ((float)pad->l2_alg / 4192.0f);
        if (v < 0.0f) {
            v = 0.0f;
        }
        cp->v = v;
        return 1;
    } else if (pad->r2_alg != 0) {
        float v;

        v = cp->v + ((float)pad->r2_alg / 4192.0f);
        if (v > 1.0f) {
            v = 1.0f;
        }
        cp->v = v;
        return 1;
    }

    cp->h = cp->s = 0.0f;
    if (pad->paddata_db & SCE_PADRdown) {
        if (cp->cb != NULL) {
            cp->cb(menu, item, pad->paddata_db);
        }
    }
    return 0;
}

/* Handles pad input for a selectable, checkbox, or toggle item: highlights it and invokes its callback on Cross. */
int eduicbProcessSel(EdUIMenu *menu, EdUIItem *item, NUPAD *pad, float dt)
{
    EdUISel *sel;

    sel = (EdUISel *)item;
    if (!(pad->paddata_db & SCE_PADRdown)) {
        return 0;
    }
    eduiMenuHighlight(menu, item);
    if (sel->cb != NULL) {
        sel->cb(menu, item, pad->paddata_db);
    }
    return 0;
}

/* Frees a menu item's label text and structure and resets the menu's scroll pointer to its first item. */
void eduicbItemDestroy(EdUIMenu *menu, EdUIItem *item)
{
    if (item->text != NULL) {
        NuMemFreeFn(item->text, EDUI_FILE, 0x195);
    }
    NuMemFreeFn(item, EDUI_FILE, 0x197);
    menu->sel = menu->items;
}

/* Frees a slider item's format string and destroys the base menu item. */
void eduicbItemSliderDestroy(EdUIMenu *menu, EdUIItem *item)
{
    EdUISlider *sl;

    sl = (EdUISlider *)item;
    if (sl->fmt != NULL) {
        NuMemFreeFn(sl->fmt, EDUI_FILE, 0x8ad);
    }
    eduicbItemDestroy(menu, item);
}

/* Renders a numeric slider item as a single left-aligned line concatenating its label and formatted float value. */
int eduicbRenderNumber(EdUIMenu *menu, EdUIItem *item, int x, int y, int w)
{
    char buf[512];
    EdUISlider *sl;
    int h;
    int yoff;

    sl = (EdUISlider *)item;
    h = EDUI_FONT_H;
    item->x = x;
    item->y = y;
    yoff = (((h << 3) - NuFntHeight) >> 1) + NuFntBase;
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 3, item->colours.bg[item->flags], uimtls[ui_bgmtl]);
    NuFntSetPen(item->colours.fg[item->flags]);
    NuStrCpy(buf, item->text);
    NuStrCat(buf, sl->fmt);
    NuFntPrintEx(x << 4, (y << 3) + yoff, FNT_LEFT, buf, sl->val);
    return h;
}

/* Cancel callback for the message popup menu that destroys it and clears edui_messagemenu. */
void eduicbCancelMessageMenu(EdUIMenu *menu)
{
    eduiMenuDestroy(edui_messagemenu);
    edui_messagemenu = NULL;
}

int selection_value = 0; /* guess */

/* Test menu callback that records the selected item's user data in selection_value. */
void cbSel(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
    selection_value = (int)item->data;
}

/* Test menu callback that attaches the submenu stored in item->data to the current menu. */
void cbSubMenu(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
    EdUIMenu *sub;

    sub = (EdUIMenu *)item->data;
    if (sub->parent == NULL) {
        while (menu->child != NULL) {
            menu = menu->child;
        }
        sub->parent = menu;
        menu->child = sub;
    }
}

/* Empty test menu callback invoked when a gradient picker changes. */
void cbGradChange(EdUIMenu *menu, EdUIItem *item, unsigned int buttons)
{
}
