#!/usr/bin/env bash
# Instala Atalaya: binarios, umbrales, usuario sin privilegios y servicio.
# Uso: sudo scripts/install.sh
set -euo pipefail
cd "$(dirname "$0")/.."

if [[ $EUID -ne 0 ]]; then
    echo "Ejecuta con sudo: sudo $0" >&2
    exit 1
fi

echo "==> Compilando e instalando en /usr/local/bin"
make all
make install PREFIX=/usr/local

echo "==> Instalando umbrales en /etc/atalaya.conf"
install -m 644 config/atalaya.conf /etc/atalaya.conf

echo "==> Creando el usuario sin privilegios 'atalaya'"
if ! id atalaya >/dev/null 2>&1; then
    useradd --system --no-create-home --shell /usr/sbin/nologin atalaya
fi

echo "==> Preparando el registro /var/log/atalaya.log"
touch /var/log/atalaya.log
chown atalaya:atalaya /var/log/atalaya.log
chmod 644 /var/log/atalaya.log

if [[ -d /run/systemd/system ]]; then
    echo "==> Activando el servicio atalayad (systemd)"
    install -m 644 scripts/atalayad.service /etc/systemd/system/atalayad.service
    systemctl daemon-reload
    systemctl enable --now atalayad
    systemctl --no-pager --lines=0 status atalayad
else
    echo "==> Sin systemd: arranca el demonio con 'sudo atalayad &'"
fi
echo "Listo. Ejecuta: atalaya"
