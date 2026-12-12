# EQ-F5 — Contrato de sistemas lineales de estado

**Candidata:** vMAR.EQUDIF 0.5.0.dev1  
**Directiva:** DEH-vMAR 1.0, ficha EQ-H01/EQ-H02  
**Dependencias de propiedad:** EQUDIF define el modelo; vMAR integra el campo; NumAlg es propietario de las operaciones matriciales generales; CtrlMov define control/política.  
**ABI:** FFI 1.0 conservada; adición anunciada por el bit `VMAR_EQUDIF_FFI_STATE_SPACE` (0x40). `FormalProblem.v1` permanece sin cambios.

## Modelo y dimensiones

La familia nueva define, sobre `[t0,t1]`:

\[
\dot{x}(t)=Ax(t)+Bu(t),\qquad y(t)=Cx(t)+Du(t).
\]

`nx`, `nu` y `ny` son independientes. Las matrices C se copian al construir el problema y se entregan en orden por filas: `A(nx,nx)`, `B(nx,nu)`, `C(ny,nx)`, `D(ny,nu)`. El vector inicial se copia. Todos los valores, dominios y muestras de `u` deben ser finitos. `t1` debe ser mayor que `t0`.

Máximos explícitos de esta candidata:

| Recurso | Máximo |
|---|---:|
| Estados `nx` | 128 |
| Entradas `nu` | 64 |
| Salidas `ny` | 64 |
| Memoria propia máxima de matrices y vector inicial | 36992 doubles, aproximadamente 289 KiB |

Los punteros C deben referirse a buffers válidos del tamaño indicado por sus dimensiones; la biblioteca no puede validar la capacidad real de memoria de punteros arbitrarios. Las evaluaciones son reentrantes: no cambian el modelo ni mantienen estado global.

## Entrada y proveedor

EQUDIF no impone una señal, agenda de intervalos ni callback de idioma específico. En cada evaluación el consumidor suministra un vector `u` de dimensión `nu`. Así puede representar entrada constante, muestreada o por intervalos (ZOH, intervalos cerrados a izquierda) y adaptar un proveedor externo. La política temporal y el manejo de discontinuidades pertenecen al consumidor/integrador. Para un segmento ZOH, el consumidor fija la muestra durante todas las etapas RK del segmento, incluida la evaluación del extremo derecho, y cambia a la siguiente muestra al iniciar el segmento siguiente.

Este contrato evita callbacks arbitrarios cruzando FFI y permite que vMAR integre el campo. El ejemplo `examples/vmar_consumer/` muestra el enlace con `vmar_step`; no convierte vMAR en dependencia obligatoria de compilación de EQUDIF.

## Operaciones públicas

- `vmar_equdif_problem_state_space(...)`: valida dimensiones, dominio y finitud; copia A/B/C/D y el estado inicial; publica el problema solo si la construcción termina correctamente.
- `vmar_equdif_state_space_field(problem,t,x,u,dx,capacity)`: calcula `Ax+Bu`; no integra.
- `vmar_equdif_state_space_output(problem,t,x,u,y,capacity)`: calcula `Cx+Du`; no integra.
- FFI análoga con manejador opaco, buffers prestados durante la llamada y códigos de estado.

El campo/salida rechaza tiempos fuera del dominio, muestras/estados no finitos y capacidades de salida insuficientes. Las salidas se calculan en un temporal local y se copian solo tras completar sin error. Ante error, los buffers de salida quedan intactos.

EQ-F1–F4, la gramática editable, Euler/RK4 históricos, sus contadores y la memoria de `FormalProblem.v1` no cambian. La integración de la nueva familia se verifica usando vMAR como integrador consumidor; EQUDIF no crea una segunda API RK4 para este sistema.

## Aceptación científica mínima

1. SISO con `D` no nula para separar dinámica de estado y feedthrough.
2. MIMO con `nx != nu` y/o `ny != nx`, matrices no diagonales y entradas distintas por intervalo.
3. Oráculo base-R independiente de las operaciones `Ax+Bu` y `Cx+Du` en todos los renglones del banco fijo.
4. Consumidor C instalado y consumidor de campo integrado por `vmar_step` externo.
5. Rechazos de formas inconsistentes en binding, dimensiones sobre el límite, no finitud, dominio y capacidad.
6. Suite EQ-F1–F4 sin regresión; R de EQ-F4 conciliado primero; conservar logs, herramienta, plataforma y SHA-256.

Esta candidata no implementa modelos no lineales, matrices dependientes del tiempo, DAE, identificación, sensibilidad general ni controladores LQR/LQG. EQ-H03 continúa condicionado a una brecha de formalización demostrada.
