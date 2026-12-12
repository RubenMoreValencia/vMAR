# EQ-F3 — Interoperabilidad matemática y contratos de consumo

**Contrato:** `VMAR-EQ-F3-FFI/1.0`  
**Productor matemático:** núcleo C23 `vmar_equdif`, conservado desde EQ-F2.  
**Consumidores:** C, C++ (C ABI), Python `ctypes`; otros mediante ABI, sin compromiso aún de un *binding* específico.  
**Fuente de referencia:** EQUDIF R 0.2.0.27 F20L33 HF1.

## 1. Separación de responsabilidades

| Componente | Responsabilidad | Prohibición o límite |
| --- | --- | --- |
| Proveedor externo (actualmente Python; luego Lexico/PLN) | Proponer datos de un problema | No imponer una ecuación sin validación |
| `FormalProblem.v1` | Representar familia, ecuación, condiciones y dominio como datos | No ejecuta lenguaje natural ni código fuente |
| Validador C23 | Parsear gramática permitida, controlar condiciones y referencias | No depender de R/PLN/Lexico |
| Integrador C23 | Ejecutar Euler explícito o RK4 sobre estados originales | No cambiar políticas matemáticas de EQ-F2 |
| Consumidor FFI | Consultar estados, contadores y códigos de estado | No acceder a memoria interna de los objetos |
| Oráculo R | Evaluar independiente la paridad de estados y rechazos | No utilizar C como referencia matemática |

## 2. Contrato `FormalProblem.v1`

Campos principales en `include/vmar_equdif/ffi.h`:

- `struct_size`: tamaño exacto que el productor conoce; debe ser al menos el tamaño de v1.
- `contract_version = 1`, `flags = 0`, `family ∈ {1 Euler, 2 orden_n, 3 editable}`.
- `x0, y0, dy0, x1`: condiciones/dominio donde corresponda.
- `equation, conditions`: orden superior o Euler (según familia).
- `a, b, c, g`: expresiones de coeficientes/forzamiento para segundo orden editable.
- `reference`: opcional (`exp`, `sin`, `reciprocal`), comprobada por C.

Un proveedor puede ser un parser semántico, archivo estructurado, aplicación Python, o más adelante `vMAR.Lexico`/`vMAR.PLN`. El núcleo **no** infiere la verdad de una expresión del hecho de que el proveedor la haya propuesto. El contrato tampoco promete reconstrucción simbólica general a partir de datos.

**Invariante:** el mismo `FormalProblem.v1` validado debe producir la misma solución nativa que el constructor C23 equivalente, bajo idénticos pasos y método. Los metadatos de procedencia y justificaciones permanecen bajo control del productor; no se atribuye interpretación semántica a `vmar_equdif`.

## 3. ABI 1.0 y memoria

- `abi_version = (1 << 16) | 0`, características `0x3F`, anchura del puntero verificada en la carga.
- Entradas escalares `uint32_t`, `int32_t`, `uint64_t`, `double`, `const char *`; las cadenas prestadas son solo de duración de llamada.
- Los manejadores (`void *`) se devuelven opacos. Las funciones de liberación reciben `void **`, liberan y escriben `NULL` en el puntero del consumidor.
- La trayectoria conserva sus propios estados aun después de liberar el objeto problema; las salidas se copian al buffer proporcionado por el consumidor.
- Los errores son códigos numéricos, no excepciones C++; el *binding* Python transforma los códigos en `EqudifError(status, detail)`.
- Al crear, el puntero de salida debe contener `NULL`; un error no modifica el puntero. No hay estado global mutable del integrador.

## 4. Invariantes matemáticas y pruebas

No se modifica el sistema acompañante, el orden de los estados, la gramática de coeficientes editables ni los pasos de Euler o RK4. Se preserva la contabilidad: `N` en Euler, `4N + (N+1)` desagregados en orden superior y `4N` en editable. Los nueve casos inválidos del banco deben seguir rechazándose en la misma fase que R.

**Gate EQ-F3:**

1. `cmake`, `ctest` (contratos F2, shared F2, banco, FFI estática y FFI compartida) y `make check` en macOS.
2. `make shared`, símbolo ABI visible, ejemplo C FFI ejecutado correctamente.
3. Consumidor Python instalado en entorno aislado; 9 pruebas sin NumPy.
4. Emisor Python a través de FFI con 18 casos, 2.513 estados y paridad local contra los CSV C23 del mismo banco.
5. Oráculo independiente original R comparado con **salida Python/FFI/C23**; valores, clave, etapas y contadores bajo `atol=1e-10`, `rtol=1e-8`.
6. Evidencias y hashes incluyendo versión del enlace, CSV, sesión R y oráculo.

Con estos seis criterios, EQ-F3 puede cerrarse **sin abrir hilos de granularidad interminable**. La publicación y los futuros productores semánticos se apoyarán en este contrato validado; la entrada NLP real queda fuera del alcance de EQ-F3.
