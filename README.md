# Atalaya

Monitor de procesos para Linux (como `top`) que permite notificar al
administrador cuando un proceso supera los umbrales de CPU o memoria.

## Requisitos

Linux (Ubuntu nativo, en WSL2 o en máquina virtual):

```bash
sudo apt install -y build-essential libncurses-dev valgrind clang-format stress-ng
```

## Compilar y probar

```bash
make            # build/atalaya (cliente) y build/atalayad (demonio)
make test       # pruebas unitarias
make memcheck   # pruebas y cliente bajo Valgrind
```

## Instalar

```bash
sudo scripts/install.sh
```

Instala los binarios en `/usr/local/bin`, los umbrales en `/etc/atalaya.conf`,
crea el usuario sin privilegios `atalaya` y activa el servicio `atalayad`
(o indica cómo arrancarlo si no hay systemd).

## Usar

```bash
atalaya                      # interfaz interactiva
atalaya -i 0.5               # refresco cada 0,5 s
atalaya -1                   # una tabla y termina
atalaya -b                   # una línea por cada exceso sostenido
atalaya -a PID               # notifica un proceso al demonio
```

Teclas de la interfaz: flechas o `j`/`k` para mover, `c` ordena por CPU,
`m` por memoria, `a` o Enter notifica el proceso seleccionado, `q` sale.
Los procesos que superan un umbral se marcan con `!` en rojo. Si el
demonio está apagado, la interfaz lo informa y sigue funcionando.

## Demostración

```bash
scripts/demo.sh
```

Genera carga con `stress-ng`, notifica el proceso, muestra que la segunda
notificación queda limitada y enseña la alerta en `/var/log/atalaya.log`
y en syslog (`journalctl -t atalayad`).

## Experimentos

Para ejecutar todos los experimentos de Atalaya, incluyendo la evaluación de exactitud, costo del monitor, tiempo de detección y comparación con top y htop, ejecutar desde la raíz del proyecto:

```bash
bash scripts/experiments.sh 3 && bash scripts/cost_baseline.sh 3    
```

El número 3 indica la cantidad de repeticiones de cada experimento y puede modificarse según la cantidad de mediciones deseadas.

Los resultados se almacenan automáticamente en la carpeta results/:

- exactitud.csv: comparación de mediciones de CPU y memoria con top y ps.
- costo.csv: consumo de CPU y memoria de Atalaya según el intervalo de monitoreo.
- deteccion.csv: tiempo de detección de alertas según el intervalo de muestreo.
- costo_base.csv: comparación del consumo de recursos de Atalaya, top y htop.

## Configuración

| Clave | Significado |
| --- | --- |
| `cpu_percent` | Porcentaje de CPU (100 = un núcleo) |
| `memory_kb` | Memoria residente en kB |
| `required_samples` | Muestras seguidas antes de alertar (modo `-b`) |
| `cooldown_seconds` | Espera antes de repetir una alerta |

## Arquitectura

| Capa | Módulos |
| --- | --- |
| Núcleo (`src/core`) | `procfs`, `procfs_parse`, `snapshot`, `metrics`, `sampler`, `sort`, `rules`, `tracker`, `config`, `remeasure`, `alert_protocol` |
| Cliente (`src/client`) | modos `ui`, `once`, `batch`, `alert`; vistas `curses` y `table`; `alert_client` |
| Demonio (`src/daemon`) | `server` (socket Unix), `alert_handler`, `rate_limit`, `privileges`, destinos de registro |

Patrones: **Strategy** (reglas, orden, vistas), **Command** (modos del
cliente y teclas), **Observer** (destinos de alertas: syslog y archivo).
Las dependencias externas (`/proc`, reloj) se inyectan para poder probar
la lógica sin el sistema. Ningún archivo supera 100 líneas.

El demonio no confía en el cliente: recibe solo PID y `start_time`,
obtiene el UID con `SO_PEERCRED`, vuelve a medir el proceso y limita las
alertas por usuario y proceso.

## Limitaciones

Los procesos muy cortos pueden escapar entre dos muestras; no se mide la
memoria total del sistema (`MemAvailable`). En WSL solo se ven los
procesos de la distribución.
