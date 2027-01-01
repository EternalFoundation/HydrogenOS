#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# HydrogenOS 4.5 — Real ISO Build Pipeline (Linux x86_64 host / GitHub Actions)
# Downloads upstream Linux 7.3.11, builds ZeroKernel 0.1 (no debug symbols),
# builds HyprXGraphics & HydrogenShell, packages initramfs + GRUB 2 UEFI ISO.

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK_DIR="${WORK_DIR:-${REPO_ROOT}/build_work}"
OUT_DIR="${OUT_DIR:-${REPO_ROOT}/dist}"
LINUX_VER="7.3.11"
LINUX_URL="https://cdn.kernel.org/pub/linux/kernel/v7.x/linux-${LINUX_VER}.tar.xz"
ISO_NAME="HydrogenOS-4.5-x86_64.iso"
JOBS="${JOBS:-$(nproc)}"

mkdir -p "${WORK_DIR}" "${OUT_DIR}"

echo "[1/6] Checking required host tools..."
for tool in curl tar xz make gcc g++ cmake pkg-config cpio gzip grub-mkrescue xorriso; do
  if ! command -v "${tool}" >/dev/null 2>&1; then
    echo "ERROR: Missing required tool '${tool}'. Install build dependencies first." >&2
    exit 1
  fi
done

echo "[disk] Space before build:"
df -h "${WORK_DIR}"

echo "[2/6] Fetching Linux ${LINUX_VER} (if not already present)..."
if [[ ! -d "${WORK_DIR}/linux-${LINUX_VER}" ]]; then
  if [[ ! -f "${WORK_DIR}/linux-${LINUX_VER}.tar.xz" ]]; then
    curl -fL --retry 3 --retry-delay 5 "${LINUX_URL}" -o "${WORK_DIR}/linux-${LINUX_VER}.tar.xz"
  fi
  tar -xf "${WORK_DIR}/linux-${LINUX_VER}.tar.xz" -C "${WORK_DIR}"
  rm -f "${WORK_DIR}/linux-${LINUX_VER}.tar.xz"
fi

echo "[3/6] Configuring ZeroKernel 0.1 (Linux ${LINUX_VER})..."
pushd "${WORK_DIR}/linux-${LINUX_VER}" >/dev/null
make defconfig
./scripts/kconfig/merge_config.sh -m .config "${REPO_ROOT}/zerokernel/linux-7.3.11-hydrogenos.config"
make olddefconfig
echo "[4/6] Building ZeroKernel 0.1 bzImage & modules (-j${JOBS})..."
make -j"${JOBS}" bzImage modules
make INSTALL_MOD_PATH="${WORK_DIR}/rootfs" INSTALL_MOD_STRIP=1 modules_install
cp -f arch/x86/boot/bzImage "${WORK_DIR}/vmlinuz-${LINUX_VER}-zerokernel-0.1"
popd >/dev/null

echo "[5/6] Building HydrogenOS userspace scaffolds (HyprXGraphics & HydrogenShell)..."
cmake -S "${REPO_ROOT}/hyprxgraphics" -B "${WORK_DIR}/build-hyprx" -DCMAKE_BUILD_TYPE=Release
cmake --build "${WORK_DIR}/build-hyprx" -j"${JOBS}"

cmake -S "${REPO_ROOT}/hydrogenshell" -B "${WORK_DIR}/build-shell" -DCMAKE_BUILD_TYPE=Release
cmake --build "${WORK_DIR}/build-shell" -j"${JOBS}"

echo "[6/6] Assembling minimal bootable ISO with GRUB 2 (HyprSystem_Boot)..."
ISO_ROOT="${WORK_DIR}/iso_root"
rm -rf "${ISO_ROOT}"
mkdir -p "${ISO_ROOT}/boot/grub/theme/hydrogenos" "${ISO_ROOT}/boot"

cp -f "${WORK_DIR}/vmlinuz-${LINUX_VER}-zerokernel-0.1" "${ISO_ROOT}/boot/vmlinuz-${LINUX_VER}-zerokernel-0.1"
cp -f "${REPO_ROOT}/boot/grub/grub.cfg" "${ISO_ROOT}/boot/grub/grub.cfg"
cp -f "${REPO_ROOT}/boot/grub/theme/hydrogenos/theme.txt" "${ISO_ROOT}/boot/grub/theme/hydrogenos/theme.txt"

# Minimal initramfs layout (replace with full systemd/BusyBox/Wayland userspace later)
mkdir -p "${WORK_DIR}/rootfs"/{bin,dev,etc,proc,sys,tmp,usr/bin}
cp -f "${WORK_DIR}/build-shell/hydrogenshell" "${WORK_DIR}/rootfs/usr/bin/hydrogenshell"
(cd "${WORK_DIR}/rootfs" && find . -print0 | cpio --null -ov --format=newc | gzip -9 > "${ISO_ROOT}/boot/initramfs-hydrogenos-4.5.img")

grub-mkrescue -o "${OUT_DIR}/${ISO_NAME}" "${ISO_ROOT}" -- -volid "HYDROGENOS"
ls -lh "${OUT_DIR}/${ISO_NAME}"
sha256sum "${OUT_DIR}/${ISO_NAME}" | tee "${OUT_DIR}/${ISO_NAME}.sha256"

echo "[disk] Space after build:"
df -h "${OUT_DIR}"
echo "DONE: ${OUT_DIR}/${ISO_NAME}"
