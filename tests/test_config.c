#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "config.h"

#define VALID "cpu_percent=80\nmemory_kb=500000\n" \
              "required_samples=3\ncooldown_seconds=60\n"

/* Escribe text en un archivo temporal y lo carga con config_load. */
static int load_text(const char *text, Thresholds *out, char *error)
{
    char path[] = "/tmp/atalaya_test_XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    assert(write(fd, text, strlen(text)) == (ssize_t)strlen(text));
    close(fd);
    int result = config_load(path, out, error, 64);
    unlink(path);
    return result;
}

int main(void)
{
    Thresholds limits = {0};
    char error[64];

    assert(load_text("# comentario\n\n" VALID, &limits, error) == 0);
    assert(limits.cpu_percent == 80.0 && limits.memory_kb == 500000);
    assert(limits.required_samples == 3 && limits.cooldown_seconds == 60);

    assert(load_text("cpu_percent=80\n", &limits, error) == -1);
    assert(strstr(error, "falta la clave memory_kb") != NULL);
    assert(limits.cpu_percent == 80.0); /* un fallo no modifica out */

    assert(load_text(VALID "basura\n", &limits, error) == -1);
    assert(strcmp(error, "línea 5 inválida") == 0);
    assert(load_text(VALID "clave_rara=1\n", &limits, error) == -1);
    assert(load_text("cpu_percent=0\n", &limits, error) == -1);
    assert(load_text("cpu_percent=-5\n", &limits, error) == -1);
    assert(load_text("cpu_percent=8x\n", &limits, error) == -1);

    assert(config_load("no-existe", &limits, error, sizeof error) == -1);
    puts("test_config: OK");
    return 0;
}
