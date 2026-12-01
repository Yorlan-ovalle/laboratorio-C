/* ============================================================================
 * informe.h - OrientaVida 3.0
 * Presentacion: informe unico para pantalla y archivo, exportacion con
 * anonimato real, seguimiento, estadisticas grupales, base de evidencias
 * y asistente OrientaBot de reglas.
 * ============================================================================ */
#ifndef INFORME_H
#define INFORME_H

#include <stdio.h>
#include "datos.h"

/* Muestra el informe completo en pantalla (usa escribirInforme).      */
void mostrarInforme(const Estudiante *e);

/* Escribe el informe en el stream dado. La MISMA funcion sirve para
   stdout y para el archivo, de modo que pantalla y archivo nunca se
   contradicen (docente 2.1/2.7). modoAnon=1 omite datos personales.   */
void escribirInforme(FILE *f, const Estudiante *e, int modoAnon);

/* Exporta el informe a resultados/informe_<ID>_<fecha>.txt, en modo
   anonimo u objetivo segun lo que elija el usuario.                   */
void exportarInforme(const Estudiante *e);

/* Evolucion del estudiante actual leyendo su portafolio e historial.  */
void verSeguimiento(const Estudiante *e);

/* Estadisticas grupales para el orientador (CSV con strchr, no strtok,
   desviacion muestral n-1 y advertencia si n < 5).                    */
void estadisticasGrupales(void);

/* Lista y consulta la base de evidencias (datos/evidencias.txt),
   generada desde la matriz investigaciones.xlsx.                      */
void mostrarEvidencias(void);

/* Asistente de reglas "OrientaBot" (sin IA: respuestas fijas).        */
void orientaBot(void);

#endif /* INFORME_H */
