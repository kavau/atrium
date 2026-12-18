#pragma once

/*
 * xdg_env.h - locate Wayland session directories via $XDG_DATA_DIRS
 */

/* Collect the 'wayland-sessions' subdirectory of each $XDG_DATA_DIRS entry,
plus the /usr/local/share and /usr/share fallbacks. Missing, duplicate and
relative entries are skipped. Returns a NULL-terminated list, or NULL on
allocation failure. */
char **xdg_env_get_session_dirs(void);

/* Free a list returned by xdg_env_get_session_dirs(). NULL is a no-op. */
void xdg_env_free_session_dirs(char **dirs);
