# Estado de vMAR 0.2.0-alpha — VM-H03

**Fecha:** 12 de diciembre de 2026  
**Estado:** candidata de implementación; aceptación macOS y publicación pendientes.

## Comprobaciones ejecutadas en el entorno de preparación

| Control | Resultado | Alcance |
|---|---|---|
| Contrato C nuevo | 18/18 aserciones PASS | Compilación directa con GCC 14.2, Linux, `-std=c2x`. |
| Núcleo base | 47/47 aserciones PASS | `test_core.c`; regresión de Euler/RK4 existente. |
| API Python directa | 7/7 PASS | Instalación aislada `vmar-dynamics 0.2.0a1`, GCC; incluye tres controles `propose()`. |
| Interoperabilidad Python | 8/8 PASS | Tests extendidos instalados y ejecutados fuera del árbol fuente. |
| ASan/UBSan focalizado | 18/18 PASS | Test de VM-H03; LeakSanitizer desactivado porque el contenedor bloqueó su uso bajo ptrace. |
| Consumidor C independiente (compilación directa) | PASS | Incluye el header nuevo y verifica la cuenta RK4. No es una prueba CMake de instalación. |
| CMake/CTest completo | No ejecutado | CMake no está instalado en el entorno de preparación. |
| Consumidor C instalado mediante CMake | No ejecutado | Ejecutarlo en la secuencia de aceptación, preferentemente con AppleClang 17 en macOS. |

GCC 14.2 anunció `__STDC_VERSION__=202000` (modo borrador C23); esta campaña local no acredita conformidad C23 final. La ejecución sanitizada pasó con `ASAN_OPTIONS=detect_leaks=0`; LeakSanitizer no pudo ejecutarse en este contenedor. Los PASS parciales verifican el comportamiento de la API nueva y algunas regresiones, no aceptación completa de 0.2.0.

## Pendiente antes del tag/release

1. Ejecutar toda la secuencia de [ACEPTACION_VM_H03.md](ACEPTACION_VM_H03.md) en el Mac con AppleClang/CMake.
2. Comparar esta carpeta con el checkout Git actual de `vMAR`; el ZIP suministrado (`07-vMAR.zip`, SHA-256 registrado en el expediente) no conservaba un historial Git utilizable.
3. Revisar y aprobar el diff final, guardar los recibos y el SHA del archivo probado.
4. Aplicar los cambios en el checkout con GitHub Desktop, sin reemplazar `.git`; crear commit/tag/release solo tras aceptar los controles completos.

