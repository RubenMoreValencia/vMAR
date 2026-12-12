# vMAR.EQUDIF — Guía de publicación controlada

La carpeta fuente de EQ-F4 fue una **candidata reproducible de publicación**. La nueva EQ-F5/0.5.0.dev1 es una implementación candidata, no presupone que el repositorio remoto ya esté actualizado ni sustituye su historial Git.

## Contenido listo para conservar

- `README.md` en inglés (principal) y `README.es.md` en español.
- `LICENSE` MIT, `CITATION.cff`, `CHANGELOG.md`.
- `include/`, `src/`, `cmake/`, `CMakeLists.txt`, `Makefile`: implementación y headers públicos.
- `python/`: paquete instalable por `pip` y pruebas unitarias sin NumPy/R.
- `examples/c`, `examples/python`: aplicaciones autónomas y adaptador opcional con vMAR.
- `cases/`, `contracts/`, `docs/`, `reference/`: protocolos, datos fijos, oráculos R independientes.
- `scripts/sha256_f2.sh`, `sha256_f3.sh`, `sha256_f4.sh`: evidencia por hito.

## Procedimiento de publicación

1. Conservar íntegramente el historial EQ-F1/F2/F3 y no modificar sus salidas retrospectivamente.
2. Ejecutar la secuencia F4 en Lion C, Python y RStudio. Guardar los archivos de `evidencia/EQ_F4/` localmente.
3. Comprobar `cmake --install` con un prefijo *stage* local; no instalar sobre el sistema del usuario.
4. Comprobar que el ZIP y el futuro repositorio no contienen `.venv`, binarios generados, `build`, sesiones de R con datos sensibles, o rutas privadas.
5. Publicar código, banco fijo, ejemplos, documentación y contrato; conservar evidencia auditada con SHA-256 por separado si se prefiere evitar binarios y rutas locales en GitHub.
6. Etiquetar la publicación **después** de confirmar el cierre en macOS. Python `0.5.0.dev1` identifica esta candidata de desarrollo; una etiqueta estable requiere autorización del propietario.

## Gate añadido EQ-F5

- Reconciliar primero los recibos independientes R de EQ-F4. El ZIP fuente aportado para continuar contiene solo el `.gitkeep` de esa carpeta y no certifica su cierre.
- Aceptar EQ-H01/H02 en C, FFI 1.0 aditiva, Python y oráculo matricial R; probar que vMAR integra el campo a través del consumidor externo. EQUDIF no duplica integración de sistemas de estado.
- Comparar la carpeta candidata con el clon remoto exacto, revisar licencias/procedencia y preservar `.git`. Crear commit/tag/release solo después de los controles y la aprobación del mantenedor.

## Reglas de alcance

- La ABI de C permanece 1.0; el núcleo matemático F2 permanece 0.2.
- `FormalProblem.v1` es una entrada estructurada, no un motor semántico ni inferencia de fórmulas.
- Integración con vMAR.Differential es opcional y no impide la instalación independiente.
- Los trabajos con datos, identificación de ecuaciones y aprendizaje constituyen futuros estudios experimentales y no forman parte de esta validación.
