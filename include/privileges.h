#ifndef ATALAYA_PRIVILEGES_H
#define ATALAYA_PRIVILEGES_H

/*
 * Si el proceso es root: crea runtime_dir (0755) como propiedad de user
 * y cambia definitivamente a ese usuario sin privilegios.
 * Si no es root no hace nada (modo de desarrollo).
 * Devuelve 0 si todo va bien; -1 y describe el problema en error.
 */
int privileges_drop(const char *user, const char *runtime_dir,
                    char *error, unsigned long error_size);

#endif
