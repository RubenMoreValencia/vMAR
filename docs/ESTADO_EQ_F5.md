# Estado de aceptación — EQ-F5 / vMAR.EQUDIF 0.5.0.dev1

**Estado técnico:** aceptación macOS aprobada según las ejecuciones registradas.

| Control | Resultado |
|---|---:|
| EQ-F4, oráculo R independiente | PASS: 6 casos, 3.006 estados; diferencia máxima 5.551e-17 |
| EQ-F4, figura matemática | Generada |
| EQ-F5, oráculo R independiente | PASS |
| C23 Release, CTest | PASS: 9/9 |
| C23 ASan/UBSan, CTest | PASS: 9/9 |
| Consumidor C instalado | PASS: 1/1 |
| Campo consumido por vMAR | PASS: 1/1 |
| Pruebas Python | PASS: 21/21 |
| Banco nativo para el oráculo R | 82 líneas |
| Hashes de fuentes y evidencias EQ-F5 | Verificar de nuevo después de actualizar esta documentación |

La versión permanece como candidata de desarrollo **0.5.0.dev1**. No es todavía una etiqueta estable ni un release. Antes del commit, integrar el contenido en el clon real, conservar `.git`, revisar el diff contra la versión remota y verificar licencias y procedencia. Los logs locales de aceptación pueden mantenerse fuera del repositorio; la carpeta fuente conserva los contratos, scripts y documentación reproducible.
