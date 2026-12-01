/* ============================================================================
 * datos.h - OrientaVida 3.0
 * Tipos, constantes y tablas de conocimiento compartidas por los modulos.
 *
 * Proyecto de grupo - Universidad del Cauca (Popayan, Colombia), 2026.
 * Evolucion unificada de OrientaVida 2.0, ORIENTAC 2.1, SofiaInnovadora y
 * Orientador Aumentado 2.0 segun la retroalimentacion del docente
 * (documento "correcciones codigo") y la matriz de 53 investigaciones
 * registrada en "investigaciones.xlsx".
 * ============================================================================ */
#ifndef DATOS_H
#define DATOS_H

#include <stddef.h>

/* ------------------------------------------------------------------ */
/* Constantes generales                                               */
/* ------------------------------------------------------------------ */
#define NUM_AREAS     6      /* areas RIASEC (R I A S E C)                */
#define NUM_ITEMS_AD  12     /* items de la escala de adaptabilidad       */
#define NUM_DIM_AD    4      /* dimensiones de adaptabilidad              */
#define NUM_CARRERAS  19     /* catalogo de carreras del recomendador     */
#define NUM_TEXTOS    8      /* campos narrativos que alimentan el motor  */
#define EVID_TAM      200    /* texto maximo de una nota de evidencia     */
#define NOMBRE_TAM    80
#define ID_TAM        16
#define FECHA_TAM     32
#define RUTA_TAM      200
#define CARPETA_DATOS "datos"        /* archivos de conocimiento          */
#define CARPETA_RES   "resultados"   /* archivos que genera la aplicacion */
#define ARCH_HISTORIAL "resultados/historial.csv"
#define ARCH_EVIDENCIAS "datos/evidencias.txt"
#define ARCH_OFERTA    "datos/oferta_regional.txt"
#define MAX_OFERTA    200    /* programas maximos en el catalogo regional */
#define MAX_FILA_CSV  4096
#define NUM_COLS_HIST 24     /* columnas del historial CSV                */

/* ------------------------------------------------------------------ */
/* Estructura principal: una sesion completa de orientacion           */
/* Vive en main() y viaja SIEMPRE por puntero (sin globales mutables). */
/* ------------------------------------------------------------------ */
typedef struct {
    /* Identificadores unicos (docente: homonimos e IDs repetidos) */
    char idEst[ID_TAM];      /* EST-001                                   */
    char idSesion[ID_TAM];   /* SES-001                                   */

    /* Permisos de tratamiento de datos (Ley 1581 de 2012)          */
    int consentimiento;      /* acepto participar (1/0)                   */
    int anonimo;             /* modo anonimo para archivos (1/0)          */
    int autorizacionRep;     /* autorizacion del representante legal      */
    int guardarDatos;        /* permiso EFECTIVO: escribe archivos (1/0)  */

    /* Seccion 1: datos generales                                   */
    char fecha[FECHA_TAM];
    char nombre[NOMBRE_TAM];
    int  edad;
    char genero;             /* f / m / x (x = prefiero no decir)         */
    char grado[40];
    char institucion[NOMBRE_TAM];
    char orientador[NOMBRE_TAM];
    char modalidad;          /* i = individual, g = grupal                */
    char motivo[200];

    /* Seccion 2: modelos a seguir                                  */
    char modelos[3][100];
    char cualidades[3][200];
    int  nModelos;

    /* Seccion 3: contenidos favoritos                              */
    char contenido[200];
    char atractivo[200];
    char evita[200];
    char canal[200];

    /* Seccion 4: historia favorita                                 */
    char historia[100];
    char trama[300];
    char inicioFin[200];
    char parecidoVida[300];

    /* Seccion 5: lema personal                                     */
    int  tieneLema;
    char lema[200];
    char significadoLema[300];

    /* Seccion 6: recuerdos tempranos                               */
    char recuerdos[3][300];
    char sentimientos[3][200];
    char titulos[3][80];
    int  nRecuerdos;

    /* Seccion 7: materias, tiempo libre y talento                  */
    char materiaFav[200];
    char porQueMateria[300];
    char materiaDif[200];
    char tiempoLibre[300];
    char talento[300];

    /* Seccion 8: proyecto de vida y campos de interes              */
    char yoSoy1[200];
    char yoSoy2[200];
    char yoSoy3[200];
    char problema[300];
    char campos[3][80];      /* se reutilizan para la cobertura regional  */
    int  nCampos;
    char proximoPaso[300];

    /* Resultados del motor explicable (recalculados al cargar)     */
    int  perfil[NUM_AREAS];  /* puntos R I A S E C                        */
    int  matEvid[NUM_AREAS][NUM_TEXTOS]; /* evidencia por area x campo    */
    char dominante;          /* 'R'..'C', '-' si no hay perfil            */
    int  totalPerfil;

    /* Escala de adaptabilidad (exploratoria, inspirada en CAAS)     */
    int  adapt[NUM_ITEMS_AD];      /* respuestas 1..5                     */
    int  adaptDims[NUM_DIM_AD];    /* 0..100 por dimension                */
    int  adaptTotal;               /* 0..100 (promedio de dimensiones)    */
    int  adaptHecha;               /* 1 si la escala ya fue aplicada      */

    /* Recomendaciones (top 3) y cobertura regional                 */
    int  top[3];             /* indices de BASE_CARRERAS, -1 si no hay    */
    double afin[3];          /* afinidad en porcentaje                    */
    int  cobertCoincide[3];  /* 1 si el campo i tiene oferta regional     */
    int  cobertura;          /* 0..100: coincide*100/campos escritos      */

    /* Termometro de certeza vocacional (indicador descriptivo)      */
    int  certezaPre;         /* 0..10                                     */
    int  certezaPost;        /* 0..10                                     */

    /* Plan de accion (3 acciones) y agenda de seguimiento          */
    char plan[3][EVID_TAM];
    int  nPlan;
    char agenda[3][FECHA_TAM]; /* dia 14, semana 6, semana 12             */
} Estudiante;

/* ------------------------------------------------------------------ */
/* Catalogo de carreras del recomendador explicable                   */
/* ------------------------------------------------------------------ */
typedef struct {
    char nombre[56];
    char codigo[4];          /* 3 letras RIASEC en orden de peso 3-2-1    */
    char claves[240];        /* palabras clave (comparadas por palabra)   */
    char nota[150];          /* descripcion + competencia humana (E14)    */
    int  exposicion;         /* 0 BAJO, 1 MODERADO, 2 ALTO (categorias)   */
} Carrera;

extern const Carrera BASE_CARRERAS[NUM_CARRERAS];

/* ------------------------------------------------------------------ */
/* Tablas de conocimiento RIASEC y adaptabilidad                      */
/* ------------------------------------------------------------------ */
extern const char LETRAS[NUM_AREAS + 1];
extern const char *NOM_AREA[NUM_AREAS];
extern const char *CLAVES_AREA[NUM_AREAS];
extern const char *ITEMS_ADAPT[NUM_ITEMS_AD];
extern const char *NOM_DIM_AD[NUM_DIM_AD];
extern const char *NOM_TEXTOS[NUM_TEXTOS];   /* campos que el motor analiza */
extern const int   PESO_TEXTOS[NUM_TEXTOS];  /* peso declarado por campo    */
extern const int   DIM_ITEM_AD[NUM_ITEMS_AD];/* dimension de cada item      */

/* Genero en texto largo (para informes) */
const char *generoTexto(char genero);
/* Codigo anonimo determinista derivado del ID (ANON-####): usado en
   informes y archivos cuando el modo anonimo esta activo.             */
void codigoAnonimo(const Estudiante *e, char *destino, int tam);
/* Version a partir del numero de ID (para borrado por ID).           */
void codigoAnonimoDeNumero(int num, char *destino, int tam);
/* Nombre de la categoria de exposicion a la automatizacion */
const char *exposicionTexto(int nivel);
/* Titulo corto de una carrera (sin parte entre parentesis) */
void tituloCarrera(const char *nombre, char *destino, int tam);

#endif /* DATOS_H */
