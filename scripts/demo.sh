#!/usr/bin/env bash
# Demostración: genera carga, notifica el proceso y muestra la alerta.
# Requiere haber ejecutado antes: sudo scripts/install.sh
# Uso: scripts/demo.sh
set -euo pipefail

LOG=/var/log/atalaya.log
SOCKET=/run/atalaya/atalaya.sock

if [[ ! -S $SOCKET ]]; then
    echo "==> El demonio no está corriendo; lo inicio"
    if [[ -d /run/systemd/system ]]; then
        sudo systemctl start atalayad
    else
        sudo sh -c 'atalayad >/dev/null 2>&1 &'
    fi
    for _ in 1 2 3 4 5; do [[ -S $SOCKET ]] && break; sleep 1; done
fi

echo "==> Generando carga: un núcleo al 100 % durante 30 s"
stress-ng --cpu 1 --cpu-load 100 --timeout 30s --quiet &
STRESS=$!
trap 'kill $STRESS 2>/dev/null || true' EXIT
sleep 3

# El trabajador es el hijo de stress-ng que consume la CPU.
WORKER=$(pgrep -P "$STRESS" | head -n 1)
echo "==> Proceso con carga: PID $WORKER"
atalaya -1 /etc/atalaya.conf | awk -v pid="$WORKER" 'NR == 1 || $2 == pid'

echo "==> Notificando al demonio"
atalaya -a "$WORKER" /etc/atalaya.conf || true

echo "==> Segunda notificación (debe quedar limitada)"
atalaya -a "$WORKER" /etc/atalaya.conf || true

echo "==> Alerta registrada en $LOG"
tail -n 3 "$LOG"
if command -v journalctl >/dev/null; then
    echo "==> Alerta en syslog (journalctl)"
    sudo journalctl -t atalayad -n 3 --no-pager || true
fi
