
#include <stdint.h>
#include "../../sdk/sdk.h"

/* =========================================================
   CONFIGURATION
   ========================================================= */

#define UI_BG       0x10A2
#define UI_TEXT     0xEF1E
#define UI_ACCENT   0xB5BC

#define FP_SCALE    1000
#define FP_LIMIT    1000000L

#define EXPR_MAX    64

static char expr[EXPR_MAX];
static int expr_len;

static char result_text[32] = "0";
static int has_result;

/* =========================================================
   FIXED-POINT ARITHMETIC
   ========================================================= */

static int fp_add(int32_t a, int32_t b, int32_t *out)
{
    int32_t r = a + b;

    if (r > FP_LIMIT || r < -FP_LIMIT)
        return 0;

    *out = r;
    return 1;
}

static int fp_sub(int32_t a, int32_t b, int32_t *out)
{
    int32_t r = a - b;

    if (r > FP_LIMIT || r < -FP_LIMIT)
        return 0;

    *out = r;
    return 1;
}

static int fp_mul(int32_t a, int32_t b, int32_t *out)
{
    int32_t whole = (a / FP_SCALE) * b;
    int32_t fraction = ((a % FP_SCALE) * b) / FP_SCALE;

    int32_t r = whole + fraction;

    if (r > FP_LIMIT || r < -FP_LIMIT)
        return 0;

    *out = r;
    return 1;
}

static int fp_div(int32_t a, int32_t b, int32_t *out)
{
    if (b == 0)
        return 0;

    int32_t r = (a * FP_SCALE) / b;

    if (r > FP_LIMIT || r < -FP_LIMIT)
        return 0;

    *out = r;
    return 1;
}

/* =========================================================
   EXPRESSION PARSER
   ========================================================= */

static const char *parser;
static int parser_error;

static void skip_spaces(void)
{
    while (*parser == ' ')
        parser++;
}

static int32_t parse_expression(void);

static int32_t parse_number(void)
{
    skip_spaces();

    int32_t value = 0;
    int32_t decimal_scale = 100;

    int digits = 0;
    int decimal = 0;
    int decimal_digits = 0;

    while ((*parser >= '0' && *parser <= '9') ||
           *parser == '.') {

        if (*parser == '.') {
            if (decimal) {
                parser_error = 1;
                return 0;
            }

            decimal = 1;
            parser++;
            continue;
        }

        int digit = *parser - '0';

        if (!decimal) {
            if (value > (FP_LIMIT - digit * FP_SCALE) / 10) {
                parser_error = 1;
                return 0;
            }

            value = value * 10 + digit * FP_SCALE;
        } else {
            if (decimal_digits >= 3) {
                parser_error = 1;
                return 0;
            }

            value += digit * decimal_scale;
            decimal_scale /= 10;
            decimal_digits++;
        }

        digits++;
        parser++;
    }

    if (!digits)
        parser_error = 1;

    return value;
}

static int32_t parse_factor(void)
{
    skip_spaces();

    if (*parser == '-') {
        parser++;
        return -parse_factor();
    }

    if (*parser == '+') {
        parser++;
        return parse_factor();
    }

    if (*parser == '(') {
        parser++;

        int32_t value = parse_expression();

        skip_spaces();

        if (*parser != ')')
            parser_error = 1;
        else
            parser++;

        return value;
    }

    return parse_number();
}

static int32_t parse_term(void)
{
    int32_t value = parse_factor();

    while (!parser_error) {
        skip_spaces();

        int32_t rhs;
        int32_t result;

        if (*parser == '*') {
            parser++;
            rhs = parse_factor();

            if (parser_error || !fp_mul(value, rhs, &result)) {
                parser_error = 1;
                return 0;
            }

            value = result;
        }
        else if (*parser == '/') {
            parser++;
            rhs = parse_factor();

            if (parser_error || !fp_div(value, rhs, &result)) {
                parser_error = 1;
                return 0;
            }

            value = result;
        }
        else {
            break;
        }
    }

    return value;
}

static int32_t parse_expression(void)
{
    int32_t value = parse_term();

    while (!parser_error) {
        skip_spaces();

        int32_t rhs;
        int32_t result;

        if (*parser == '+') {
            parser++;
            rhs = parse_term();

            if (parser_error || !fp_add(value, rhs, &result)) {
                parser_error = 1;
                return 0;
            }

            value = result;
        }
        else if (*parser == '-') {
            parser++;
            rhs = parse_term();

            if (parser_error || !fp_sub(value, rhs, &result)) {
                parser_error = 1;
                return 0;
            }

            value = result;
        }
        else {
            break;
        }
    }

    return value;
}

static int32_t evaluate(const char *str, int *error)
{
    parser = str;
    parser_error = 0;

    int32_t result = parse_expression();

    skip_spaces();

    if (*parser != '\0')
        parser_error = 1;

    *error = parser_error;

    return result;
}

/* =========================================================
   RESULT FORMATTING
   ========================================================= */

static void format_result(int32_t value, char *out)
{
    int pos = 0;

    if (value < 0) {
        out[pos++] = '-';
        value = -value;
    }

    int32_t whole = value / FP_SCALE;
    int32_t fraction = value % FP_SCALE;

    char temp[12];
    int count = 0;

    do {
        temp[count++] = '0' + (whole % 10);
        whole /= 10;
    } while (whole && count < 11);

    while (count)
        out[pos++] = temp[--count];

    if (fraction) {
        out[pos++] = '.';

        int divisor = 100;

        while (divisor > 0) {
            out[pos++] = '0' + (fraction / divisor);
            fraction %= divisor;
            divisor /= 10;
        }

        while (pos > 0 && out[pos - 1] == '0')
            pos--;

        if (out[pos - 1] == '.')
            pos--;
    }

    out[pos] = '\0';
}

/* =========================================================
   EXPRESSION EDITING
   ========================================================= */

static void clear_expression(void)
{
    expr_len = 0;
    expr[0] = '\0';

    result_text[0] = '0';
    result_text[1] = '\0';

    has_result = 0;
}

static void append_char(char c)
{
    if (expr_len >= EXPR_MAX - 1)
        return;

    if (has_result)
        clear_expression();

    expr[expr_len++] = c;
    expr[expr_len] = '\0';
}

static void backspace(void)
{
    if (expr_len > 0) {
        expr[--expr_len] = '\0';
        has_result = 0;
    }
}

/* =========================================================
   CALCULATION
   ========================================================= */

static void calculate(void)
{
    if (!expr_len)
        return;

    int error = 0;
    int32_t value = evaluate(expr, &error);

    if (error) {
        result_text[0] = 'E';
        result_text[1] = 'R';
        result_text[2] = 'R';
        result_text[3] = '\0';
    } else {
        format_result(value, result_text);
    }

    has_result = 1;
}

/* =========================================================
   EXPRESSION DISPLAY
   Converts internal '*' to visible 'x'.
   ========================================================= */

static void draw_expression(void)
{
    char display[EXPR_MAX];

    for (int i = 0; i <= expr_len; i++) {
        display[i] = (expr[i] == '*') ? 'x' : expr[i];
    }

    draw_string12(10, 55, display,
                  UI_TEXT, UI_BG, 0, 0);
}

/* =========================================================
   DISPLAY
   ========================================================= */

static void draw_calculator(void)
{
    fb_clear(UI_BG);

    draw_string8(10, 10, "ALTROM / CALCULATOR",
                 UI_ACCENT, UI_BG, 0, 0);

    fb_rect(8, 30, 224, 1, UI_ACCENT);

    draw_expression();

    fb_rect(8, 105, 224, 1, UI_ACCENT);

    draw_string8(10, 120, "RESULT",
                 UI_ACCENT, UI_BG, 0, 0);

    draw_string12(10, 145, result_text,
                  UI_TEXT, UI_BG, 0, 0);

    fb_rect(8, 270, 224, 1, UI_ACCENT);

    draw_string8(10, 285,
                 "OK: EVALUATE  LEFT: EXIT",
                 UI_ACCENT, UI_BG, 0, 0);

    fb_flush();
}

/* =========================================================
   KEYPAD
   ========================================================= */

static int handle_keypad(void)
{
    if (!KP_0) {
        append_char('0');
        return 1;
    }

    if (!KP_1) {
        append_char('1');
        return 1;
    }

    if (!KP_2) {
        append_char('2');
        return 1;
    }

    if (!KP_3) {
        append_char('3');
        return 1;
    }

    if (!KP_4) {
        append_char('4');
        return 1;
    }

    if (!KP_5) {
        append_char('5');
        return 1;
    }

    if (!KP_6) {
        append_char('6');
        return 1;
    }

    if (!KP_7) {
        append_char('7');
        return 1;
    }

    if (!KP_8) {
        append_char('8');
        return 1;
    }

    if (!KP_9) {
        append_char('9');
        return 1;
    }

    if (!KP_STAR) {
        append_char('*');
        return 1;
    }

    if (!KP_HASH) {
        append_char('.');
        return 1;
    }

    if (!KP_CENTER_UP) {
        append_char('+');
        return 1;
    }

    if (!KP_CENTER_DOWN) {
        append_char('-');
        return 1;
    }

    if (!KP_CENTER_RIGHT) {
        append_char('/');
        return 1;
    }

    if (!KP_CENTER_LEFT) {
        backspace();
        return 1;
    }

    if (!KP_OK) {
        calculate();
        return 1;
    }

    return 0;
}

/* =========================================================
   MAIN
   ========================================================= */

void main(void)
{
    clear_expression();

    draw_calculator();

    for (;;) {
        watchdog_feed();

        if (!KP_LEFT)
            break;

        if (handle_keypad()) {
            draw_calculator();
            delay_ms(150);
        }
    }

    jump(ALTROM_RETURN);
}

