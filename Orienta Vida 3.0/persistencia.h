/* ============================================================================
 * persistencia.h - OrientaVida 3.0
 * Guardado y carga del portafolio con UNA SOLA tabla de campos, historial
 * CSV con escape correcto, IDs unicos y derecho de supresion.
 * ============================================================================ */
#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "datos.h"

/* Crea la carpeta resultados/ si no existe. Devuelve 1 si esta lista. */
int prepararCarpetaResultados(void);

/* Genera el siguiente ID de estudiante (EST-###) revisando los
   portafolios existentes y el historial: maximo + 1, nunca repetido.  */
void siguienteIdEstudiante(char *destino, int tam);

/* Guarda el portafolio con la tabla CAMPOS (clave|valor).
   Solo escribe si hay permiso efectivo. Devuelve 1 si guardo.         */
int guardarPortafolio(const Estudiante *e);

/* Carga un portafolio por ID. Recalcula los resultados desde las
   respuestas (la forma recomendada por el docente para no perder
   datos). Devuelve 1 si cargo, 0 si no existe el archivo.             */
int cargarPortafolio(Estudiante *e, const char *idEst);

/* Registra la sesion en resultados/historial.csv con escape CSV
   (comillas) y respetando el permiso efectivo. Devuelve 1 si escribio. */
int registrarHistorial(const Estudiante *e);

/* Elimina el portafolio del ID y sus filas del historial (derecho de
   supresion que el consentimiento promete). Devuelve filas borradas.  */
int borrarDatos(const char *idEst);

/* Numero de sesiones registradas de un estudiante en el historial.    */
int contarSesiones(const char *idEst);

#endif /* PERSISTENCIA_H */
