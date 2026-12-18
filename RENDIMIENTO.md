# Rendimiento de not_menu

Comparación con el commit 8252276. Sustituye not_menu.inc y recompila el gamemode. Conserva la secuencia ShowPlayerMenu, altas y una llamada a FinalizePlayerMenu al terminar. Si agregas más opciones después, vuelve a finalizar. Un menú vacío se cierra y devuelve 0. Con las cabeceras modernas de open.mp, define SAMP_COMPAT antes de incluir a_samp para compilar en modo compatible.

## Qué causaba trabajo extra

AddPlayerMenuItemModel repintaba la página visible cuando se llenaba, al comenzar cada página adicional y al alcanzar el límite configurado. FinalizePlayerMenu volvía a construirla. Con 1,000 elementos se procesaba 102 veces la misma vista, incluido el modelo seleccionado. Al navegar, la ruta del teclado recreaba los componentes dinámicos en cada paso.

Ahora la lista se construye al finalizar. Se reutilizan las filas mientras la altura y la barra de navegación se mantengan iguales. Dentro de una página se actualizan el resaltado anterior y el nuevo, el contador y los detalles. Pasar a una última página más corta todavía requiere ajustar la geometría. Preparar los datos de N opciones sigue costando O(N). Los arrays se reservan por jugador y por opción, por lo que aumentar los límites incrementa la memoria del servidor.

## Mediciones

Servidor local open.mp 1.6.7.3218 con NPC, Pawn 3.10.10, 10 filas visibles, descripción, modelo y descripción de modelo. Se contaron llamadas desde Pawn. Estas cifras no miden paquetes, tiempo de fotograma ni FPS.

| Operación | Original | Optimizado |
|---|---:|---:|
| Mostrar TD al abrir 24 opciones | 97 | 29 |
| Mostrar TD al abrir 1,000 | 2,351 | 29 |
| Cambiar texto al abrir 1,000 | 1,428 | 14 |
| Configurar modelo al abrir 1,000 | 103 | 1 |
| Crear / destruir TD al abrir 1,000 | 47 / 17 | 30 / 0 |
| Crear / destruir al mover de índice 0 a 1 | 17 / 17 | 0 / 0 |
| Mostrar TD al mover de índice 0 a 1 | 24 | 5 |

## Repetir las pruebas

- Compila benchmark.pwn con las cabeceras clásicas de samp-stdlib y pawn-stdlib. Ejecútalo como gamemode en un servidor local open.mp con max_players de 64 o menos y max_bots de al menos 1. Revisa las líneas BENCH y cualquier FAIL. Para medir la versión anterior, usa el include de 8252276 y compila con BASELINE=1, que omite las pruebas específicas del cambio.
- Para probar con un jugador real, compila demo.pwn como gamemode aparte con max_players de 64 o menos. Compara /corta (24), /lista (1,000) y /modelos (1,000 con vista 3D). Mide los tiempos de fotograma en el cliente al abrir varias veces y al recorrer páginas. El tiempo de consola solo cubre el servidor. Si el tirón aparece solo en /modelos, compara la primera apertura con las siguientes para aislar el coste de cargar la vista 3D.
- Los límites ampliados solo se usan en los programas de prueba. El include conserva sus valores por defecto.

## Pruebas de la versión con memoria dinámica

Las cifras anteriores documentan la primera optimización. Con la espera por defecto, la prueba estática de 1,000 opciones mantiene 30 creaciones, 29 llamadas a Show y una configuración del modelo al abrir. Al cambiar de fila registra 4 llamadas inmediatas a Show, una a Hide y cero cambios inmediatos de modelo.

Usa cada .pwn de prueba como gamemode independiente en un servidor local open.mp con max_players de 64 o menos y max_bots de al menos 1. Compila con las cabeceras clásicas de SA-MP. Las pruebas dinámicas requieren YSI. stress.pwn comprueba 512 opciones, 1,000 ciclos, caché, navegación y desconexión. lowmem.pwn fuerza dos fallos esperados con 1 KiB y prueba la reapertura. pc0.pwn y pc1.pwn simulan las plataformas. Comprueba que el registro contenga BENCH done y ninguna línea FAIL. No ejecutes estas pruebas en producción.
