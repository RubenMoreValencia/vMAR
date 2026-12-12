# EQ-F2 — Contratos formales y criterios de cierre

**Contrato:** `VMAR-EQ-F2-CORE/0.2`  
**Origen:** `EQUDIF.DSNeuralRNAS_0.2.0.27_F20L33_HF1.zip` (SHA-256: `e4279f6b5d8cd2103b0679130a8ef6a84ed91b88811a9e69bc0d8763583a74ae`)  
**Control:** banco fijo `cases/EQ_F1_BANCO.csv` (18 casos).

## 1. Contratos matemáticos

**C1 — Euler escalar.** Para `y'=f(x,y)` con estado inicial `(x0,y0)` y `N > 0` definido explícitamente por el llamador:

\[
h=(x_1-x_0)/N, \qquad y_{k+1}=y_k+h f(x_k,y_k).
\]

Euler requiere `N` llamadas al campo. No se afirma convergencia de cuarto orden para esta familia. El parámetro por defecto histórico `paso=0.05` es propiedad del contrato R, no de la API C: el código nativo recibe `steps` explícito.

**C2 — Orden superior.** Para `a_n y^(n)+…+a_1 y'+a_0 y=b`, con `2<=n<=12` y `a_n != 0`, se construye el sistema acompañante:

\[
u=(y,y',…,y^{(n-1)}), \qquad
u'_i=u_{i+1}, \qquad
u'_n=(b-\sum_{j=0}^{n-1}a_j u_{j+1})/a_n.
\]

Se requieren exactamente n condiciones iniciales para un mismo x0, sin duplicados. El orden del estado no se modifica para observar, graficar o registrar.

**C3 — Ecuación editable.** Para `a(x)y''+b(x)y'+c(x)y=g(x)`:

\[
u'=(u_2, [g(x)-b(x)u_2-c(x)u_1]/a(x)).
\]

Se comprueba que `|a(x)| > 1e-10` sobre una malla de 101 puntos en el intervalo; en cada evaluación se rechaza el denominador singular. Las referencias `exp`, `sin` y `reciprocal` se aceptan solo si satisfacen las condiciones iniciales y su residuo en la malla, dentro de `1e-8`.

**C4 — RK4 clásico.** Para `u'=F(x,u)`:

\[
\begin{aligned}
k_1&=F(x_k,u_k),\\
k_2&=F(x_k+h/2,u_k+hk_1/2),\\
k_3&=F(x_k+h/2,u_k+hk_2/2),\\
k_4&=F(x_k+h,u_k+hk_3),\\
u_{k+1}&=u_k+\tfrac{h}{6}(k_1+2k_2+2k_3+k_4).
\end{aligned}
\]

Las rutas de orden superior y editable invocan exactamente `4N` campos para la integración. Orden superior ejecuta `N+1` evaluaciones *posteriores* de reporte, contadas por separado; editable registra cero evaluaciones posteriores. No se mezclan ambos costos.

## 2. Seguridad, exactitud y responsabilidad

- Gramática cerrada; las cadenas del usuario son **datos**, nunca código ejecutable.
- Entrada finita, pasos `1..100000`; editable `4..100000`.
- Propiedad de memoria explícita. La creación y la integración no mutan objetos del llamador ni un estado global.
- Rechazos C con código de estado estable; `parse`, `ir` e `integrate` representan la etapa de rechazo para paridad, sin exigir igualdad de mensajes con R.
- Una referencia ausente implica **error analítico no evaluable**, nunca valor numérico cero.
- La malla y tolerancias del banco son controles de validación, no garantías universales de estabilidad de integración.

## 3. Matriz de verificación

| Contrato | Casos | Criterio |
| --- | --- | --- |
| Euler explícito | EUL_01, EUL_02 | Estado inicial exacto, N llamadas, error analítico consistente con primer orden |
| Orden superior RK4 | ORD_H3, ORD_H4, ORD_H4_SEC | Estados `u1..un`, `4N` y `N+1` llamadas separadas, error numérico frente a solución analítica |
| Coeficientes editables RK4 | EDIT_H7, EDIT_H8, EDIT_H9 | Referencias registradas verificadas, `4N` llamadas, conservación del orden de estados |
| Sin referencia | EDIT_NOREF | No inventar solución exacta ni error cero |
| Rechazos | EUL_BAD_STEP, ORD_BAD_ORDER, ORD_BAD_IC, EDIT_CODE, EDIT_FUN, EDIT_POWER, EDIT_SINGULAR, EDIT_ZERO_LEAD, EDIT_WRONG_REF | Rechazo en etapa equivalente a R |

La paridad compara **cada par de estados** por `(case_id, method, step_index, state_name)`:

\[
|u^R-u^C| \le 10^{-10}+10^{-8}\max(|u^R|,|u^C|).
\]

También exige coordenadas dentro de tolerancia, igualdad de categorías de aceptación/rechazo y costos de campo desagregados. No basta una coincidencia visual o de valores finales.

## 4. Gate de cierre

1. Compilación estática y compartida C23 en CLion/macOS (`CMake`, `make`).
2. CTest y test nativo con todos los contratos.
3. Emisor nativo reproduce 18 casos, 2.513 filas de estados, 9 rechazos esperados.
4. Oráculo original R ejecutado independientemente para el mismo banco, en carpeta separada.
5. `compare_eq_f2()` da PASS con las tolerancias declaradas; se conservan CSV, logs, sesión de RStudio y SHA-256.

Solo con los cinco puntos se puede **cerrar EQ-F2**. El proyecto no necesita bibliotecas léxico-semánticas para ejecutar estos casos. Para EQ-F3 se reserva `FormalProblem.v1` y una ABI de interoperabilidad, sujeta a contratos propios.
