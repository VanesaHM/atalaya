#ifndef ATALAYA_TEXT_H
#define ATALAYA_TEXT_H

/* Convierte text a un entero positivo (> 0 y <= max).
 * Devuelve -1 si hay signo, basura, desborde o el valor queda fuera de rango. */
int text_parse_positive(const char *text, unsigned long max, unsigned long *out);

/* Reemplaza los caracteres de control por '?' para mostrar o registrar
 * un nombre de proceso sin que altere la terminal ni el registro. */
void text_sanitize(char *text);

#endif
