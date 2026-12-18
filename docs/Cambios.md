# Cambios en not_menu

Versión anterior [8252276](https://github.com/by-not/not_menu/tree/8252276095beba33061fc1cd637cfaf644b82026). [Comparar con main](https://github.com/by-not/not_menu/compare/8252276095beba33061fc1cd637cfaf644b82026...main).

- Antes se volvía a dibujar la página al añadir elementos. Ahora se prepara la lista y se presenta al finalizar. Al navegar se reutilizan las filas compatibles.
- El almacenamiento dinámico con YSI es opcional. Se añadieron contadores de memoria, caché de vistas 3D y carga diferida.
- El control de PC se configura por separado de la selección táctil para Android.

## Migración y prueba

Revisa que cada ruta de construcción termine con `FinalizePlayerMenu`. Recompila y compara las órdenes `/corta`, `/lista` y `/modelos` de `demo.pwn` en un entorno aislado.

Al abrir 1,000 opciones en la prueba de servidor, las llamadas para mostrar TextDraws bajaron de 2,351 a 29 y las configuraciones de modelo de 103 a 1. El ensayo mide llamadas de Pawn. Para medir FPS se necesita un cliente real. Consulta las [mediciones y condiciones](https://github.com/by-not/not_menu/blob/main/RENDIMIENTO.md).
