#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* Match kernel ABI for types.h without conflicting with host stdint/stddef */
#define HYDROGEN_TYPES_H
typedef int bool;
#define true  1
#define false 0

#include "../src/crypto/sha256.h"
#include "../src/hypr.h"

static int failures = 0;

static void check(int cond, const char *msg) {
    if (cond) {
        printf("[PASS] %s\n", msg);
    } else {
        printf("[FAIL] %s\n", msg);
        failures++;
    }
}

static uint8_t *read_entire_file(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) {
        fclose(f);
        return NULL;
    }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (n != (size_t)sz) {
        free(buf);
        return NULL;
    }
    *out_len = (size_t)sz;
    return buf;
}

int main(void) {
    /* 1. FIPS 180-4 SHA-256 test vectors */
    uint8_t digest[SHA256_DIGEST_SIZE];
    char hex[65];
    sha256_compute((const uint8_t *)"abc", 3, digest);
    sha256_to_hex(digest, hex);
    check(strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0,
          "SHA-256(\"abc\") matches FIPS 180-4");

    sha256_compute((const uint8_t *)"", 0, digest);
    sha256_to_hex(digest, hex);
    check(strcmp(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0,
          "SHA-256(\"\") matches FIPS 180-4");

    /* 2. Struct size */
    check(sizeof(hypr_header_t) == 68, "hypr_header_t is exactly 68 bytes");

    /* 3. Path traversal protection */
    check(hypr_is_safe_name("sysinfo") == true, "hypr_is_safe_name accepts 'sysinfo'");
    check(hypr_is_safe_name("../evil") == false, "hypr_is_safe_name rejects '../evil'");
    check(hypr_is_safe_name("a/b") == false, "hypr_is_safe_name rejects 'a/b'");
    check(hypr_is_safe_name("") == false, "hypr_is_safe_name rejects empty name");

    /* 4. Semver comparison */
    check(hypr_compare_versions("1.0.0", "1.0.0") == 0, "semver 1.0.0 == 1.0.0");
    check(hypr_compare_versions("1.0.0", "1.0.1") < 0, "semver 1.0.0 < 1.0.1");
    check(hypr_compare_versions("1.2.0", "1.1.9") > 0, "semver 1.2.0 > 1.1.9");
    check(hypr_compare_versions("2.0.0", "1.9.9") > 0, "semver 2.0.0 > 1.9.9");

    /* 5. Validate all 4 real packed .Hypr files */
    const char *files[] = {
        "repo_release/HydrogenOS-Progams-Repository/programs/sysinfo/sysinfo.Hypr",
        "repo_release/HydrogenOS-Progams-Repository/programs/calculator/calculator.Hypr",
        "repo_release/HydrogenOS-Progams-Repository/programs/clock/clock.Hypr",
        "repo_release/HydrogenOS-Progams-Repository/programs/vboxcheck/vboxcheck.Hypr",
    };
    const char *expected_names[] = { "sysinfo", "calculator", "clock", "vboxcheck" };
    const char *expected_deps[]  = { "", "", "", "sysinfo" };

    for (size_t i = 0; i < 4; i++) {
        size_t len = 0;
        uint8_t *buf = read_entire_file(files[i], &len);
        check(buf != NULL, "read packed .Hypr file");
        if (!buf) continue;

        hypr_manifest_t m;
        enum hypr_error err = hypr_validate_buffer(buf, len, &m);
        check(err == HYPR_OK, "hypr_validate_buffer returns HYPR_OK");
        check(strcmp(m.name, expected_names[i]) == 0, "manifest name matches package");
        check(strcmp(m.architecture, "x86_64") == 0, "manifest architecture is x86_64");
        check(strcmp(m.min_hydrogen, "0.1.0") == 0, "manifest min_hydrogen is 0.1.0");
        check(strcmp(m.dependencies, expected_deps[i]) == 0, "manifest dependencies match expected");

        /* 6. Tamper detection */
        if (i == 0) {
            buf[len - 1] ^= 0xFF;
            enum hypr_error terr = hypr_validate_buffer(buf, len, &m);
            check(terr == HYPR_ERR_SHA256, "tampered payload rejected with HYPR_ERR_SHA256");

            buf[len - 1] ^= 0xFF;
            buf[0] = 'X';
            enum hypr_error merr = hypr_validate_buffer(buf, len, &m);
            check(merr == HYPR_ERR_MAGIC, "bad magic rejected with HYPR_ERR_MAGIC");
        }
        free(buf);
    }

    if (failures == 0) {
        printf("\nALL TESTS PASSED (0 failures)\n");
        return 0;
    } else {
        printf("\nTESTS FAILED (%d failures)\n", failures);
        return 1;
    }
}
