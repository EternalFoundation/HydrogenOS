#include "repository.h"
#include "repo_builtin_pkgs.h"
#include "kernel_info.h"
#include "string.h"
#include "network/e1000.h"

/*
 * Catalogo local sincronizado 1:1 com o repositorio oficial:
 * https://github.com/EternalFoundation/HydrogenOS-Progams-Repository
 * (mantem exatamente 'Progams', sem o segundo 'r').
 * Cada entrada aponta para seu pacote binario .Hypr v1 real em cache local.
 */
static const repo_pkg_entry_t local_catalog[] = {
    {
        "sysinfo",
        "Hydrogen System Information",
        "1.0.0",
        "x86_64",
        "System information utility for HydrogenOS",
        "Eternal Foundation",
        NULL,
        "programs/sysinfo/sysinfo.Hypr",
        builtin_pkg_sysinfo_hypr,
        sizeof(builtin_pkg_sysinfo_hypr)
    },
    {
        "calculator",
        "Hydrogen Calculator",
        "1.0.0",
        "x86_64",
        "Simple integer calculator for the terminal shell",
        "Eternal Foundation",
        NULL,
        "programs/calculator/calculator.Hypr",
        builtin_pkg_calculator_hypr,
        sizeof(builtin_pkg_calculator_hypr)
    },
    {
        "clock",
        "Hydrogen System Clock",
        "1.0.0",
        "x86_64",
        "Displays BIOS RTC date/time and PIT uptime",
        "Eternal Foundation",
        NULL,
        "programs/clock/clock.Hypr",
        builtin_pkg_clock_hypr,
        sizeof(builtin_pkg_clock_hypr)
    },
    {
        "vboxcheck",
        "VirtualBox Diagnostics",
        "1.0.0",
        "x86_64",
        "Reports VirtualBox CPUID, PCI devices and E1000 status",
        "Eternal Foundation",
        "sysinfo",
        "programs/vboxcheck/vboxcheck.Hypr",
        builtin_pkg_vboxcheck_hypr,
        sizeof(builtin_pkg_vboxcheck_hypr)
    },
};

static const size_t CATALOG_SIZE = sizeof(local_catalog) / sizeof(local_catalog[0]);

const char *repo_get_url(void) {
    return OFFICIAL_REPO_URL;
}

size_t repo_package_count(void) {
    return CATALOG_SIZE;
}

const repo_pkg_entry_t *repo_get_package(size_t idx) {
    if (idx >= CATALOG_SIZE) return NULL;
    return &local_catalog[idx];
}

const repo_pkg_entry_t *repo_find_package(const char *name) {
    if (!name) return NULL;
    for (size_t i = 0; i < CATALOG_SIZE; i++) {
        if (kstrcmp(local_catalog[i].name, name) == 0) {
            return &local_catalog[i];
        }
    }
    return NULL;
}

bool repo_sync_remote(void) {
    /*
     * Ainda nao ha pilha TCP/IP + DNS + HTTPS/TLS 1.3 completa no ZeroKernel 0.1.0.
     * Retorna false honestamente para que `sudo event update` preserve o catalogo local
     * sem simular downloads falsos.
     */
    (void)e1000_is_ready();
    return false;
}
