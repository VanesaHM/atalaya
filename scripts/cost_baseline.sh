#!/usr/bin/env bash
# Línea base de costo: %CPU y memoria de atalaya, top y htop (modo interactivo).
# Uso: scripts/cost_baseline.sh [repeticiones]
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/stats.sh

readonly REPS=${1:-5}
readonly WINDOW_S=30
readonly WARMUP_S=2
readonly CSV=results/costo_base.csv

declare -rA COMMANDS=(
    [atalaya]="./build/atalaya -i 1 config/atalaya.conf"
    [top]="top -d 1"
    [htop]="htop -d 10" # htop usa décimas de segundo
)
readonly PROGRAMS=(atalaya top htop)

# Ejecuta un comando en una terminal virtual, en segundo plano.
start_in_terminal() {
    sleep $((WARMUP_S + WINDOW_S + 3)) |
        TERM=xterm script -qfec "stty rows 40 cols 120; exec $1" /dev/null > /dev/null &
}

# %CPU consumido entre dos lecturas de ticks.
cpu_percent() {
    awk -v a="$1" -v b="$2" -v hz="$(getconf CLK_TCK)" -v s="$WINDOW_S" \
        'BEGIN {printf "%.3f", 100 * (b - a) / hz / s}'
}

resident_kb() {
    awk '/^VmRSS/ {print $2}' "/proc/$1/status"
}

measure() {
    local program=$1 rep=$2
    start_in_terminal "${COMMANDS[$program]}"
    local terminal=$!
    sleep "$WARMUP_S"

    local pid before after rss
    pid=$(pgrep -n -x "$program")
    before=$(cpu_ticks "$pid")
    sleep "$WINDOW_S"
    after=$(cpu_ticks "$pid")
    rss=$(resident_kb "$pid")

    kill "$pid"
    wait "$terminal" 2>/dev/null || true
    echo "$rep,$program,$(cpu_percent "$before" "$after"),$rss" >> "$CSV"
    echo "listo: $program, repetición $rep"
}

report() {
    echo "== Promedios ($CSV)"
    awk -F, '
        NR > 1 {n[$2]++; cpu[$2] += $3; square[$2] += $3 * $3; rss[$2] += $4}
        END {
            for (p in n) {
                mean = cpu[p] / n[p]
                var = n[p] > 1 ? (square[p] - n[p] * mean * mean) / (n[p] - 1) : 0
                printf "  %-8s cpu=%.3f %% (desv %.3f)  rss=%.0f kB\n",
                       p, mean, sqrt(var < 0 ? 0 : var), rss[p] / n[p]
            }
        }' "$CSV"
}

main() {
    mkdir -p "$(dirname "$CSV")"
    make -s all
    echo "rep,programa,cpu,rss_kb" > "$CSV"

    local rep program
    for ((rep = 1; rep <= REPS; rep++)); do
        for program in "${PROGRAMS[@]}"; do
            measure "$program" "$rep"
        done
    done
    report
}

main
