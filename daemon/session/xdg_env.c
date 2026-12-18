#include "daemon/session/xdg_env.h"
#include "lib/log.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static const char *const fallback_dirs[] = {
    "/usr/local/share",
    "/usr/share",
};
#define N_FALLBACK_DIRS (sizeof(fallback_dirs) / sizeof(fallback_dirs[0]))

#define MAX_SESSION_DIRS 64

/* Fill the list only up to here, so the fallbacks always fit. */
#define MAX_ENV_DIRS (MAX_SESSION_DIRS - N_FALLBACK_DIRS)

/* One slot beyond the cap keeps the list NULL-terminated at all times. */
#define DIRS_SLOTS (MAX_SESSION_DIRS + 1)

/* Return true if `path' is a directory, false otherwise */
static bool is_directory(const char *path) {
    struct stat path_stat;

    return !stat(path, &path_stat) && S_ISDIR(path_stat.st_mode);
}

/* Append "<path>/wayland-sessions" to dirs, if it exists and is not already
listed. n counts the entries so far. */
static void append_dir_if_exists(char **dirs, size_t *n, const char *path, size_t len) {
    char *session_dir_path;

    /* Remove trailing "/". */
    while (len > 1 && path[len - 1] == '/')
        len--;
    if (asprintf(&session_dir_path, "%.*s/wayland-sessions", (int)len, path) == -1) {
        log_error("xdg_env: out of memory, skipping %.*s", (int)len, path);
        return;
    }
    for (size_t i = 0; i < *n; i++) {
        if (strcmp(dirs[i], session_dir_path) == 0) {
            log_debug("xdg_env: %s already listed, skipping", session_dir_path);
            free(session_dir_path);
            return;
        }
    }
    if (!is_directory(session_dir_path)) {
        log_debug("xdg_env: %s does not exist, skipping", session_dir_path);
        free(session_dir_path);
        return;
    }
    assert(*n < MAX_SESSION_DIRS); /* callers stop early, see MAX_ENV_DIRS */
    dirs[(*n)++] = session_dir_path;
}

char **xdg_env_get_session_dirs(void) {
    char      **dirs = calloc(DIRS_SLOTS, sizeof(*dirs));
    const char *env_dirs;
    size_t      n = 0;

    if (dirs == NULL) {
        log_error("xdg_env: out of memory");
        return NULL;
    }
    env_dirs = getenv("XDG_DATA_DIRS");
    for (const char *p = env_dirs; p && *p;) {
        size_t len = strcspn(p, ":");
        if (n >= MAX_ENV_DIRS) {
            log_warn("xdg_env: more than %zu session directories in XDG_DATA_DIRS, ignoring "
                     "the rest",
                     MAX_ENV_DIRS);
            break;
        }
        /* Relative entries should be ignored according to the XDG Base Directory spec. */
        if (len > 0 && *p != '/')
            log_debug("xdg_env: ignoring relative entry '%.*s'", (int)len, p);
        else if (len > 0)
            append_dir_if_exists(dirs, &n, p, len);
        p += len;
        if (*p == ':')
            p++;
    }
    for (size_t i = 0; i < N_FALLBACK_DIRS; i++)
        append_dir_if_exists(dirs, &n, fallback_dirs[i], strlen(fallback_dirs[i]));
    return dirs;
}

void xdg_env_free_session_dirs(char **dirs) {
    if (dirs == NULL)
        return;
    for (size_t i = 0; dirs[i] != NULL; ++i)
        free(dirs[i]);
    free(dirs);
}
