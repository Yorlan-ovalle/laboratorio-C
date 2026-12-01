/* ============================================================================
 * entrada.h - OrientaVida 3.0
 * Capa de entrada robusta (fgets + strtol) y utilidades de texto.
 * Reemplaza a scanf() y a los bucles de validacion heredados del primer
 * parcial: no se cuelga ante EOF, acepta respuestas vacias, rechaza
 * "15abc", drena las lineas largas y avanza con ENTER.
 * ============================================================================ */
#ifndef ENTRADA_H
#define ENTRADA_H

/* Ante EOF (Ctrl+D o entrada redirigida que se acaba) termina en orden. */
void salirPorEOF(void);

/* Lee UNA linea de stdin. Devuelve 1 si hay datos, 0 ante EOF.
   Quita el '\n' y, si la linea no cabe en el buffer, drena el resto.   */
int leerLinea(char *buf, int tam);

/* Texto libre: acepta respuestas VACIAS. Ante EOF termina en orden.    */
void leerCadena(char *destino, int tam);

/* Texto libre que NO acepta vacias (campos que el informe necesita).   */
void leerCadenaObligatoria(char *destino, int tam, const char *replica);

/* Entero validado con strtol: rechaza "", "abc", "15abc" y desbordes.  */
int leerEnteroRango(int min, int max);

/* Pregunta estandar s/n. Devuelve 1 (si) o 0 (no).                     */
int leerSiNo(const char *pregunta);

/* Opcion de menu: imprime una etiqueta y lee un entero en rango.       */
int leerOpcion(const char *etiqueta, int min, int max);

/* Pausa: avanza con ENTER y no se bloquea ante EOF.                    */
void pausar(void);

/* Normaliza texto: minusculas y tildes UTF-8 convertidas (a,e,i,o,u,n).*/
void normalizar(const char *src, char *dst, int tam);

/* Quita ';', '|' y '\r' de una cadena para no romper el CSV.           */
void sanitizarCSV(char *s);

/* Construye una ruta "carpeta/prefijo-id.ext" con limites.             */
void rutaArchivo(const char *carpeta, const char *prefijo,
                 const char *id, const char *ext, char *destino, int tam);

/* Fecha y hora actuales formateadas "AAAA-MM-DD HH:MM".                */
void fechaHora(char *destino, int tam);
/* Fecha actual "AAAA-MM-DD" y fecha desplazada n dias (agenda).        */
void fechaSolo(char *destino, int tam);
void fechaMasDias(char *destino, int tam, int dias);

#endif /* ENTRADA_H */
