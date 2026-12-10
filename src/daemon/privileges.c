#include "privileges.h"

#include <errno.h>
#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int fail(char *error, unsigned long size, const char *step)
{
    snprintf(error, size, "%s: %s", step, strerror(errno));
    return -1;
}

static int prepare_runtime_dir(const char *path, const struct passwd *account)
{
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        return -1;
    }
    return chown(path, account->pw_uid, account->pw_gid);
}

int privileges_drop(const char *user, const char *runtime_dir,
                    char *error, unsigned long error_size)
{
    if (geteuid() != 0) {
        return 0;
    }
    errno = 0;
    const struct passwd *account = getpwnam(user);
    if (account == NULL) {
        if (errno == 0) {
            errno = ENOENT;
        }
        return fail(error, error_size, user);
    }
    if (prepare_runtime_dir(runtime_dir, account) != 0) {
        return fail(error, error_size, runtime_dir);
    }
    /* Orden obligatorio: grupos y GID antes de soltar el UID. */
    if (setgroups(0, NULL) != 0 || setgid(account->pw_gid) != 0 ||
        setuid(account->pw_uid) != 0) {
        return fail(error, error_size, "cambiar de usuario");
    }
    if (setuid(0) == 0) { /* comprobar que no se puede volver a root */
        errno = EPERM;
        return fail(error, error_size, "seguir siendo root");
    }
    return 0;
}
