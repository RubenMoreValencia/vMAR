# Expediente DEH — vMAR / VM-H01 a VM-H03

**Candidata:** vMAR C23 0.2.0-alpha · distribución Python 0.2.0a1  
**Directiva aplicada:** DEH-vMAR 1.0, §5, ficha VM  
**Fecha:** 12 de diciembre de 2026  
**Fuente examinada:** `07-vMAR.zip`, SHA-256 `0c62f1460f3ebc1248c487133907c2c721867b15911a3426367ec59fb74c41b6`.

## Línea base y decisión

El ZIP suministrado identifica CMake y `include/vmar/vmar.h` como 0.1.16; la distribución Python es 0.1.16a2. El archivo contiene el código fuente, pero no un historial Git utilizable. Esta candidatura se construyó como carpeta independiente; compárala con el checkout vigente antes de transferir archivos.

| Ficha | Decisión | Evidencia de contrato | Cambio |
|---|---|---|---|
| VM-H01, campo general | R | `vmar_field_fn(t, state, dimension, derivative, context)` y `vmar_step` aceptan dimensión variable y Euler/RK4. El consumidor compone las variables en un único vector. | Ninguno. |
| VM-H02, estado aumentado | R | El campo recibe todos los componentes y un contexto explícito. `test_network_system.c` ya valida un estado neuronal aumentado; los ejemplos independientes prueban la ruta nativa. El mismo contrato admite un estado de otra disciplina sin añadir un solver. | No se añade un compositor ni un integrador alternativo. La convención de bloques pertenece al consumidor y debe documentarse allí. |
| VM-H03, observación de propuestas | C resuelta en esta candidata | `vmar_step` preserva `next_state` ante error, pero no expone cuántas evaluaciones se hicieron realmente; los informes con `field_evaluations` pertenecen a controladores de aprendizaje. `vmar_trace` registra confirmaciones y `vmar_attempt_log` registra intentos, pero el conteo de etapas genérico quedaba a cargo de cada consumidor. | Se añade `vmar_step_observe`: informa estado numérico y llamadas reales; no acepta ni confirma la propuesta. |
| VM-H04, rigidez/eventos | D | La ficha asigna estas funciones a Hybrid. | Fuera de alcance. |

## Contrato nuevo

Para `x' = f(t, x; c)`, `vmar_step_observe` ejecuta exactamente la evaluación Euler/RK4 de `vmar_step` y devuelve el candidato numérico junto con un recibo:

- `status`: estado devuelto por el núcleo;
- `proposal_valid`: uno solo si el integrador terminó correctamente;
- `field_evaluations`: llamadas realmente efectuadas, incluidas las previas a un error;
- `time`, `proposed_time`, `step`: dominio temporal propuesto.

La función no cambia `state`, no avanza el reloj ni confirma la propuesta. Con error, `next_state` permanece sin modificar. El consumidor decide si acepta, registra o aplica el candidato; el mecanismo no incorpora estabilidad, restricciones, seguimiento, realimentación ni política de aprendizaje. El callback sigue sujeto a las reglas de `vmar_step`. El API no declara ABI estable para la línea 0.x.

La interfaz Python `Differential.propose()` entrega un `StepProposal` respaldado por el mismo código C y expone el conteo exacto. Un error del callback se propaga como `VmarError` e informa cuántas evaluaciones ocurrieron antes del fallo.

## Compatibilidad, propiedad y exclusiones

- `vmar_step`, Euler/RK4, `vmar_control_step`, modelos neuronales y selección M0–M3 permanecen sin modificación semántica.
- vMAR conserva la propiedad del integrador y de la medición de evaluaciones; CtrlMov conserva la decisión de control y de confirmación.
- No se cambia ni se actualiza de manera automática el vMAR vendorizado por DinDifMBody 1.0.0.
- No se añaden entrada por intervalos, controladores físicos, LQR, eventos, paso adaptativo, rigidez, integración implícita o DAE.
- La versión 0.2.0 es candidata aditiva de la línea experimental 0.x; requiere C23, ASan/UBSan, consumidor instalado, Python, documentación y aceptación antes de cualquier tag.

## Criterios congelados

1. Campo analítico `x'=-x`: un llamado por paso Euler y cuatro por RK4; el candidato para `h=0.1` queda a menos de `1e-6` de la solución exacta y los valores de prueba de Python concuerdan a seis decimales.
2. Falla del callback en la tercera evaluación RK4: estado del informe de error, conteo 3, candidato no válido y búfer de salida centinela intacto.
3. Salida no finita: `VMAR_ERR_NUMERIC`, conteo 1 en Euler, ningún candidato válido ni escritura parcial.
4. Tiempo final no finito por desbordamiento: error numérico antes de llamar al campo.
5. Consumidor C independiente: instala y encuentra `vmar/step_observation.h`, invoca el símbolo exportado por `vmar::core` y confirma dimensión, cuenta y atomicidad.
6. Regresión: suite C existente, suite Python completa, `vmar_step` sin cambios, paridad de versiones CMake/header/Python, `shasum` del manifiesto.

Estos controles validan la nueva API y las regresiones incluidas; no demuestran estabilidad global, superioridad del integrador ni certificación de todas las composiciones futuras.

