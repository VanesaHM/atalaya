# Atalaya

Monitor de procesos para Linux con alertas al administrador.

## Requisitos

```bash
sudo apt install -y build-essential libncurses-dev valgrind clang-format stress-ng
```

## Uso

```bash
make
./build/atalaya config/atalaya.conf
make test
```

El signo `!` marca los procesos que superan un umbral.

## Configuración

| Clave | Significado |
| --- | --- |
| `cpu_percent` | Porcentaje de CPU (100 = un núcleo) |
| `memory_kb` | Memoria residente en kB |
| `required_samples` | Muestras seguidas antes de alertar |
| `cooldown_seconds` | Espera antes de repetir una alerta |

## Arquitectura

| Módulo | Responsabilidad |
| --- | --- |
| `procfs.c` | Lee `/proc` (E/S) |
| `procfs_parse.c` | Interpreta `stat` y `status` (funciones puras) |
| `snapshot.c` | Arreglo dinámico de procesos |
| `metrics.c` | Calcula el %CPU entre dos muestras |
| `rules.c` | Reglas de umbral (patrón Strategy) |
| `tracker.c` | Racha y cooldown de alertas (tipo opaco) |
| `entry_table.c` | Estado por proceso `(pid, start_time)` |
| `config.c` / `text.c` | Configuración dirigida por tabla y parseo numérico |
| `sampler.c` | Dos muestras + %CPU, con fuente inyectable |
| `grow.c` | Crecimiento común de arreglos dinámicos |
| `client/view_table.c` | Vista de tabla (Strategy `View`; ncurses será otra) |

Regla del proyecto: ningún archivo supera 100 líneas.

## Estado

Listo: lectura de `/proc`, cálculo de CPU, configuración y reglas.
Pendiente: interfaz ncurses, demonio de alertas y experimentos.