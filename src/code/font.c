// font.c -- writes text on the screen with the letters of one picture: single letters, strings, numbers and
// texts that wrap. Also loads the file with all texts of a language. Places and sizes are in sixteenths of a
// pixel. scale is the width of one column of the font's picture, so that 16 shows the letters as wide as they are there

#include "common.h"

// how many of the 19 columns of its cell each letter leaves empty at the right, for the rows of the font's picture
int x_width[5][26] = {
    { 5, 6, 6, 6, 9, 9, 6, 6, 12, 11, 6, 10, 3, 7, 6, 7, 7, 7, 6, 7, 6, 5, 0, 6, 6, 8 },
    { 8, 7, 7, 7, 7, 11, 7, 7, 13, 12, 7, 13, 2, 7, 7, 7, 7, 10, 7, 10, 7, 7, 2, 7, 7, 9 },
    { 7, 10, 7, 7, 6, 7, 6, 9, 7, 7, 8, 8, 9, 8, 8, 8, 12, 13, 11, 8, 8, 8, 9, 8, 8, 10 },
    { 12, 9, 6, 7, 3, 7, 5, 11, 11, 11, 6, 7, 11, 7, 7, 8, 13, 14, 14, 13, 13, 0, 8, 3, 3, 11 },
    { 2, 8, 8, 9, 8, 13, 16, 2, 11, 8, 6, 8, 8, 5, 8, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18 }
};
char *all_text;
text_ptr_struct *text_ptrs;
int language;    // 0 English, 1 French, 2 German
int stored_letters_counter;
STORE_LETTER_TYPE stored_letters[1670];

/*
================
FONT_load_font

Loads the picture with the letters
================
*/
void FONT_load_font(void)
{
    materials[MAT_FONT] =
            CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\f512_128.pnt", 0, 1, 0,
                    PS2_ZMODE_DISABLED);
}

/*
================
FONT_init_stored_letters

Forgets all stored letters
================
*/
void FONT_init_stored_letters(void)
{
    stored_letters_counter = 0;
}

/*
================
FONT_store_letter

Keeps a letter for FONT_render_stored_letters. When 1670 are stored, they are all drawn at once.
================
*/
void FONT_store_letter(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 col, NUMTL *mtl)
{
    STORE_LETTER_TYPE *ptr_to_stored_letters;

    ptr_to_stored_letters = &stored_letters[stored_letters_counter];

    ptr_to_stored_letters->x = x;
    ptr_to_stored_letters->y = y;
    ptr_to_stored_letters->w = w;
    ptr_to_stored_letters->h = h;
    ptr_to_stored_letters->u0 = u0;
    ptr_to_stored_letters->v0 = v0;
    ptr_to_stored_letters->u1 = u1;
    ptr_to_stored_letters->v1 = v1;
    ptr_to_stored_letters->col = col;
    ptr_to_stored_letters->mtl = mtl;

    stored_letters_counter++;

    if (stored_letters_counter == 1670) {
        FONT_render_stored_letters();
        FONT_init_stored_letters();
    }
}

/*
================
FONT_render_stored_letters

Draws all stored letters. They stay stored.
================
*/
void FONT_render_stored_letters(void)
{
    int i;
    STORE_LETTER_TYPE *ptr_to_stored_letters;

    for (i = 0; i < stored_letters_counter; i++) {
        ptr_to_stored_letters = &stored_letters[i];
        SS_NuRndrRectUV2di(ptr_to_stored_letters->x, ptr_to_stored_letters->y, ptr_to_stored_letters->w,
                ptr_to_stored_letters->h, ptr_to_stored_letters->u0, ptr_to_stored_letters->v0,
                ptr_to_stored_letters->u1, ptr_to_stored_letters->v1, ptr_to_stored_letters->col,
                ptr_to_stored_letters->mtl);
    }
}

/*
================
FONT_WriteLetter

Writes one letter and returns its width. A colour of 0 only measures it. Letters in three of the colours are
drawn at once, all others are stored. A character that the font doesn't have looks like a minus sign.
================
*/
int FONT_WriteLetter(char letter, int scale, int pos_x, int pos_y, NUCOLOUR32 colour)
{
    int column_index = 12;
    int row_index = 3;
    int u0;
    int u1;
    int v0;
    int v1;
    int temp;

    // the font has no pictures for these
    switch (letter) {
    case '\xC0':    // A grave
    case '\xC1':    // A acute
    case '\xC2':    // A circumflex
    case '\xC3':    // A tilde
    case '\xC5':    // A ring above
        letter = 'A';
        break;
    case '\xC7':    // C cedilla
        letter = 'C';
        break;
    case '\xC8':    // E grave
    case '\xC9':    // E acute
    case '\xCA':    // E circumflex
    case '\xCB':    // E diaeresis
        letter = 'E';
        break;
    case '\xCC':    // I grave
    case '\xCD':    // I acute
    case '\xCE':    // I circumflex
    case '\xCF':    // I diaeresis
        letter = 'I';
        break;
    case '\xD2':    // O grave
    case '\xD3':    // O acute
    case '\xD4':    // O circumflex
    case '\xD5':    // O tilde
        letter = 'O';
        break;
    case '\xD9':    // U grave
    case '\xDA':    // U acute
    case '\xDB':    // U circumflex
        letter = 'U';
        break;
    case '\xE3':    // a tilde
        letter = 'a';
        break;
    case '\xF1':    // n tilde
        letter = 'n';
        break;
    case '\xF5':    // o tilde
        letter = 'o';
        break;
    case '<':
    case '[':
    case '{':
        letter = '(';
        break;
    case '>':
    case ']':
    case '}':
        letter = ')';
        break;
    }

    // the place in the font's picture
    temp = letter - 'A';
    if (temp > -1 && temp < 26) {
        row_index = 0;
        column_index = temp;
    } else {
        temp = letter - 'a';
        if (temp > -1 && temp < 26) {
            row_index = 1;
            column_index = temp;
        } else {
            temp = letter - '0';
            if (temp > -1 && temp < 10) {
                row_index = 2;
                column_index = temp;
            } else {
                if (letter == ' ') {
                    row_index = 4;
                    column_index = 5;
                }
                if (letter == '!') {
                    row_index = 3;
                    column_index = 0;
                }
                if (letter == '"') {
                    row_index = 3;
                    column_index = 1;
                }
                if (letter == '\x93') {    // left double quotation mark
                    row_index = 3;
                    column_index = 1;
                }
                if (letter == '\x94') {    // right double quotation mark
                    row_index = 3;
                    column_index = 1;
                }
                if (letter == '\xA3') {    // pound sign
                    row_index = 3;
                    column_index = 2;
                }
                if (letter == '$') {
                    column_index = row_index = 3;
                }
                if (letter == '%') {
                    row_index = 3;
                    column_index = 4;
                }
                if (letter == '^') {
                    row_index = 3;
                    column_index = 5;
                }
                if (letter == '&') {
                    row_index = 3;
                    column_index = 6;
                }
                if (letter == '*') {
                    row_index = 3;
                    column_index = 7;
                }
                if (letter == '(') {
                    row_index = 3;
                    column_index = 8;
                }
                if (letter == ')') {
                    row_index = 3;
                    column_index = 9;
                }
                if (letter == '+') {
                    row_index = 3;
                    column_index = 10;
                }
                if (letter == '=') {
                    row_index = 3;
                    column_index = 11;
                }
                if (letter == '-') {
                    row_index = 3;
                    column_index = 12;
                }
                if (letter == '?') {
                    row_index = 3;
                    column_index = 13;
                }
                if (letter == '/') {
                    row_index = 3;
                    column_index = 14;
                }
                if (letter == '\\') {
                    row_index = 3;
                    column_index = 15;
                }
                if (letter == '.') {
                    row_index = 3;
                    column_index = 16;
                }
                if (letter == ',') {
                    row_index = 3;
                    column_index = 17;
                }
                if (letter == '\'') {
                    row_index = 3;
                    column_index = 18;
                }
                if (letter == '`') {
                    row_index = 3;
                    column_index = 18;
                }
                if (letter == '\x91') {    // left single quotation mark
                    row_index = 3;
                    column_index = 18;
                }
                if (letter == '\x92') {    // right single quotation mark
                    row_index = 3;
                    column_index = 18;
                }
                if (letter == ':') {
                    row_index = 3;
                    column_index = 19;
                }
                if (letter == ';') {
                    row_index = 3;
                    column_index = 20;
                }
                if (letter == '\x85') {    // horizontal ellipsis
                    row_index = 3;
                    column_index = 21;
                }

                if (letter == '\xE0') {    // a grave
                    row_index = 2;
                    column_index = 10;
                }
                if (letter == '\xE1') {    // a acute
                    row_index = 2;
                    column_index = 11;
                }
                if (letter == '\xE2') {    // a circumflex
                    row_index = 2;
                    column_index = 12;
                }
                if (letter == '\xE9') {    // e acute
                    row_index = 2;
                    column_index = 13;
                }
                if (letter == '\xE8') {    // e grave
                    row_index = 2;
                    column_index = 14;
                }
                if (letter == '\xEA') {    // e circumflex
                    row_index = 2;
                    column_index = 15;
                }
                if (letter == '\xEC') {    // i grave
                    row_index = 2;
                    column_index = 16;
                }
                if (letter == '\xED') {    // i acute
                    row_index = 2;
                    column_index = 17;
                }
                if (letter == '\xEE') {    // i circumflex
                    row_index = 2;
                    column_index = 18;
                }
                if (letter == '\xF4') {    // o circumflex
                    row_index = 2;
                    column_index = 19;
                }
                if (letter == '\xF9') {    // u grave
                    row_index = 2;
                    column_index = 20;
                }
                if (letter == '\xE7') {    // c cedilla
                    row_index = 2;
                    column_index = 21;
                }
                if (letter == '\xEB') {    // e diaeresis
                    row_index = 2;
                    column_index = 22;
                }
                if (letter == '\xFC') {    // u diaeresis
                    row_index = 2;
                    column_index = 23;
                }
                if (letter == '\xF6') {    // o diaeresis
                    row_index = 2;
                    column_index = 24;
                }
                if (letter == '\xEF') {    // i diaeresis
                    row_index = 2;
                    column_index = 25;
                }
                if (letter == '\xFF') {    // y diaeresis
                    row_index = 3;
                    column_index = 22;
                }
                if (letter == '\x9C') {    // the ligature oe
                    row_index = 3;
                    column_index = 23;
                }
                if (letter == '\xE6') {    // ae
                    row_index = 3;
                    column_index = 24;
                }
                if (letter == '\xB0') {    // degree sign
                    row_index = 3;
                    column_index = 25;
                }
                if (letter == '\x80') {    // euro sign
                    row_index = 4;
                    column_index = 0;
                }
                if (letter == '\xFA') {    // u acute
                    row_index = 4;
                    column_index = 1;
                }
                if (letter == '\xF3') {    // o acute
                    row_index = 4;
                    column_index = 2;
                }
                if (letter == '\xF2') {    // o grave
                    row_index = 4;
                    column_index = 3;
                }
                if (letter == '\xFB') {    // u circumflex
                    column_index = row_index = 4;
                }
                if (letter == '\xAC') {    // not sign
                    row_index = 4;
                    column_index = 6;
                }
                if (letter == '\xAE') {    // registered sign
                    row_index = 4;
                    column_index = 7;
                }
                if (letter == '\xE4') {    // a diaeresis
                    row_index = 4;
                    column_index = 9;
                }
                if (letter == '\xDF') {    // latin small letter sharp s
                    row_index = 4;
                    column_index = 11;
                }
                if (letter == '\xD6') {    // O diaeresis
                    row_index = 4;
                    column_index = 12;
                }
                if (letter == '\xC4') {    // A diaeresis
                    row_index = 4;
                    column_index = 13;
                }
                if (letter == '\xDC') {    // U diaeresis
                    row_index = 4;
                    column_index = 14;
                }
            }
        }
    }

    u0 = column_index * 19;
    u1 = u0 + 19 - x_width[row_index][column_index];

    v0 = row_index * 22 + 2;
    if (letter == '?' || letter == '-' || letter == '/') {
        v1 = v0 + 20;
    } else {
        v1 = v0 + 22;
    }

    if (colour) {
        if (colour == 0x80494848 || colour == 0x8020C0BF || colour == 0x8080807F) {
            SS_NuRndrRectUV2di(pos_x, pos_y, (u1 - u0) * scale, (v1 - v0) * scale * 0.5f, u0 / 512.0f, v0 / 128.0f,
                    u1 / 512.0f, v1 / 128.0f, colour, materials[MAT_FONT]);
        } else {
            FONT_store_letter(pos_x, pos_y, (u1 - u0) * scale, (v1 - v0) * scale * 0.5f, u0 / 512.0f, v0 / 128.0f,
                    u1 / 512.0f, v1 / 128.0f, colour, materials[MAT_FONT]);
        }
    }

    return (u1 - u0) * scale;
}

/*
================
FONT_WriteStringCol

Writes a text and returns the width of its last line. A line break begins a new line below. A colour of 0 only
measures.
================
*/
int FONT_WriteStringCol(char *letters, int scale, int pos_x, int pos_y, NUCOLOUR32 colour)
{
    int new_pos_x;
    int i;
    int temp;

    new_pos_x = pos_x;
    i = 0;
    while (letters[i]) {
        if (letters[i] != '\n') {
            temp = FONT_WriteLetter(letters[i], scale, new_pos_x, pos_y, colour);
            new_pos_x += temp;
        } else {
            new_pos_x = pos_x;
            pos_y += scale * 18;
        }
        i++;
    }
    return new_pos_x - pos_x;
}

/*
================
FONT_WriteStringFlash

Writes a text and returns its width. pos_x is its left edge, its right edge or its middle, as justify says.
================
*/
int FONT_WriteStringFlash(char *letters, int scale, int pos_x, int pos_y, NUCOLOUR32 colour, int justify)
{
    int length_of_string;

    length_of_string = FONT_WriteStringCol(letters, scale, pos_x, pos_y, 0);

    if (justify == LEFT_JUSTIFY) {
        return FONT_WriteStringCol(letters, scale, pos_x, pos_y, colour);
    }
    if (justify == CENTRE) {
        return FONT_WriteStringCol(letters, scale, pos_x - length_of_string / 2, pos_y, colour);
    }
    if (justify == RIGHT_JUSTIFY) {
        return FONT_WriteStringCol(letters, scale, pos_x - length_of_string, pos_y, colour);
    }
    return 0;
}

/*
================
FONT_WriteStringNumberFlash

Writes a text with a number directly behind it. pos_x is the left edge, the right edge or the middle of the
two together, as justify says.
================
*/
void FONT_WriteStringNumberFlash(char *letters, int number, int scale, int pos_x, int pos_y, NUCOLOUR32 colour,
        int justify)
{
    int length_of_string;
    int length_of_number;
    int total_length;

    length_of_string = FONT_WriteStringFlash(letters, scale, pos_x, pos_y, 0, justify);
    length_of_number = FONT_WriteNumberFlash(number, scale, pos_x, pos_y, 0, justify);
    total_length = length_of_string + length_of_number;

    if (justify == LEFT_JUSTIFY) {
        FONT_WriteStringFlash(letters, scale, pos_x, pos_y, colour, justify);

        FONT_WriteNumberFlash(number, scale, pos_x + length_of_string, pos_y, colour, justify);
    }

    if (justify == CENTRE) {
        FONT_WriteStringFlash(letters, scale, pos_x - total_length / 2, pos_y, colour, LEFT_JUSTIFY);

        FONT_WriteNumberFlash(number, scale, pos_x - total_length / 2 + length_of_string, pos_y, colour, LEFT_JUSTIFY);
    }

    if (justify == RIGHT_JUSTIFY) {
        FONT_WriteStringFlash(letters, scale, pos_x - total_length, pos_y, colour, LEFT_JUSTIFY);

        FONT_WriteNumberFlash(number, scale, pos_x - total_length + length_of_string, pos_y, colour, LEFT_JUSTIFY);
    }
}

/*
================
FONT_WriteQuestion

Writes a text that wraps at spaces and returns its number of lines. width and vertical_space, the height of a
line, are in pixels. With CENTRE pos_x is the middle of each line, otherwise its left edge. No line breaks
before a question mark or an exclamation mark, which stand behind a space in French. The text is changed for a
moment and put right again.
================
*/
int FONT_WriteQuestion(char *letters, int scale, int pos_x, int pos_y, NUCOLOUR32 colour, int justify, short width,
        short vertical_space)
{
    int temp = 0;
    int i = 0;
    int new_pos_x = 0;
    int last_space = 0;
    int start_letter;
    int k;
    int end_of_question;
    int last_line;
    int quest_lines;

    start_letter = 0;
    k = 0;
    end_of_question = 1;
    last_line = 0;
    quest_lines = 0;

    new_pos_x = pos_x;

    while (end_of_question == 1) {
        if (new_pos_x < pos_x + width * 16) {
            // measure until the line is full
            temp = FONT_WriteLetter(letters[i], scale, new_pos_x, pos_y, 0);
            new_pos_x += temp;

            if (letters[i] == ' ') {
                if (letters[i + 1] != '!' && letters[i + 1] != '?') {
                    last_space = i;
                }
            }

            if (letters[i] == '\0') {
                last_line = 1;
                last_space = i - 1;
                new_pos_x = (pos_x + 201) * 16;    // far to the right, so that the line counts as full
            }

            i++;
        } else {
            // write the line up to its last space
            new_pos_x = pos_x;

            if (last_line == 0) {
                if (justify != CENTRE) {
                    for (k = start_letter; k < last_space; k++) {
                        temp = FONT_WriteLetter(letters[k], scale, new_pos_x, pos_y, colour);
                        new_pos_x += temp;
                    }
                } else {
                    k = letters[last_space];
                    letters[last_space] = '\0';
                    FONT_WriteStringFlash(&letters[start_letter], scale, pos_x, pos_y, colour, CENTRE);
                    letters[last_space] = k;
                }
            }

            if (last_line == 1) {
                end_of_question = 0;

                if (justify != CENTRE) {
                    for (k = start_letter; k <= last_space; k++) {
                        temp = FONT_WriteLetter(letters[k], scale, new_pos_x, pos_y, colour);
                        new_pos_x += temp;
                    }
                } else {
                    k = letters[last_space + 1];
                    letters[last_space + 1] = '\0';
                    FONT_WriteStringFlash(&letters[start_letter], scale, new_pos_x, pos_y, colour, CENTRE);
                    letters[last_space + 1] = k;
                }
            }

            start_letter = last_space + 1;
            i = last_space + 1;
            new_pos_x = pos_x;
            pos_y += vertical_space * 16;
            quest_lines++;
        }
    }

    return quest_lines;
}

/*
================
FONT_WriteNumberFlash

Writes a number with commas behind the millions and the thousands, and returns its width. For numbers below
1000000000.
================
*/
int FONT_WriteNumberFlash(int number, int scale, int pos_x, int pos_y, NUCOLOUR32 colour, int justify)
{
    char temp_string[20];
    int string_position = 0;
    int sp2 = 0;
    int numchk = 100000000;

    if (number < 0) {
        temp_string[string_position++] = '-';
        number = -number;
        sp2 = 1;
    }

    while (numchk >= 2) {
        if (number >= numchk || string_position > sp2) {
            temp_string[string_position] = number / numchk + '0';
            number %= numchk;
            string_position++;
            if (numchk == 1000 || numchk == 1000000) {
                temp_string[string_position] = ',';
                string_position++;
            }
        }
        numchk /= 10;
    }
    temp_string[string_position] = number + '0';
    string_position++;
    temp_string[string_position] = '\0';

    return FONT_WriteStringFlash(temp_string, scale, pos_x, pos_y, colour, justify);
}

// the ends of the names of the text files, first letter lowest: eng, fra, ger
int lang_exts[] = { 0x676E65, 0x617266, 0x726567 };

/*
================
FONT_load_language_file

Loads the texts of the current language from langs\text.eng, .fra or .ger, one per line, and lets text_ptrs
point to them. A line with nothing but ! is an empty text. Spaces at the end of a line are left out.
================
*/
void FONT_load_language_file(void)
{
    int fs;
    int c;
    int i;
    int j;
    int k;
    int l;
    int ext;
    char fname[15] = "langs\\text.abc";

    ext = lang_exts[language];
    fname[11] = ext;
    fname[12] = ext >> 8;
    fname[13] = ext >> 16;

    fs = NuFileSize(fname);
    all_text = NuMemAllocFn((fs + 256 + 2048 + 2047) & 0xFFFFF800, "code/font.c", 587);
    NuFileLoadBuffer(fname, all_text + 256, fs + 2048);

    // a line break of two characters becomes a space and one break
    for (i = 256; i < fs + 256; i++) {
        if ((all_text[i] == '\r' && all_text[i + 1] == '\n') || (all_text[i] == '\n' && all_text[i + 1] == '\r')) {
            all_text[i] = ' ';
            all_text[i + 1] = '\r';
        }
    }

    c = 0;
    for (i = 256; i < fs + 256; i++) {
        if (all_text[i] == '\r' || all_text[i] == '\n') {
            c++;
        }
    }
    text_ptrs = NuMemAllocFn(c * sizeof(text_ptr_struct), "code/font.c", 604);

    // the texts move to the start of the buffer, one behind the other
    i = 256;
    j = 0;
    k = 0;
    for (l = 0; j < c; l++) {
        text_ptrs[l].ptr = &all_text[k];
        while (all_text[i] != '\r' && all_text[i] != '\n') {
            all_text[k] = all_text[i++];
            k++;
        }
        while (all_text[k - 1] == ' ') {
            k--;
        }
        while (all_text[i] == '\r' || all_text[i] == '\n') {
            i++;
            j++;
        }
        all_text[k++] = '\0';
        if (text_ptrs[l].ptr[0] == '!' && text_ptrs[l].ptr[1] == '\0') {
            text_ptrs[l].ptr[0] = '\0';
        }
    }
}
