/* ============================================================================
 * escalas.h - OrientaVida 3.0
 * Escala breve de adaptabilidad (exploratoria), termometro de certeza
 * vocacional y plan de accion con agenda de seguimiento.
 * ============================================================================ */
#ifndef ESCALAS_H
#define ESCALAS_H

#include "datos.h"

/* Aplica los 12 items (lectura validada) y calcula la escala.
   Separacion de responsabilidades exigida por el docente:
   aplicarEscala (lee) -> calcularAdaptabilidad (calcula) ->
   mostrarAdaptabilidad (presente).                                    */
void aplicarEscala(Estudiante *e);
void calcularAdaptabilidad(Estudiante *e);
void mostrarAdaptabilidad(const Estudiante *e);

/* Termometro de certeza vocacional 0-10 (indicador descriptivo del
   cambio inmediato; NO demuestra efectividad a largo plazo).          */
void pedirTermometro(const char *frase, int *valor);

/* Plan de accion: 3 acciones segun el area dominante + agenda con
   fechas reales (dia 14, semana 6 y semana 12).                       */
void construirPlanAccion(Estudiante *e);

#endif /* ESCALAS_H */
