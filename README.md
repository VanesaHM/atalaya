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

## Estado

Listo: lectura de `/proc`, cálculo de CPU, configuración y reglas.
Pendiente: interfaz ncurses, demonio de alertas y experimentos.