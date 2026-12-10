#!/usr/bin/env bash
# Experimentos de la guía: exactitud, costo, detección e intervalo.
# Uso: scripts/experiments.sh [repeticiones]   (por defecto 5)
# Resultados: results/*.csv y un resumen con promedio y desviación estándar.
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/stats.sh

REPS=${1:-5}
BIN=./build/atalaya
CONF=config/atalaya.conf
OUT=results
mkdir -p "$OUT"
make -s all

# Exactitud: %CPU y RSS de Atalaya contra top/ps sobre una carga controlada.
accuracy() {
    echo "rep,cpu_atalaya,cpu_top,rss_atalaya,rss_ps" > "$OUT/exactitud.csv"
    for ((i = 1; i <= REPS; i++)); do
        stress-ng --vm 1 --vm-bytes 256M --vm-keep --cpu 1 --cpu-load 50 \
                  --timeout 20s --quiet &
        local stress=$!
        sleep 4
        local cpu_pid mem_pid
        cpu_pid=$(pgrep -P "$stress" stress-ng-cpu | head -n 1)
        # El trabajador vm delega la memoria en un hijo: se toma el de mayor RSS.
        mem_pid=$(ps -C stress-ng-vm -o pid= --sort=-rss | head -n 1 | tr -d ' ')
        local table top
        table=$($BIN -1 -i 1 "$CONF")
        top=$(top -b -n 2 -d 1 -p "$cpu_pid" | awk -v p="$cpu_pid" '$1 == p {c = $9} END {print c}')
        local ours_cpu ours_rss ps_rss
        ours_cpu=$(awk -v p="$cpu_pid" '$2 == p || $1 == p {print ($1 == "!" ? $5 : $4)}' <<< "$table")
        ours_rss=$(awk -v p="$mem_pid" '$2 == p || $1 == p {print ($1 == "!" ? $6 : $5)}' <<< "$table")
        ps_rss=$(ps -o rss= -p "$mem_pid" | tr -d ' ')
        echo "$i,$ours_cpu,${top/,/.},$ours_rss,$ps_rss" >> "$OUT/exactitud.csv"
        kill "$stress" 2>/dev/null; wait "$stress" 2>/dev/null || true
    done
    summarize "$OUT/exactitud.csv" "Exactitud"
}

# Costo: %CPU que consume el propio monitor en modo registro.
cost() {
    local seconds=10
    echo "rep,intervalo_s,cpu_monitor,rss_monitor_kb" > "$OUT/costo.csv"
    for interval in 0.5 1 2; do
        for ((i = 1; i <= REPS; i++)); do
            $BIN -b -i "$interval" "$CONF" > /dev/null &
            local pid=$!
            local t0 t1
            t0=$(cpu_ticks "$pid"); sleep "$seconds"; t1=$(cpu_ticks "$pid")
            local rss
            rss=$(awk '/VmRSS/ {print $2}' "/proc/$pid/status")
            kill "$pid"; wait "$pid" 2>/dev/null || true
            awk -v a="$t0" -v b="$t1" -v hz="$(getconf CLK_TCK)" -v s="$seconds" \
                -v i="$i" -v iv="$interval" -v r="$rss" \
                'BEGIN {printf "%d,%s,%.3f,%d\n", i, iv, 100 * (b - a) / hz / s, r}' \
                >> "$OUT/costo.csv"
        done
    done
    summarize_by "$OUT/costo.csv" "Costo por intervalo"
}

# Detección: segundos desde que empieza la carga hasta la alerta sostenida.
detection() {
    echo "rep,intervalo_s,demora_s" > "$OUT/deteccion.csv"
    for interval in 0.5 1 2; do
        for ((i = 1; i <= REPS; i++)); do
            local log
            log=$(mktemp)
            $BIN -b -i "$interval" "$CONF" > "$log" &
            local monitor=$!
            sleep 2
            local t0
            t0=$(date +%s.%N)
            stress-ng --cpu 1 --cpu-load 100 --timeout 30s --quiet &
            local stress=$!
            until grep -q "nombre=stress-ng" "$log"; do sleep 0.1; done
            local t1
            t1=$(grep -m 1 "nombre=stress-ng" "$log" | cut -d' ' -f1)
            kill "$stress" "$monitor" 2>/dev/null; wait 2>/dev/null || true
            rm -f "$log"
            awk -v a="$t0" -v b="$t1" -v i="$i" -v iv="$interval" \
                'BEGIN {printf "%d,%s,%.3f\n", i, iv, b - a}' >> "$OUT/deteccion.csv"
        done
    done
    summarize_by "$OUT/deteccion.csv" "Detección por intervalo"
}

accuracy
cost
detection
echo "CSV en $OUT/"
