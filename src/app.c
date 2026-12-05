/*
 * app.c - logica de la prueba: mapeo de teclas, tactil y dibujo en 2 bpp.
 * No toca hardware: la usan tanto la Dana (main.c) como el simulador
 * (tools/preview.c).
 */
#include "app.h"
#include "assets.h"

/* Mapeo de teclas, codigos fisicos de la Dana (bios/dana_keymap.h de EmuTOS).
 * Esquema de MAME para Game Boy (flechas, Ctrl izq. = B, Alt izq. = A,
 * 1 = Start, 5 = Select) mas una alternativa comoda (Z, X, Enter, Shift der.). */
static const struct { uint8_t scan, button; } keymap[] = {
    {0x71, BTN_RIGHT}, {0x72, BTN_LEFT}, {0x70, BTN_UP}, {0x12, BTN_DOWN},
    {0x7b, BTN_B},      /* Ctrl izquierdo (MAME: Button 1 = B) */
    {0x46, BTN_A},      /* Alt izquierdo  (MAME: Button 2 = A) */
    {0x5b, BTN_START},  /* 1 (MAME: P1 Start) */
    {0x4a, BTN_SELECT}, /* 5 (MAME: P1 Select) */
    {0x6b, BTN_B},      /* Z */
    {0x6c, BTN_A},      /* X */
    {0x2e, BTN_START},  /* Enter */
    {0x69, BTN_SELECT}, /* Shift derecho */
};

#define DEADZONE 10

static int iabs(int v) { return v < 0 ? -v : v; }

static uint8_t touch_buttons(const hw_input *in)
{
    int dx, dy;
    uint8_t b = 0;
    if (!in->touching)
        return 0;
    dx = in->tx - DPAD_CX;
    dy = in->ty - DPAD_CY;
    if (iabs(dx) <= DPAD_R && iabs(dy) <= DPAD_R) {
        /* Esquinas del cuadrado = diagonales; el centro no pulsa nada. */
        if (dx > DEADZONE) b |= BTN_RIGHT;
        if (dx < -DEADZONE) b |= BTN_LEFT;
        if (dy > DEADZONE) b |= BTN_DOWN;
        if (dy < -DEADZONE) b |= BTN_UP;
        return b;
    }
    dx = in->tx - BTN_A_CX; dy = in->ty - BTN_A_CY;
    if (dx * dx + dy * dy <= (BTN_R + 4) * (BTN_R + 4)) return BTN_A;
    dx = in->tx - BTN_B_CX; dy = in->ty - BTN_B_CY;
    if (dx * dx + dy * dy <= (BTN_R + 4) * (BTN_R + 4)) return BTN_B;
    return 0;
}

uint8_t app_buttons(const hw_input *in)
{
    uint8_t b = touch_buttons(in);
    unsigned i, k;
    for (i = 0; i < 8; i++)
        for (k = 0; k < sizeof keymap / sizeof keymap[0]; k++)
            if (in->keys[i] && in->keys[i] == keymap[k].scan)
                b |= keymap[k].button;
    return b;
}

/* ---- Dibujo en 2 bpp: 4 pixeles por byte, el de la izquierda en bits 7-6. */

static void pset(uint8_t *fb, int x, int y, uint8_t c)
{
    uint8_t *p = fb + y * FB_STRIDE + (x >> 2);
    int sh = 6 - ((x & 3) << 1);
    *p = (uint8_t)((*p & ~(3 << sh)) | (c << sh));
}

static uint8_t pget(const uint8_t *img, int x, int y)
{
    return (img[y * FB_STRIDE + (x >> 2)] >> (6 - ((x & 3) << 1))) & 3;
}

static void copy_rect(uint8_t *fb, const uint8_t *src, const rect *r)
{
    int x, y;
    for (y = r->y; y < r->y + r->h; y++)
        for (x = r->x; x < r->x + r->w; x++)
            pset(fb, x, y, pget(src, x, y));
}

static void fill(uint8_t *fb, int x0, int y0, int w, int h, uint8_t c)
{
    int x, y;
    for (y = y0; y < y0 + h; y++)
        for (x = x0; x < x0 + w; x++)
            pset(fb, x, y, c);
}

/* Fuente propia de 3x5: 0-9, X, Y, '-', F, P, S, '.', ' '. */
static const uint16_t font3x5[18] = {
    075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717,
    055255, 055222, 000700, 074644, 075744, 074717, 000002, 000000,
};

static void draw_char(uint8_t *fb, int x, int y, int ch, uint8_t c)
{
    int r, col;
    uint16_t g = font3x5[ch];
    for (r = 0; r < 5; r++)
        for (col = 0; col < 3; col++)
            if (g & (1 << (14 - r * 3 - col)))
                fill(fb, x + col * 2, y + r * 2, 2, 2, c);  /* a doble tamano */
}

static void draw_num(uint8_t *fb, int x, int y, int v, int valid)
{
    int d;
    for (d = 2; d >= 0; d--) {
        draw_char(fb, x + d * 8, y, valid ? v % 10 : 12, 3);
        v /= 10;
    }
}

/* ---- Estado de la prueba */

static uint8_t prev_buttons = 0xff;
static int block_x, block_y;
static hw_input prev_in;
#define BLOCK 10

static void redraw_play(uint8_t *fb, const hw_input *in, uint8_t b)
{
    int y;
    /* Restaurar el campo por bytes: PLAY_X es multiplo de 4. */
    for (y = PLAY_Y; y < PLAY_Y + PLAY_H; y++) {
        const uint8_t *s = bg_normal + y * FB_STRIDE + PLAY_X / 4;
        uint8_t *d = fb + y * FB_STRIDE + PLAY_X / 4;
        int i;
        for (i = 0; i < PLAY_W / 4; i++) d[i] = s[i];
    }
    /* Bloque: negro; gris oscuro mientras A o B estan pulsados. */
    fill(fb, PLAY_X + block_x, PLAY_Y + block_y, BLOCK, BLOCK, (b & (BTN_A | BTN_B)) ? 2 : 3);
    /* Lectura del tactil: X e Y en pixeles de pantalla, "---" sin contacto. */
    draw_char(fb, PLAY_X + 4, PLAY_Y + 4, 10, 3);
    draw_num(fb, PLAY_X + 14, PLAY_Y + 4, in->tx, in->touching);
    draw_char(fb, PLAY_X + 46, PLAY_Y + 4, 11, 3);
    draw_num(fb, PLAY_X + 56, PLAY_Y + 4, in->ty, in->touching);
    /* Marca del lapiz si cae dentro del campo. */
    if (in->touching && in->tx >= PLAY_X + 2 && in->tx < PLAY_X + PLAY_W - 2 &&
        in->ty >= PLAY_Y + 2 && in->ty < PLAY_Y + PLAY_H - 2) {
        fill(fb, in->tx - 2, in->ty, 5, 1, 0);
        fill(fb, in->tx, in->ty - 2, 1, 5, 0);
    }
}

void app_init(uint8_t *fb)
{
    unsigned i;
    for (i = 0; i < FB_SIZE; i++) fb[i] = bg_normal[i];
    block_x = (PLAY_W - BLOCK) / 2;
    block_y = (PLAY_H - BLOCK) / 2 + 6;
    prev_buttons = 0xff;
}

void app_step(uint8_t *fb, const hw_input *in)
{
    uint8_t b = app_buttons(in);
    uint8_t changed = b ^ prev_buttons;
    int moved = 0, r;
    static const uint8_t reg_button[REG_COUNT] = {
        BTN_RIGHT, BTN_LEFT, BTN_UP, BTN_DOWN, BTN_A, BTN_B, BTN_SELECT, BTN_START };

    for (r = 0; r < REG_COUNT; r++)
        if (changed & reg_button[r])
            copy_rect(fb, (b & reg_button[r]) ? bg_pressed : bg_normal, &regions[r]);
    if (changed & BTN_B) copy_rect(fb, (b & BTN_B) ? bg_pressed : bg_normal, &indicators_ab[0]);
    if (changed & BTN_A) copy_rect(fb, (b & BTN_A) ? bg_pressed : bg_normal, &indicators_ab[1]);

    /* La cruz mueve el bloque 2 px por cuadro; Start lo devuelve al centro. */
    if ((b & BTN_RIGHT) && block_x < PLAY_W - BLOCK) { block_x += 2; moved = 1; }
    if ((b & BTN_LEFT) && block_x > 0) { block_x -= 2; moved = 1; }
    if ((b & BTN_DOWN) && block_y < PLAY_H - BLOCK) { block_y += 2; moved = 1; }
    if ((b & BTN_UP) && block_y > 16) { block_y -= 2; moved = 1; }
    if ((changed & b & BTN_START)) {
        block_x = (PLAY_W - BLOCK) / 2; block_y = (PLAY_H - BLOCK) / 2 + 6; moved = 1;
    }
    if (block_x > PLAY_W - BLOCK) block_x = PLAY_W - BLOCK;
    if (block_y > PLAY_H - BLOCK) block_y = PLAY_H - BLOCK;

    if (moved || changed || in->touching != prev_in.touching ||
        (in->touching && (in->tx != prev_in.tx || in->ty != prev_in.ty)))
        redraw_play(fb, in, b);

    prev_buttons = b;
    prev_in = *in;
}

/* ---- Usado por el emulador (main.c) */

void app_show_buttons(uint8_t *fb, uint8_t b, uint8_t prev)
{
    uint8_t changed = b ^ prev;
    int r;
    static const uint8_t reg_button[REG_COUNT] = {
        BTN_RIGHT, BTN_LEFT, BTN_UP, BTN_DOWN, BTN_A, BTN_B, BTN_SELECT, BTN_START };
    /* SELECT y START estan dentro de la imagen Game Boy: no se resaltan. */
    for (r = 0; r < REG_COUNT; r++)
        if ((changed & reg_button[r]) && r != REG_SELECT && r != REG_START)
            copy_rect(fb, (b & reg_button[r]) ? bg_pressed : bg_normal, &regions[r]);
}

/* Texto con la fuente de 3x5 a doble tamano (8 px por caracter), sobre
 * fondo blanco. Caracteres validos: 0-9 X Y - F P S . y espacio. */
void app_draw_text(uint8_t *fb, int x, int y, const char *s)
{
    for (; *s; s++, x += 8) {
        int ch;
        switch (*s) {
        case 'X': ch = 10; break;
        case 'Y': ch = 11; break;
        case '-': ch = 12; break;
        case 'F': ch = 13; break;
        case 'P': ch = 14; break;
        case 'S': ch = 15; break;
        case '.': ch = 16; break;
        default: ch = (*s >= '0' && *s <= '9') ? *s - '0' : 17;
        }
        fill(fb, x, y, 8, 10, 0);
        draw_char(fb, x, y, ch, 3);
    }
}
