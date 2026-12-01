/* ============================================================================
 * motor.h - OrientaVida 3.0
 * Motor explicable de perfil y recomendaciones (reglas transparentes, NO
 * inteligencia artificial ni caja negra). Cada puntaje conserva la evidencia
 * que lo produjo: que palabra, en que campo y con que peso.
 * ============================================================================ */
#ifndef MOTOR_H
#define MOTOR_H

#include "datos.h"

#define EVIDENCIA_TAM 160   /* texto de evidencia por area               */
#define CLAVES_TAM    300   /* buffer para tokenizar listas de claves    */
#define PALBRA_TAM    64

/* Analiza TODOS los campos narrativos y llena perfil, la matriz de
   evidencia por area x campo, el area dominante y el total de puntos. */
void calcularPerfil(Estudiante *e);

/* Copia la evidencia de un area: palabras encontradas y campos.       */
void evidenciaArea(const Estudiante *e, int area, char *destino, int tam);

/* Ordena indices de areas por puntaje descendente (insercion estable:
   en empates gana el orden clasico R-I-A-S-E-C, es una regla declarada). */
void ordenarAreas(int orden[], const int puntos[], int n);

/* Calcula las 3 recomendaciones con afinidad % y guardo indices.      */
void calcularRecomendaciones(Estudiante *e);

/* Texto de justificacion de una recomendacion (para pantalla/archivo). */
void justificacionRecomendacion(const Estudiante *e, int idx,
                                char *destino, int tam);

/* Devuelve 1 si la carrera idx fue mencionada por el estudiante en sus
   campos de interes o su proximo paso (coincidencia por palabra).     */
int mencionoCarrera(const Estudiante *e, int idx);

/* Cobertura regional: compara los campos escritos con el catalogo
   cargado desde datos/oferta_regional.txt. Devuelve el numero de
   programas del catalogo. Llena e->cobertCoincide[] y e->cobertura.   */
int calcularCobertura(Estudiante *e, char catalogo[][160],
                      char instituciones[][64], int nCatalogo);

/* Carga el catalogo regional desde el archivo de texto.
   Formato por linea:  institucion | programa  (# = comentario).
   Devuelve el numero de programas cargados (0 si no hay archivo).     */
int cargarOfertaRegional(char catalogo[][160], char instituciones[][64]);

/* Localiza un programa del catalogo dado un campo de interes.
   Regla declarada: los conjuntos de palabras significativas (>=4
   letras, sin conectores) de campo y programa deben ser IGUALES en
   ambas direcciones; asi "medicina veterinaria" NO coincide con
   "medicina" y "de" no coincide con nada (hallazgos H8/H9).           */
int buscarPrograma(const char *campo, char catalogo[][160],
                   char instituciones[][64], int nCatalogo,
                   char *programa, int tamProg, char *institucion, int tamInst);

#endif /* MOTOR_H */
