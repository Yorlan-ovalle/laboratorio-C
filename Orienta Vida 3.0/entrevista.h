/* ============================================================================
 * entrevista.h - OrientaVida 3.0
 * Consentimiento informado (Ley 1581 de 2012) y entrevista narrativa de
 * diseno de vida en secciones separadas (docente: nada de funciones de
 * 200 lineas que mezclan captura, calculo y persistencia).
 * ============================================================================ */
#ifndef ENTREVISTA_H
#define ENTREVISTA_H

#include "datos.h"

/* Calcula el permiso efectivo de guardado a partir del consentimiento,
   la edad y la autorizacion del representante legal.                  */
void calcularPermisoEfectivo(Estudiante *e);

/* Solicita consentimiento, modo anonimo y (si es menor de edad) la
   autorizacion del representante legal.                               */
void pedirConsentimiento(Estudiante *e);

/* Seccion 1: datos generales con ID unico de estudiante y sesion.     */
void seccionDatos(Estudiante *e);

/* Secciones narrativas 2 a 8. Todas permiten respuestas vacias.       */
void seccionModelos(Estudiante *e);
void seccionContenidos(Estudiante *e);
void seccionHistoria(Estudiante *e);
void seccionLema(Estudiante *e);
void seccionRecuerdos(Estudiante *e);
void seccionMaterias(Estudiante *e);
void seccionCierre(Estudiante *e);

/* Aplica la entrevista completa en orden. Devuelve 1 si se completo.  */
int aplicarEntrevista(Estudiante *e);

#endif /* ENTREVISTA_H */
