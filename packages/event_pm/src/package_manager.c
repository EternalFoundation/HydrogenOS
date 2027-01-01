#include "package_manager.h"
#include "repository.h"
#include "hypr.h"
#include "kernel_info.h"
#include "crypto/sha256.h"
#include "crypto/signature.h"
#include "vfs.h"
#include "drivers.h"
#include "string.h"
#include "network/e1000.h"

#define MAX_INSTALLED 16

typedef struct {
    bool   used;
    char   name[32];
    char   version[16];
    char   dependency[32];
    char   author[32];
    char   description[80];
    size_t size_bytes;
    char   payload_sha256_hex[65];
    char   package_sha256_hex[65];
} installed_pkg_t;

static installed_pkg_t installed[MAX_INSTALLED];

static char to_lower_ascii(char c) {
    if (c >= 'A' && c <= 'Z') return (char)(c + 32);
    return c;
}

static bool contains_ci(const char *haystack, const char *needle) {
    if (!haystack || !needle) return false;
    if (needle[0] == '\0') return true;
    for (size_t i = 0; haystack[i]; i++) {
        size_t j = 0;
        while (needle[j] && haystack[i + j] &&
               to_lower_ascii(haystack[i + j]) == to_lower_ascii(needle[j])) {
            j++;
        }
        if (needle[j] == '\0') return true;
    }
    return false;
}

static int find_installed(const char *name) {
    if (!name) return -1;
    for (int i = 0; i < MAX_INSTALLED; i++) {
        if (installed[i].used && kstrcmp(installed[i].name, name) == 0) return i;
    }
    return -1;
}

static int alloc_slot(void) {
    for (int i = 0; i < MAX_INSTALLED; i++) {
        if (!installed[i].used) return i;
    }
    return -1;
}

static bool require_admin(const char *cmd_name, bool is_admin) {
    if (!is_admin) {
        vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
        kprint("[NEGADO] 'event "); kprint(cmd_name);
        kprint("' exige privilegio de administrador (sudo).\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        kprint("Aviso: em Ring 0 o 'sudo' e uma barreira logica do shell.\n");
        return false;
    }
    return true;
}

static void record_installed(
    const char *name,
    const char *version,
    const char *dep,
    const char *author,
    const char *desc,
    size_t size_bytes,
    const char *payload_hex,
    const char *package_hex
) {
    int idx = find_installed(name);
    if (idx < 0) idx = alloc_slot();
    if (idx < 0) return;

    installed[idx].used = true;
    kstrncpy(installed[idx].name, name, sizeof(installed[idx].name) - 1);
    installed[idx].name[sizeof(installed[idx].name) - 1] = '\0';
    kstrncpy(installed[idx].version, version, sizeof(installed[idx].version) - 1);
    installed[idx].version[sizeof(installed[idx].version) - 1] = '\0';
    if (dep && dep[0]) {
        kstrncpy(installed[idx].dependency, dep, sizeof(installed[idx].dependency) - 1);
    } else {
        installed[idx].dependency[0] = '\0';
    }
    installed[idx].dependency[sizeof(installed[idx].dependency) - 1] = '\0';
    kstrncpy(installed[idx].author, author ? author : "", sizeof(installed[idx].author) - 1);
    installed[idx].author[sizeof(installed[idx].author) - 1] = '\0';
    kstrncpy(installed[idx].description, desc ? desc : "", sizeof(installed[idx].description) - 1);
    installed[idx].description[sizeof(installed[idx].description) - 1] = '\0';
    installed[idx].size_bytes = size_bytes;
    kstrncpy(installed[idx].payload_sha256_hex, payload_hex ? payload_hex : "", 64);
    installed[idx].payload_sha256_hex[64] = '\0';
    kstrncpy(installed[idx].package_sha256_hex, package_hex ? package_hex : "", 64);
    installed[idx].package_sha256_hex[64] = '\0';
}

static void print_hex_prefix(const char *hex, size_t n) {
    for (size_t i = 0; i < n && hex[i]; i++) kputc(hex[i]);
    if (kstrlen(hex) > n) kprint("...");
}

void pm_init(void) {
    kmemset(installed, 0, sizeof(installed));

    /* Pre-instala sysinfo validando o pacote real sysinfo.Hypr */
    const repo_pkg_entry_t *sys = repo_find_package("sysinfo");
    if (!sys || !sys->pkg_data || sys->pkg_size == 0) return;

    hypr_manifest_t m;
    if (hypr_validate_buffer(sys->pkg_data, sys->pkg_size, &m) != HYPR_OK) return;

    const hypr_header_t *hdr = (const hypr_header_t *)sys->pkg_data;
    char payload_hex[65];
    char package_hex[65];
    uint8_t pkg_digest[SHA256_DIGEST_SIZE];
    sha256_to_hex(hdr->payload_sha256, payload_hex);
    sha256_compute(sys->pkg_data, sys->pkg_size, pkg_digest);
    sha256_to_hex(pkg_digest, package_hex);

    record_installed(m.name, m.version, m.dependencies, m.author, m.description,
                     sys->pkg_size, payload_hex, package_hex);
}

bool pm_is_installed(const char *app_name) {
    return find_installed(app_name) >= 0;
}

const char *pm_installed_version(const char *app_name) {
    int idx = find_installed(app_name);
    return (idx >= 0) ? installed[idx].version : NULL;
}

void pm_update(bool is_admin) {
    if (!require_admin("update", is_admin)) return;

    kprint("[EVENT] Conectando ao repositorio oficial:\n  ");
    kprint(repo_get_url());
    kprint("\n");

    if (!repo_sync_remote()) {
        vga_set_color(VGA_YELLOW, VGA_BLACK);
        kprint("[AVISO] Falha ao sincronizar via HTTPS/TLS.\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        kprint("  Motivo: ");
        if (!e1000_is_ready()) {
            kprint("interface E1000 nao inicializada.\n");
        } else {
            kprint("pilha TCP/IP + DNS + TLS 1.3 ainda nao concluida no ZeroKernel 0.1.0.\n");
        }
        kprint("  Cache offline .Hypr preservado com ");
        kprint_dec(repo_package_count());
        kprint(" pacote(s) verificado(s).\n");
        return;
    }

    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    kprint("[OK] Catalogo atualizado! Programas disponiveis: ");
    kprint_dec(repo_package_count());
    kprint("\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
}

void pm_upgrade(bool is_admin) {
    if (!require_admin("upgrade", is_admin)) return;

    size_t upgraded = 0;
    size_t checked = 0;
    for (int i = 0; i < MAX_INSTALLED; i++) {
        if (!installed[i].used) continue;
        checked++;
        const repo_pkg_entry_t *repo = repo_find_package(installed[i].name);
        if (!repo) continue;
        if (hypr_compare_versions(installed[i].version, repo->version) < 0) {
            kprint("  Atualizando "); kprint(installed[i].name);
            kprint(": "); kprint(installed[i].version);
            kprint(" -> "); kprint(repo->version); kprint("\n");
            pm_install(repo->name, true);
            upgraded++;
        }
    }

    kprint("[EVENT] Verificados: "); kprint_dec(checked);
    kprint(" | Atualizados: "); kprint_dec(upgraded);
    if (upgraded == 0) kprint(" (todos ja estao na versao mais recente)");
    kprint("\n");
}

void pm_install(const char *app_name, bool is_admin) {
    if (!require_admin("install", is_admin)) return;
    if (!app_name || !app_name[0]) {
        kprint("Uso: sudo event install '<programa>'\n");
        return;
    }
    if (!hypr_is_safe_name(app_name)) {
        vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
        kprint("[ERRO] Nome de pacote invalido/inseguro bloqueado.\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        return;
    }

    const repo_pkg_entry_t *entry = repo_find_package(app_name);
    if (!entry) {
        vga_set_color(VGA_YELLOW, VGA_BLACK);
        kprint("[EVENT] Pacote '"); kprint(app_name);
        kprint("' nao encontrado no catalogo local.\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        kprint("Use: sudo event search '<termo>'\n");
        return;
    }

    const char *inst_ver = pm_installed_version(entry->name);
    if (inst_ver && hypr_compare_versions(inst_ver, entry->version) >= 0) {
        vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
        kprint("[EVENT] '"); kprint(entry->name);
        kprint("' v"); kprint(inst_ver);
        kprint(" ja esta instalado e atualizado.\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        return;
    }

    if (!entry->pkg_data || entry->pkg_size == 0) {
        vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
        kprint("[ERRO] Payload binario .Hypr ausente no cache local.\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        return;
    }

    /* 1. Validacao real do container binario .Hypr v1 (magic, versao, arch, bounds, SHA-256 payload, manifest) */
    hypr_manifest_t m;
    enum hypr_error verr = hypr_validate_buffer(entry->pkg_data, entry->pkg_size, &m);
    if (verr != HYPR_OK) {
        vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
        kprint("[ERRO .Hypr] "); kprint(hypr_error_str(verr)); kprint("\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        return;
    }

    /* 2. Compatibilidade minima com a versao do HydrogenOS */
    if (m.min_hydrogen[0] && hypr_compare_versions(OS_VERSION, m.min_hydrogen) < 0) {
        vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
        kprint("[ERRO] Requer HydrogenOS >= v"); kprint(m.min_hydrogen);
        kprint(" (atual: v" OS_VERSION ").\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        return;
    }

    /* 3. Verificacao de dependencias declaradas no manifest.json */
    const char *dep = m.dependencies[0] ? m.dependencies : entry->dependency;
    if (dep && dep[0] && !pm_is_installed(dep)) {
        vga_set_color(VGA_YELLOW, VGA_BLACK);
        kprint("[DEPENDENCIA AUSENTE] '"); kprint(m.name);
        kprint("' requer '"); kprint(dep);
        kprint("'. Instale antes com: sudo event install '");
        kprint(dep); kprint("'\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        return;
    }

    /* 4. SHA-256 real do payload e do pacote completo + verificacao de assinatura */
    const hypr_header_t *hdr = (const hypr_header_t *)entry->pkg_data;
    uint8_t pkg_digest[SHA256_DIGEST_SIZE];
    char payload_hex[65];
    char package_hex[65];
    sha256_to_hex(hdr->payload_sha256, payload_hex);
    sha256_compute(entry->pkg_data, entry->pkg_size, pkg_digest);
    sha256_to_hex(pkg_digest, package_hex);

    enum sig_status sig = signature_verify_digest(pkg_digest, NULL, 0);

    /* 5. Instalacao no VFS (/apps/<app>) */
    if (vfs_create_app_in_apps(m.name, m.description) < 0) {
        kprint("[ERRO] Espaco insuficiente no VFS para instalar o pacote.\n");
        return;
    }

    /* 6. Registro no banco local de pacotes instalados */
    record_installed(m.name, m.version, dep, m.author, m.description,
                     entry->pkg_size, payload_hex, package_hex);

    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    kprint("[OK] Pacote '"); kprint(m.name);
    kprint("' v"); kprint(m.version);
    kprint(" (.Hypr) validado e instalado em /apps/"); kprint(m.name); kprint("\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    kprint("  Tamanho:         "); kprint_dec(entry->pkg_size); kprint(" bytes\n");
    kprint("  SHA-256 pacote:  "); kprint(package_hex); kprint("\n");
    kprint("  SHA-256 payload: "); kprint(payload_hex); kprint("\n");
    kprint("  Assinatura:      "); kprint(signature_status_str(sig)); kprint("\n");
    kprint("  Aviso: execucao em Ring 0; persistencia em disco pendente.\n");
}

void pm_delete(const char *app_name, bool is_admin) {
    if (!require_admin("delete", is_admin)) return;
    if (!app_name || !app_name[0]) {
        kprint("Uso: sudo event delete '<programa>'\n");
        return;
    }
    if (!hypr_is_safe_name(app_name)) {
        kprint("[ERRO] Nome invalido.\n");
        return;
    }

    int idx = find_installed(app_name);
    if (idx < 0) {
        kprint("[EVENT] Pacote '"); kprint(app_name); kprint("' nao esta instalado.\n");
        return;
    }

    /* Protege contra remocao de dependencia em uso por outro pacote instalado */
    for (int i = 0; i < MAX_INSTALLED; i++) {
        if (installed[i].used && installed[i].dependency[0] &&
            kstrcmp(installed[i].dependency, app_name) == 0) {
            vga_set_color(VGA_YELLOW, VGA_BLACK);
            kprint("[BLOQUEADO] '"); kprint(app_name);
            kprint("' e dependencia de '"); kprint(installed[i].name); kprint("'.\n");
            vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
            return;
        }
    }

    installed[idx].used = false;
    vfs_rm_app_in_apps(app_name);

    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    kprint("[OK] Pacote '"); kprint(app_name);
    kprint("' removido (/apps/"); kprint(app_name);
    kprint("). Arquivos do sistema e /home preservados.\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
}

void pm_search(const char *term, bool is_admin) {
    if (!require_admin("search", is_admin)) return;

    size_t matches = 0;
    size_t total = repo_package_count();
    for (size_t i = 0; i < total; i++) {
        const repo_pkg_entry_t *e = repo_get_package(i);
        if (!e) continue;
        if (!term || term[0] == '\0' ||
            contains_ci(e->name, term) ||
            contains_ci(e->display_name, term) ||
            contains_ci(e->description, term)) {
            const char *iv = pm_installed_version(e->name);
            if (iv) {
                vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
                kprint("  [instalado "); kprint(iv); kprint("]  ");
            } else {
                vga_set_color(VGA_DARK_GREY, VGA_BLACK);
                kprint("  [disponivel]      ");
            }
            vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
            kprint(e->name); kprint(" (v"); kprint(e->version); kprint(") - ");
            kprint(e->description); kprint("\n");
            matches++;
        }
    }

    if (matches == 0) {
        kprint("Nenhum pacote encontrado para: '");
        kprint(term ? term : ""); kprint("'\n");
    }
}

void pm_info(const char *app_name) {
    if (!app_name || !app_name[0]) {
        kprint("Uso: event info '<programa>'\n");
        return;
    }

    const repo_pkg_entry_t *e = repo_find_package(app_name);
    if (!e) {
        kprint("[EVENT] Pacote '"); kprint(app_name); kprint("' nao encontrado.\n");
        return;
    }

    int idx = find_installed(app_name);
    kprint("Pacote:      "); kprint(e->name); kprint(" ("); kprint(e->display_name); kprint(")\n");
    kprint("Versao:      "); kprint(e->version);
    kprint(" | Status: ");
    if (idx >= 0) {
        vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
        kprint("instalado\n");
    } else {
        vga_set_color(VGA_DARK_GREY, VGA_BLACK);
        kprint("disponivel\n");
    }
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    kprint("Arquitetura: "); kprint(e->architecture);
    kprint(" | Autor: "); kprint(e->author); kprint("\n");
    kprint("Dependencia: "); kprint((e->dependency && e->dependency[0]) ? e->dependency : "(nenhuma)"); kprint("\n");
    kprint("Descricao:   "); kprint(e->description); kprint("\n");
    kprint("Repositorio: "); kprint(e->download_path); kprint("\n");

    if (e->pkg_data && e->pkg_size > 0) {
        uint8_t pkg_digest[SHA256_DIGEST_SIZE];
        char pkg_hex[65];
        sha256_compute(e->pkg_data, e->pkg_size, pkg_digest);
        sha256_to_hex(pkg_digest, pkg_hex);
        kprint("Tamanho:     "); kprint_dec(e->pkg_size); kprint(" bytes (.Hypr v1)\n");
        kprint("SHA-256:     "); kprint(pkg_hex); kprint("\n");
    }
}

void pm_list_installed(void) {
    size_t count = 0;
    kprint("Pacotes instalados (.Hypr):\n");
    for (int i = 0; i < MAX_INSTALLED; i++) {
        if (!installed[i].used) continue;
        vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
        kprint("  "); kprint(installed[i].name);
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        kprint(" v"); kprint(installed[i].version);
        kprint(" ("); kprint_dec(installed[i].size_bytes); kprint(" B) sha256=");
        print_hex_prefix(installed[i].package_sha256_hex, 12);
        if (installed[i].dependency[0]) {
            kprint(" dep="); kprint(installed[i].dependency);
        }
        kprint("\n");
        count++;
    }
    if (count == 0) kprint("  (nenhum pacote instalado)\n");
}
