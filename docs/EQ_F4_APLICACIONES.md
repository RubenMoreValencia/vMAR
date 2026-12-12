# EQ-F4 — Aplicaciones dinámicas y contrastes matemáticos

**Contrato experimental:** `VMAR-EQ-F4-APPLIED/1.0`  
**Núcleo:** EQ-F2 C23 (sin modificaciones)  
**ABI:** EQ-F3 FFI 1.0 (sin modificaciones)  
**Propósito:** evaluar escenarios dinámicos y propiedades matemáticas verificables mediante consumidores C/Python y oráculo R independiente.

## Pregunta principal

¿Puede un consumidor del ecosistema proponer parámetros matemáticos distintos, observar cambios en la dinámica y contrastar propiedades invariantes sin alterar el núcleo nativo ni confundir la dinámica física con la dinámica del aprendizaje?

## 1. Oscilador amortiguado

Para el banco `OSC_Z015`, `OSC_Z100`, `OSC_Z150`:

\[
y'' + 2\zeta\omega y' + \omega^2 y = 0,
\quad y(0)=1,\quad y'(0)=0,\quad \omega=1.
\]

Se comparan `ζ=0.15` (subamortiguado), `ζ=1.0` (crítico) y `ζ=1.5` (sobreamortiguado) en `t∈[0,10]`, `N=500`, con RK4 sobre el estado original `(y,y')`.

Referencia analítica:

- Si `0<=ζ<1`, `q=sqrt(1-ζ²)`, entonces `y(t)=exp(-ζωt)[cos(ωqt)+(ζ/q)sin(ωqt)]`.
- Si `ζ=1`, `y(t)=exp(-ωt)(1+ωt)`.
- Si `ζ>1`, `r1,2=ω(-ζ ± sqrt(ζ²-1))`, entonces `y(t)=(-r2 exp(r1t)+r1 exp(r2t))/(r1-r2)`.

Para la energía física

\[
E(t)=\tfrac12\left(y'(t)^2+\omega^2 y(t)^2\right),
\qquad \frac{dE}{dt}=-2\zeta\omega y'(t)^2\le0.
\]

La no-crecencia de energía bajo amortiguamiento se contrasta sobre toda la trayectoria. Esta energía es una propiedad **del sistema dinámico físico**, no un *proxy* de la pérdida de aprendizaje de `vMAR.ML`.

## 2. Respuesta forzada

Para `FORCE_A000`, `FORCE_A050`, `FORCE_A100`:

\[
y''+0.4y'+y=A\sin(t),\quad y(0)=y'(0)=0,
\qquad A\in\{0,0.5,1\}.
\]

La identidad observacional de balance energético es:

\[
E(t)-E(0)=\underbrace{\int_0^t A\sin(s)y'(s)\,ds}_{W(t)}-
\underbrace{\int_0^t 0.4\,y'(s)^2\,ds}_{D(t)}.
\]

Los dos integrales son aproximados mediante trapecios **sobre los estados C23 ya calculados**. Estas operaciones de reporte no se suman a las `4N` evaluaciones de campo del integrador. Con fuerza externa, la energía puede aumentar; esto es un comportamiento dinámico admisible, no un fallo.

La linealidad con condiciones iniciales cero implica `y_A= A*y_1` y, para `A=1` frente a `A=0.5`, una razón de energía final de aproximadamente `4`.

No se registra referencia exacta en estos tres casos forzados; su ausencia se representa con un valor **vacío/NA**, no con error exacto cero.

## 3. Banco, resultados y oráculos

| Evidencia | Contrato |
| --- | --- |
| `cases/EQ_F4_APPLIED.csv` | Seis casos fijos, todos con paso `h=0.02` y 500 pasos |
| `applied_states_f4.csv` | 3.006 registros con `y`, `y'`, energía, exactitud cuando existe, trabajo, disipación y residuo |
| `applied_summary_f4.csv` | Seis resultados finales, máximo error, monotonía observada, costo de campo y refinamiento de malla |
| `reference/oracle_applied_EQ_F4.R` | Integrador RK4 independiente en base R; no carga C, Python, ni los valores C como referencia |
| `reference/run_in_RStudio_EQ_F4.R` | Compara todas las claves/variables numéricas con `atol=1e-10`, `rtol=1e-8` |
| `reference/plot_in_RStudio_EQ_F4.R` | Figura con regímenes de oscilación, energías, fuerza y balance |

Se exige comparar todos los estados y derivados, incluidos los observables energéticos. Los valores de error ausente deben permanecer ausentes en ambas implementaciones.

## 4. Integración con el ecosistema

El ejemplo `examples/python/05_optional_vmar_differential.py` compara los estados finales de dos casos bajo el integrador `vMAR.Differential` cuando dicha biblioteca ya está instalada. El adaptador es opcional: la biblioteca `vMAR.EQUDIF` no depende de `vMAR.Differential` para funcionar.

Las futuras bibliotecas `vMAR.Lexico`, `vMAR.PLN` y `vMAR.ML` pueden producir o consumir observaciones mediante `FormalProblem.v1` y archivos de resultados, pero el presente estudio no implementa aprendizaje ni descubre ecuaciones a partir de datos. No se atribuye esa capacidad a EQ-F4.

## 5. Cierre de un solo hito

1. Compilación C23 estática/compartida y CTest sobre contratos F2, FFI F3 y dinámica aplicada F4.
2. Ejemplo C parametrizado y pruebas Python incluidas las propiedades analíticas y energía.
3. Emisión de seis casos y 3.006 estados a través de la FFI C23.
4. Paridad **independiente** R–C23 de estados, energía, trabajo y disipación, conservando NA.
5. Visualización RStudio y evidencia SHA-256.
6. Publicación preparada con README bilingüe, MIT, `CITATION.cff`, ejemplos y verificación de instalación.

La aprobación conjunta evita descomponer pequeños cambios numéricos en fases interminables. La aplicabilidad está demostrada **para estos problemas y condiciones definidas**, sin extrapolación a cualquier familia de EDO.
