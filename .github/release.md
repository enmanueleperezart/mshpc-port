Port no oficial de *Marvel Super Heroes* de arcade para Mac, Windows y Linux, basado en [cps2recomp](https://github.com/tmcleroy/cps2recomp), de Tommy McLeroy.

**No incluye el juego.** La primera vez que lo abras te pedirá tus propios archivos, y no se ofrece ayuda para conseguirlos:

| Archivo | Qué es |
| --- | --- |
| `mshex.zip` | *Marvel Super Heroes* con el parche EX rc3, creado con tus propias ROMs |

Cómo crear `mshex.zip`: descarga abajo **Source code**, sigue el apartado **Lo que necesitas** del README y ejecuta `python3 src/tools/aplicar_ex.py rom`.

| Sistema | Descarga | Cómo se abre |
| --- | --- | --- |
| **Mac** (Intel y Apple Silicon, macOS 10.15 o posterior) | `MSH-…-Mac.zip` | Abre la app. Si macOS la bloquea: Ajustes del Sistema → Privacidad y seguridad → **Abrir igualmente** |
| **Windows** (10 u 11, 64 bits) | `MSH-…-Windows.zip` | Descomprime toda la carpeta y abre el `.exe`. Si sale SmartScreen: **Más información → Ejecutar de todas formas** |
| **Linux** (64 bits, glibc 2.39 o posterior) | `MSH-…-Linux.tar.gz` | Descomprime y ejecuta el programa; `acceso-directo.sh` lo pone en el menú |

Estas versiones no llevan código traducido de la ROM, así que exigen más al procesador. Si en tu equipo va lento, compílalo con tu ROM: el README explica cómo.

El código fuente de esta versión está en **Source code**, abajo. Licencia GPL-3.0.
