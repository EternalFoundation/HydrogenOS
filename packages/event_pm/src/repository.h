#ifndef HYDROGEN_REPOSITORY_H
#define HYDROGEN_REPOSITORY_H

#include "types.h"

typedef struct {
    const char    *name;
    const char    *display_name;
    const char    *version;
    const char    *architecture;
    const char    *description;
    const char    *author;
    const char    *dependency; /* NULL se nao houver */
    const char    *download_path;
    const uint8_t *pkg_data;   /* container binario .Hypr v1 no cache local */
    size_t         pkg_size;
} repo_pkg_entry_t;

const char             *repo_get_url(void);
size_t                  repo_package_count(void);
const repo_pkg_entry_t *repo_get_package(size_t idx);
const repo_pkg_entry_t *repo_find_package(const char *name);
bool                    repo_sync_remote(void);

#endif /* HYDROGEN_REPOSITORY_H */
