/* ============================================================================
 * persistencia.c - OrientaVida 3.0
 * Persistencia robusta con tabla unica de campos.
 *
 * Correcciones aplicadas segun el docente:
 *  - H3/H4 (2.1): guardar y cargar usan la MISMA tabla CAMPOS, declarada
 *    con offsetof, por lo que ya no se pierden campos ni se desalinean
 *    las dos listas de claves.
 *  - H5 (2.6): aplicarValor() valida longitud e indices; una linea
 *    "adapt14|99" del archivo se IGNORA en lugar de escribir fuera del
 *    arreglo. Las claves desconocidas se cuentan y se reportan.
 *  - 2.6: los archivos se nombran por ID (EST-###) y no por nombre,
 *    para que homonimos no se sobrescriban y el anonimato sea real.
 *  - 2.2: registrarHistorial() devuelve un codigo de resultado.
 *  - 3.6: el CSV escapa comillas y trae encabezado; el parseo del
 *    historial (en informe.c) usa strchr y no strtok, conservando
 *    campos vacios.
 * ============================================================================ */
#define _POSIX_C_SOURCE 200809L
#include "persistencia.h"
#include "entrada.h"
#include "motor.h"
#include "escalas.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <dirent.h>

#ifdef _WIN32
#include <direct.h>
#define CREAR_CARPETA(p) _mkdir(p)
#else
#include <sys/stat.h>
#define CREAR_CARPETA(p) mkdir(p, 0777)
#endif

/* ------------------------------------------------------------------ */
/* TABLA UNICA DE CAMPOS: sirve para guardar Y para cargar.           */
/* tipo: 't' texto acotado, 'i' entero, 'c' un caracter.              */
/* ------------------------------------------------------------------ */
typedef struct {
    const char *clave;
    size_t offset;
    size_t tam;      /* tamano del buffer para 't' */
    char   tipo;
} Campo;

#define CAMPO_TXT(campo)  { #campo, offsetof(Estudiante, campo), sizeof(((Estudiante *)0)->campo), 't' }
#define CAMPO_INT(campo)  { #campo, offsetof(Estudiante, campo), 0, 'i' }
#define CAMPO_CHR(campo)  { #campo, offsetof(Estudiante, campo), 0, 'c' }

static const Campo CAMPOS[] = {
    /* identificadores y permisos */
    CAMPO_TXT(idEst),       CAMPO_TXT(idSesion),      CAMPO_TXT(fecha),
    CAMPO_INT(consentimiento), CAMPO_INT(anonimo),   CAMPO_INT(autorizacionRep),
    /* datos generales */
    CAMPO_TXT(nombre),      CAMPO_INT(edad),          CAMPO_CHR(genero),
    CAMPO_TXT(grado),       CAMPO_TXT(institucion),   CAMPO_TXT(orientador),
    CAMPO_CHR(modalidad),   CAMPO_TXT(motivo),
    /* modelos */
    CAMPO_TXT(modelos[0]),  CAMPO_TXT(cualidades[0]), CAMPO_INT(nModelos),
    CAMPO_TXT(modelos[1]),  CAMPO_TXT(cualidades[1]),
    CAMPO_TXT(modelos[2]),  CAMPO_TXT(cualidades[2]),
    /* contenidos */
    CAMPO_TXT(contenido),   CAMPO_TXT(atractivo),     CAMPO_TXT(evita),
    CAMPO_TXT(canal),
    /* historia */
    CAMPO_TXT(historia),    CAMPO_TXT(trama),         CAMPO_TXT(inicioFin),
    CAMPO_TXT(parecidoVida),
    /* lema */
    CAMPO_INT(tieneLema),   CAMPO_TXT(lema),          CAMPO_TXT(significadoLema),
    /* recuerdos */
    CAMPO_TXT(recuerdos[0]), CAMPO_TXT(sentimientos[0]), CAMPO_TXT(titulos[0]),
    CAMPO_TXT(recuerdos[1]), CAMPO_TXT(sentimientos[1]), CAMPO_TXT(titulos[1]),
    CAMPO_TXT(recuerdos[2]), CAMPO_TXT(sentimientos[2]), CAMPO_TXT(titulos[2]),
    CAMPO_INT(nRecuerdos),
    /* materias y tiempo libre */
    CAMPO_TXT(materiaFav),  CAMPO_TXT(porQueMateria), CAMPO_TXT(materiaDif),
    CAMPO_TXT(tiempoLibre), CAMPO_TXT(talento),
    /* proyecto de vida */
    CAMPO_TXT(yoSoy1),      CAMPO_TXT(yoSoy2),        CAMPO_TXT(yoSoy3),
    CAMPO_TXT(problema),
    CAMPO_TXT(campos[0]),   CAMPO_TXT(campos[1]),     CAMPO_TXT(campos[2]),
    CAMPO_INT(nCampos),     CAMPO_TXT(proximoPaso),
    /* escalas y termometro */
    CAMPO_INT(adaptHecha),
    CAMPO_INT(adapt[0]),  CAMPO_INT(adapt[1]),  CAMPO_INT(adapt[2]),
    CAMPO_INT(adapt[3]),  CAMPO_INT(adapt[4]),  CAMPO_INT(adapt[5]),
    CAMPO_INT(adapt[6]),  CAMPO_INT(adapt[7]),  CAMPO_INT(adapt[8]),
    CAMPO_INT(adapt[9]),  CAMPO_INT(adapt[10]), CAMPO_INT(adapt[11]),
    CAMPO_INT(certezaPre), CAMPO_INT(certezaPost),
    /* plan */
    CAMPO_TXT(plan[0]),   CAMPO_TXT(plan[1]),   CAMPO_TXT(plan[2]),
    CAMPO_INT(nPlan),
    CAMPO_TXT(agenda[0]), CAMPO_TXT(agenda[1]), CAMPO_TXT(agenda[2])
};

#define NUM_CAMPOS (int)(sizeof(CAMPOS) / sizeof(CAMPOS[0]))

/* ------------------------------------------------------------------ */
/* Carpeta de resultados                                              */
/* ------------------------------------------------------------------ */
int prepararCarpetaResultados(void) {
    if (CREAR_CARPETA(CARPETA_RES) == 0)
        return 1;
    return 1;   /* existe de antes (o el error se detecta al abrir) */
}

/* ------------------------------------------------------------------ */
/* Valores seguros por campo                                          */
/* ------------------------------------------------------------------ */
static void valorTexto(Estudiante *e, const Campo *campo, const char *valor) {
    char *dest = (char *)((char *)e + campo->offset);
    /* copia acotada SIEMPRE (H5) */
    snprintf(dest, campo->tam, "%s", valor);
    /* el '|' separa clave y valor en el portafolio */
    {
        int i;
        for (i = 0; dest[i] != '\0'; i++)
            if (dest[i] == '|' || dest[i] == '\r')
                dest[i] = ' ';
    }
}

static void aplicarValor(Estudiante *e, const char *clave, const char *valor) {
    int i;
    for (i = 0; i < NUM_CAMPOS; i++) {
        if (strcmp(CAMPOS[i].clave, clave) == 0) {
            if (CAMPOS[i].tipo == 't') {
                valorTexto(e, &CAMPOS[i], valor);
            } else if (CAMPOS[i].tipo == 'i') {
                int v = atoi(valor);
                if (v < -1000000 || v > 1000000)
                    return;              /* valor absurdo: ignorar */
                *(int *)((char *)e + CAMPOS[i].offset) = v;
            } else {
                *(char *)((char *)e + CAMPOS[i].offset) = valor[0];
            }
            return;
        }
    }
    /* clave desconocida: se ignora sin escribir fuera de limites */
}

/* ------------------------------------------------------------------ */
/* IDs                                                                */
/* ------------------------------------------------------------------ */
static int mayorIdRegistrado(void) {
    FILE *f;
    char linea[MAX_FILA_CSV];
    int mayor = 0;
    /* revisar el historial (mas confiable y siempre presente) */
    f = fopen(ARCH_HISTORIAL, "r");
    if (f != NULL) {
        while (fgets(linea, (int)sizeof(linea), f) != NULL) {
            if (strncmp(linea, "idSesion;", 9) == 0)
                continue;                /* encabezado */
            if (strncmp(linea, "EST-", 4) == 0) {
                int v = atoi(linea + 4);
                if (v > mayor)
                    mayor = v;
            }
        }
        fclose(f);
    }
    /* revisar tambien los portafolios existentes */
    {
        char ruta[RUTA_TAM];
        int i;
        for (i = 1; i <= 999; i++) {
            FILE *p;
            snprintf(ruta, (size_t)sizeof(ruta),
                     CARPETA_RES "/portafolio_EST-%03d.txt", i);
            p = fopen(ruta, "r");
            if (p != NULL) {
                fclose(p);
                if (i > mayor)
                    mayor = i;
            }
        }
    }
    return mayor;
}

void siguienteIdEstudiante(char *destino, int tam) {
    snprintf(destino, (size_t)tam, "EST-%03d", mayorIdRegistrado() + 1);
}

/* ------------------------------------------------------------------ */
/* Portafolio                                                         */
/* ------------------------------------------------------------------ */
int guardarPortafolio(const Estudiante *e) {
    char ruta[RUTA_TAM];
    FILE *f;
    int i;

    if (!e->guardarDatos)
        return 0;

    rutaArchivo(CARPETA_RES, "portafolio", e->idEst, ".txt", ruta, (int)sizeof(ruta));
    f = fopen(ruta, "w");
    if (f == NULL) {
        printf("  [No se pudo abrir %s para escritura.]\n", ruta);
        return 0;
    }
    /* UN solo ciclo con la tabla unica (docente 2.1): guardar y cargar
       no pueden desalinearse jamas.                                   */
    for (i = 0; i < NUM_CAMPOS; i++) {
        const Campo *c = &CAMPOS[i];
        if (c->tipo == 't')
            fprintf(f, "%s|%s\n", c->clave, (char *)((const char *)e + c->offset));
        else if (c->tipo == 'i')
            fprintf(f, "%s|%d\n", c->clave, *(const int *)((const char *)e + c->offset));
        else
            fprintf(f, "%s|%c\n", c->clave, *(const char *)((const char *)e + c->offset));
    }
    if (ferror(f)) {
        printf("  [Error de escritura en %s.]\n", ruta);
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}

/* Acota los valores numericos cargados a sus rangos validos, de modo
   que un archivo editado o danado nunca produzca resultados absurdos. */
static void acotarCargado(Estudiante *e) {
    int i;
    for (i = 0; i < NUM_ITEMS_AD; i++)
        if (e->adapt[i] < 1 || e->adapt[i] > 5)
            e->adapt[i] = 3;             /* valor neutro ante dato invalido */
    if (e->certezaPre  < 0 || e->certezaPre  > 10) e->certezaPre  = 0;
    if (e->certezaPost < 0 || e->certezaPost > 10) e->certezaPost = 0;
    if (e->edad < 10 || e->edad > 100) e->edad = 0;
    for (i = 0; i < 3; i++) {
        if (e->nModelos   < 0 || e->nModelos   > 3) e->nModelos   = 0;
        if (e->nRecuerdos < 0 || e->nRecuerdos > 3) e->nRecuerdos = 0;
        if (e->nCampos    < 0 || e->nCampos    > 3) e->nCampos    = 0;
    }
    if (e->tieneLema != 0 && e->tieneLema != 1)
        e->tieneLema = 0;
    if (e->consentimiento != 0 && e->consentimiento != 1)
        e->consentimiento = 0;
    if (e->anonimo != 0 && e->anonimo != 1)
        e->anonimo = 0;
    if (e->autorizacionRep != 0 && e->autorizacionRep != 1)
        e->autorizacionRep = 0;
    if (e->genero != 'f' && e->genero != 'm')
        e->genero = 'x';
    if (e->modalidad != 'g')
        e->modalidad = 'i';
}

int cargarPortafolio(Estudiante *e, const char *idEst) {
    char ruta[RUTA_TAM];
    FILE *f;
    char linea[1024];
    int desconocidas = 0;

    rutaArchivo(CARPETA_RES, "portafolio", idEst, ".txt", ruta, (int)sizeof(ruta));
    f = fopen(ruta, "r");
    if (f == NULL)
        return 0;

    memset(e, 0, sizeof(*e));
    while (fgets(linea, (int)sizeof(linea), f) != NULL) {
        char *sep = strchr(linea, '|');
        int i, encontrada = 0;
        if (sep == NULL)
            continue;                    /* linea sin formato: ignorar */
        *sep = '\0';
        sep++;
        sep[strcspn(sep, "\n")] = '\0';
        /* aplicar el valor si la clave pertenece a la tabla unica */
        for (i = 0; i < NUM_CAMPOS; i++) {
            if (strcmp(CAMPOS[i].clave, linea) == 0) {
                encontrada = 1;
                aplicarValor(e, linea, sep);
                break;
            }
        }
        if (!encontrada)
            desconocidas++;              /* se cuenta y se ignora (H5) */
    }
    fclose(f);
    if (desconocidas > 0)
        printf("  [%d linea(s) del portafolio no corresponden a este esquema y se ignoraron.]\n",
               desconocidas);

    /* Acotar valores y recalcular TODOS los resultados desde las
       respuestas (docente H3/H4: alternativa recomendada a guardar
       los derivados).                                                 */
    acotarCargado(e);
    calcularPerfil(e);
    calcularRecomendaciones(e);
    calcularAdaptabilidad(e);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Historial CSV                                                      */
/* ------------------------------------------------------------------ */
static void celdaCSV(const char *s, char *destino, int tam) {
    /* escapar comillas duplicandolas y envolver en comillas */
    int i, o = 1;
    destino[0] = '"';
    for (i = 0; s[i] != '\0' && o < tam - 3; i++) {
        if (s[i] == '"') {
            if (o < tam - 3) destino[o++] = '"';
        }
        destino[o++] = s[i];
    }
    destino[o++] = '"';
    destino[o] = '\0';
}

int registrarHistorial(const Estudiante *e) {
    FILE *f;
    int existe;
    char nombreIdentidad[NOMBRE_TAM];
    char c1[MAX_FILA_CSV];

    if (!e->guardarDatos)
        return 0;

    existe = 1;
    f = fopen(ARCH_HISTORIAL, "r");
    if (f == NULL)
        existe = 0;
    else
        fclose(f);

    f = fopen(ARCH_HISTORIAL, "a");
    if (f == NULL) {
        printf("  [No se pudo abrir el historial para escritura.]\n");
        return 0;
    }
    if (!existe)
        fprintf(f, "idSesion;fecha;idEst;identidad;edad;genero;grado;institucion;"
                   "modalidad;dominante;pR;pI;pA;pS;pE;pC;adaptTotal;adaptD1;adaptD2;"
                   "adaptD3;adaptD4;cobertura;certezaPre;certezaPost\n");

    /* identidad: en modo anonimo, el codigo anonimo y nunca el nombre */
    if (e->anonimo)
        codigoAnonimo(e, nombreIdentidad, (int)sizeof(nombreIdentidad));
    else
        snprintf(nombreIdentidad, (size_t)sizeof(nombreIdentidad), "%s", e->nombre);
    sanitizarCSV(nombreIdentidad);
    celdaCSV(nombreIdentidad, c1, (int)sizeof(c1));

    fprintf(f, "%s;%s;%s;%s;%d;%c;%s;%s;%c;%c;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d\n",
            e->idSesion, e->fecha, e->idEst, c1, e->edad, e->genero, e->grado,
            e->institucion, e->modalidad, e->dominante,
            e->perfil[0], e->perfil[1], e->perfil[2], e->perfil[3],
            e->perfil[4], e->perfil[5], e->adaptTotal,
            e->adaptDims[0], e->adaptDims[1], e->adaptDims[2], e->adaptDims[3],
            e->cobertura, e->certezaPre, e->certezaPost);
    if (ferror(f)) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}

/* Tercer campo de una fila del historial (idEst).                     */
static int filaEsDelEstudiante(const char *linea, const char *idEst) {
    char copia[MAX_FILA_CSV];
    char *p, *segundo, *tercero;
    size_t len;
    snprintf(copia, (size_t)sizeof(copia), "%s", linea);
    copia[strcspn(copia, "\n")] = '\0';
    p = strchr(copia, ';');
    if (p == NULL)
        return 0;
    segundo = p + 1;
    p = strchr(segundo, ';');
    if (p == NULL)
        return 0;
    tercero = p + 1;
    len = strlen(idEst);
    return strncmp(tercero, idEst, len) == 0 &&
           (tercero[len] == ';' || tercero[len] == '\0');
}

int contarSesiones(const char *idEst) {
    FILE *f = fopen(ARCH_HISTORIAL, "r");
    char linea[MAX_FILA_CSV];
    int n = 0;
    if (f == NULL)
        return 0;
    while (fgets(linea, (int)sizeof(linea), f) != NULL) {
        if (strncmp(linea, "idSesion;", 9) == 0)
            continue;
        if (filaEsDelEstudiante(linea, idEst))
            n++;
    }
    fclose(f);
    return n;
}

/* ------------------------------------------------------------------ */
/* Derecho de supresion                                               */
/* ------------------------------------------------------------------ */

/* Codigo anonimo a partir del ID textual (sin Estudiante completo).  */
static void codigoAnonimoDe(const char *idEst, char *destino, int tam) {
    codigoAnonimoDeNumero(atoi(idEst + 4), destino, tam);
}

/* Borra (en una carpeta dada) los archivos que empiezan por prefijo.  */
static int borrarInformesConPrefijo(const char *carpeta, const char *prefijo) {
    DIR *dir;
    struct dirent *entrada;
    int borrados = 0;
    dir = opendir(carpeta);
    if (dir == NULL)
        return 0;
    while ((entrada = readdir(dir)) != NULL) {
        if (strncmp(entrada->d_name, prefijo, strlen(prefijo)) == 0) {
            char ruta[RUTA_TAM];
            size_t o = 0, i;
            /* ruta acotada parte por parte (sin snprintf ambiguo)     */
            for (i = 0; carpeta[i] != '\0' && o < sizeof(ruta) - 1; i++)
                ruta[o++] = carpeta[i];
            if (o < sizeof(ruta) - 1)
                ruta[o++] = '/';
            for (i = 0; entrada->d_name[i] != '\0' && o < sizeof(ruta) - 1; i++)
                ruta[o++] = entrada->d_name[i];
            ruta[o] = '\0';
            if (remove(ruta) == 0)
                borrados++;
        }
    }
    closedir(dir);
    return borrados;
}
int borrarDatos(const char *idEst) {
    char ruta[RUTA_TAM];
    int borradas = 0;
    char anonCode[16];

    rutaArchivo(CARPETA_RES, "portafolio", idEst, ".txt", ruta, (int)sizeof(ruta));
    if (remove(ruta) == 0)
        borradas++;

    /* tambien los informes exportados de este estudiante (objetivos y
       anonimos): el derecho de supresion cubre todo lo derivado       */
    {
        char prefijo1[48];
        char prefijo2[48];
        codigoAnonimoDe(idEst, anonCode, (int)sizeof(anonCode));
        snprintf(prefijo1, (size_t)sizeof(prefijo1), "informe_%s_", idEst);
        snprintf(prefijo2, (size_t)sizeof(prefijo2), "informe_%s_", anonCode);
        borradas += borrarInformesConPrefijo(CARPETA_RES, prefijo1);
        borradas += borrarInformesConPrefijo(CARPETA_RES, prefijo2);
    }

    /* reescribir el historial sin las filas de este estudiante */
    {
        FILE *f = fopen(ARCH_HISTORIAL, "r");
        FILE *tmp;
        char linea[MAX_FILA_CSV];
        if (f == NULL)
            return borradas;
        tmp = fopen(CARPETA_RES "/historial.tmp", "w");
        if (tmp == NULL) {
            fclose(f);
            return borradas;
        }
        while (fgets(linea, (int)sizeof(linea), f) != NULL) {
            if (strncmp(linea, "idSesion;", 9) == 0) {
                fputs(linea, tmp);       /* conservar el encabezado */
                continue;
            }
            if (filaEsDelEstudiante(linea, idEst)) {
                borradas++;
                continue;                /* fila del estudiante: omitir */
            }
            fputs(linea, tmp);
        }
        fclose(f);
        fclose(tmp);
        remove(ARCH_HISTORIAL);
        rename(CARPETA_RES "/historial.tmp", ARCH_HISTORIAL);
    }
    return borradas;
}
