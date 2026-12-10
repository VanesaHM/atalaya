#!/usr/bin/env bash
# Funciones de apoyo para scripts/experiments.sh.

# utime + stime (campos 14 y 15) de /proc/<pid>/stat.
cpu_ticks() {
    awk '{sub(/^.*\) /, ""); print $12 + $13}' "/proc/$1/stat"
}

# Promedio y desviación estándar muestral de cada columna numérica
# (se omite la primera, que es el número de repetición).
summarize() {
    local csv=$1 title=$2
    echo "== $title ($csv)"
    awk -F, 'NR == 1 {for (c = 2; c <= NF; c++) name[c] = $c; next}
             {for (c = 2; c <= NF; c++) {s[c] += $c; q[c] += $c * $c}; n++}
             END {for (c = 2; c <= NF; c++) {
                      m = s[c] / n; v = n > 1 ? (q[c] - n * m * m) / (n - 1) : 0
                      printf "  %-14s promedio=%10.3f  desv=%8.3f\n", name[c], m, sqrt(v < 0 ? 0 : v)}}' "$csv"
}

# Igual que summarize, agrupando por la segunda columna (el intervalo).
summarize_by() {
    local csv=$1 title=$2
    echo "== $title ($csv)"
    awk -F, 'NR == 1 {for (c = 3; c <= NF; c++) name[c] = $c; last = NF; next}
             {g = $2; if (!(g in n)) order[++k] = g; n[g]++
              for (c = 3; c <= NF; c++) {s[g, c] += $c; q[g, c] += $c * $c}}
             END {for (j = 1; j <= k; j++) {g = order[j]
                      for (c = 3; c <= last; c++) {
                          m = s[g, c] / n[g]
                          v = n[g] > 1 ? (q[g, c] - n[g] * m * m) / (n[g] - 1) : 0
                          printf "  intervalo=%-4s %-14s promedio=%9.3f  desv=%8.3f\n",
                                 g, name[c], m, sqrt(v < 0 ? 0 : v)}}}' "$csv"
}
