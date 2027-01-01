#ifndef HYDROGEN_PACKAGE_MANAGER_H
#define HYDROGEN_PACKAGE_MANAGER_H

#include "types.h"

void pm_init(void);
void pm_update(bool is_admin);
void pm_upgrade(bool is_admin);
void pm_install(const char *app_name, bool is_admin);
void pm_delete(const char *app_name, bool is_admin);
void pm_search(const char *term, bool is_admin);
void pm_info(const char *app_name);
void pm_list_installed(void);
bool pm_is_installed(const char *app_name);
const char *pm_installed_version(const char *app_name);

#endif /* HYDROGEN_PACKAGE_MANAGER_H */
