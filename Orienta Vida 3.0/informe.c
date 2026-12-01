/* ============================================================================
 * informe.c - OrientaVida 3.0
 * Presentacion de resultados con evidencia, anonimato real y analitica.
 *
 * Correcciones aplicadas segun el docente:
 *  - H2: el informe muestra el AREA DOMINANTE REAL (orden por insercion),
 *    no siempre la primera de la tabla.
 *  - H7: el modo anonimo usa un codigo ANON-#### y omite nombre, edad,
 *    grado, institucion, orientador, motivo y fecha completa; el nombre
 *    del archivo tampoco contiene datos personales.
 *  - 2.1: UNA funcion escribirInforme() para pantalla y archivo.
 *  - 2.7/4.3: la narrativa (recuerdos y cualidades de los modelos) se
 *    muestra lado a lado para que el orientador busque el tema de vida.
 *  - 3.6/2.6: el historial se parsea con strchr (conserva campos vacios),
 *    se validan columnas y la desviacion es muestral (n-1).
 *  - 4.4: los textos dicen lo que el codigo hace (motor de reglas,
 *    indicador descriptivo, cobertura regional).
 * ============================================================================ */
#include "informe.h"
#include "entrada.h"
#include "motor.h"
#include "escalas.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ------------------------------------------------------------------ */
/* Utilidades de presentacion                                         */
/* ------------------------------------------------------------------ */
static void lineaDoble(FILE *f) {
    fprintf(f, "========================================================================\n");
}
static void lineaSimple(FILE *f) {
    fprintf(f, "------------------------------------------------------------------------\n");
}

/* Indice de area por letra (evita restar 'R' que solo sirve para R). */
static int idxDeArea(char letra) {
    int a;
    for (a = 0; a < NUM_AREAS; a++)
        if (LETRAS[a] == letra)
            return a;
    return -1;
}

/* ------------------------------------------------------------------ */
/* Informe unico                                                      */
/* ------------------------------------------------------------------ */
void escribirInforme(FILE *f, const Estudiante *e, int modoAnon) {
    char identidad[NOMBRE_TAM];
    int orden[NUM_AREAS];
    int a, i;

    if (modoAnon)
        codigoAnonimo(e, identidad, (int)sizeof(identidad));
    else
        snprintf(identidad, (size_t)sizeof(identidad), "%s",
                 e->nombre[0] ? e->nombre : "(sin nombre)");

    lineaDoble(f);
    fprintf(f, "  INFORME DE ORIENTACION VOCACIONAL - OrientaVida 3.0\n");
    lineaDoble(f);
    fprintf(f, "  ID estudiante : %s      Sesion: %s\n", e->idEst, e->idSesion);
    fprintf(f, "  Identidad     : %s\n", identidad);
    fprintf(f, "  Fecha         : %s\n", modoAnon ? "(omitida en modo anonimo)" : e->fecha);
    if (!modoAnon) {
        fprintf(f, "  Edad          : %d (%s)\n", e->edad, generoTexto(e->genero));
        fprintf(f, "  Grado         : %s\n", e->grado[0] ? e->grado : "-");
        fprintf(f, "  Institucion   : %s\n", e->institucion[0] ? e->institucion : "-");
        fprintf(f, "  Orientador    : %s\n", e->orientador[0] ? e->orientador : "-");
        fprintf(f, "  Modalidad     : %s\n", e->modalidad == 'g' ? "grupal" : "individual");
        if (e->motivo[0])
            fprintf(f, "  Motivo        : %s\n", e->motivo);
    }
    fprintf(f, "  Nota: motor de reglas transparente. Los resultados son insumos\n");
    fprintf(f, "  para conversar con el orientador; NO son diagnosticos.\n");
    lineaSimple(f);

    /* 1. Narrativa: recuerdos y cualidades de los modelos lado a lado */
    fprintf(f, "  1. NARRATIVA PARA EL ORIENTADOR (tema de vida)\n");
    fprintf(f, "     [E10 recuerdos tempranos: DOI 10.1002/cdq.12327]\n");
    {
        int maximo = e->nRecuerdos > e->nModelos ? e->nRecuerdos : e->nModelos;
        for (i = 0; i < maximo; i++) {
            fprintf(f, "     - Recuerdo %d: %s\n", i + 1,
                    i < e->nRecuerdos ? e->titulos[i] : "-");
            fprintf(f, "       %s\n", i < e->nRecuerdos ? e->recuerdos[i] : "");
            fprintf(f, "       Sentimiento: %s\n",
                    i < e->nRecuerdos ? e->sentimientos[i] : "-");
            fprintf(f, "     - Modelo %d: %s\n", i + 1,
                    i < e->nModelos ? e->modelos[i] : "-");
            fprintf(f, "       Cualidades: %s\n",
                    i < e->nModelos ? e->cualidades[i] : "-");
        }
        if (e->tieneLema && e->lema[0])
            fprintf(f, "     - Lema: \"%s\" (%s)\n", e->lema,
                    e->significadoLema[0] ? e->significadoLema : "sin significado");
        if (e->problema[0])
            fprintf(f, "     - Problema que desea resolver: %s\n", e->problema);
    }
    lineaSimple(f);

    /* 2. Perfil RIASEC con evidencia */
    fprintf(f, "  2. PERFIL DE INTERESES RIASEC (motor de reglas explicado)\n");
    ordenarAreas(orden, e->perfil, NUM_AREAS);
    if (e->totalPerfil == 0) {
        fprintf(f, "     Sin palabras clave detectadas en tus respuestas.\n");
        fprintf(f, "     (El motor no inventa resultados cuando no hay evidencia.)\n");
    } else {
        for (i = 0; i < NUM_AREAS; i++) {
            char evid[EVIDENCIA_TAM];
            a = orden[i];
            fprintf(f, "     %d. Area %c (%s): %d puntos\n", i + 1, LETRAS[a],
                    NOM_AREA[a], e->perfil[a]);
            evidenciaArea(e, a, evid, (int)sizeof(evid));
            fprintf(f, "        evidencia: %s\n", evid);
        }
        fprintf(f, "     AREA DOMINANTE: %c - %s\n", e->dominante,
                idxDeArea(e->dominante) >= 0 ? NOM_AREA[idxDeArea(e->dominante)]
                                             : "sin perfil");
    }
    lineaSimple(f);

    /* 3. Adaptabilidad */
    if (e->adaptHecha) {
        fprintf(f, "  3. ADAPTABILIDAD PROFESIONAL (escala exploratoria 0-100)\n");
        for (a = 0; a < NUM_DIM_AD; a++)
            fprintf(f, "     %-34s %3d/100\n", NOM_DIM_AD[a], e->adaptDims[a]);
        fprintf(f, "     TOTAL %d/100 - bandas referenciales (no diagnosticos)\n",
                e->adaptTotal);
        fprintf(f, "     [E08 DOI 10.1002/cdq.12268; E09 DOI 10.1002/cdq.12289]\n");
    } else {
        fprintf(f, "  3. ADAPTABILIDAD: (escala no aplicada en esta sesion)\n");
    }
    lineaSimple(f);

    /* 4. Recomendaciones explicadas */
    fprintf(f, "  4. RECOMENDACIONES PARA EXPLORAR (afinidad, no prediccion)\n");
    if (e->top[0] == -1) {
        fprintf(f, "     Sin perfil detectado: la aplicacion NO recomienda carreras\n");
        fprintf(f, "     sin evidencia. Completa con mas detalle tus materias,\n");
        fprintf(f, "     tiempo libre y talento, y ejecuta el analisis de nuevo.\n");
    } else {
        for (i = 0; i < 3; i++) {
            char justif[220];
            char titulo[56];
            const Carrera *c;
            if (e->top[i] < 0)
                break;
            c = &BASE_CARRERAS[e->top[i]];
            tituloCarrera(c->nombre, titulo, (int)sizeof(titulo));
            justificacionRecomendacion(e, e->top[i], justif, (int)sizeof(justif));
            fprintf(f, "     %d) %s - afinidad %.0f%% (codigo %s)\n", i + 1,
                    titulo, e->afin[i], c->codigo);
            fprintf(f, "        %s\n", justif);
            fprintf(f, "        %s\n", c->nota);
            fprintf(f, "        Exposicion a la automatizacion: %s\n",
                    exposicionTexto(c->exposicion));
        }
        fprintf(f, "     Pesos declarados: posicion 1 del codigo = 3, posicion 2 = 2,\n");
        fprintf(f, "     posicion 3 = 1; mencion explicita en tus respuestas = +10%%.\n");
    }
    lineaSimple(f);

    /* 5. Cobertura regional */
    fprintf(f, "  5. COBERTURA REGIONAL DE TUS CAMPOS DE INTERES\n");
    fprintf(f, "     [E04: DOI 10.1590/S1413-24782024290049 - afinidad intereses\n");
    fprintf(f, "      y oferta regional; promedio del estudio 0,360]\n");
    if (e->nCampos == 0) {
        fprintf(f, "     No escribiste campos de interes: nada que verificar.\n");
    } else {
        char catalogo[MAX_OFERTA][160];
        char instituciones[MAX_OFERTA][64];
        int nCatalogo = cargarOfertaRegional(catalogo, instituciones);
        for (i = 0; i < 3; i++) {
            char programa[160], institucion[64];
            if (e->campos[i][0] == '\0')
                continue;
            if (nCatalogo > 0 &&
                buscarPrograma(e->campos[i], catalogo, instituciones, nCatalogo,
                               programa, (int)sizeof(programa),
                               institucion, (int)sizeof(institucion)))
                fprintf(f, "  - \"%s\": CON oferta local -> %s (%s)\n",
                        e->campos[i], programa, institucion);
            else
                fprintf(f, "  - \"%s\": SIN coincidencia en el catalogo local\n",
                        e->campos[i]);
        }
        fprintf(f, "     COBERTURA REGIONAL: %d%% (de tus %d campos escritos)\n",
                e->cobertura, e->nCampos);
        fprintf(f, "     Un porcentaje bajo refleja la OFERTA de tu region, no tu\n");
        fprintf(f, "     afinidad: significa que conviene explorar virtualmente o\n");
        fprintf(f, "     evaluar programas afines. El catalogo es referencial y se\n");
        fprintf(f, "     edita en datos/oferta_regional.txt (actualizar con SNIES).\n");
    }
    lineaSimple(f);

    /* 6. Termometro y plan */
    fprintf(f, "  6. TERMOMETRO DE CERTEZA VOCACIONAL (indicador descriptivo)\n");
    fprintf(f, "     Antes de la sesion: %d/10   Despues: %d/10   Cambio: %+d\n",
            e->certezaPre, e->certezaPost, e->certezaPost - e->certezaPre);
    fprintf(f, "     El cambio inmediato NO demuestra efectividad a largo plazo;\n");
    fprintf(f, "     para eso se necesita seguimiento y una muestra de estudiantes.\n");
    fprintf(f, "  7. PLAN DE ACCION Y AGENDA DE SEGUIMIENTO\n");
    for (i = 0; i < e->nPlan; i++)
        fprintf(f, "     %d) %s\n", i + 1, e->plan[i]);
    fprintf(f, "     Agenda: %s (dia 14) | %s (semana 6) | %s (semana 12)\n",
            e->agenda[0], e->agenda[1], e->agenda[2]);
    if (e->proximoPaso[0])
        fprintf(f, "     Proximo paso que definiste: %s\n", e->proximoPaso);
    lineaSimple(f);
    fprintf(f, "  Cierre co-construido: estudiante %s / orientador %s\n",
            identidad, modoAnon ? "(omitido)" :
            (e->orientador[0] ? e->orientador : "-"));
    lineaDoble(f);
}

void mostrarInforme(const Estudiante *e) {
    escribirInforme(stdout, e, e->anonimo);
    pausar();
}

void exportarInforme(const Estudiante *e) {
    char ruta[RUTA_TAM];
    char fecha[FECHA_TAM];
    char ext[FECHA_TAM + 8];
    int anon;
    FILE *f;

    if (!e->guardarDatos) {
        printf("\n  Esta sesion no tiene permiso de guardado: no se puede exportar.\n");
        return;
    }
    anon = e->anonimo;
    if (!anon)
        anon = leerSiNo("  Exportar en MODO ANONIMO (sin nombre, edad ni institucion)?");

    fechaSolo(fecha, (int)sizeof(fecha));
    snprintf(ext, (size_t)sizeof(ext), "_%s.txt", fecha);
    if (anon) {
        char anonCode[16];
        codigoAnonimo(e, anonCode, (int)sizeof(anonCode));
        rutaArchivo(CARPETA_RES, "informe", anonCode, ext, ruta, (int)sizeof(ruta));
    } else {
        rutaArchivo(CARPETA_RES, "informe", e->idEst, ext, ruta, (int)sizeof(ruta));
    }

    f = fopen(ruta, "w");
    if (f == NULL) {
        printf("  [No se pudo crear el archivo %s.]\n", ruta);
        return;
    }
    escribirInforme(f, e, anon);
    if (ferror(f)) {
        printf("  [Error de escritura en %s.]\n", ruta);
        fclose(f);
        return;
    }
    fclose(f);
    printf("\n  Informe exportado: %s\n", ruta);
    if (anon)
        printf("  (Modo anonimo: sin nombre, edad, grado, institucion ni fecha completa.)\n");
    else
        printf("  (Modo objetivo: contiene datos personales; guardalo con cuidado.)\n");
}

/* ------------------------------------------------------------------ */
/* Seguimiento longitudinal                                           */
/* ------------------------------------------------------------------ */
void verSeguimiento(const Estudiante *e) {
    FILE *f = fopen(ARCH_HISTORIAL, "r");
    char linea[MAX_FILA_CSV];
    char copia[MAX_FILA_CSV];
    int n = 0;

    printf("\n--- SEGUIMIENTO DEL ESTUDIANTE %s ---\n", e->idEst);
    printf("(Cada sesion guardada deja una fila en el historial; puedes comparar.)\n");
    if (f == NULL) {
        printf("  Todavia no existe historial: guarda una sesion primero.\n");
        return;
    }
    while (fgets(linea, (int)sizeof(linea), f) != NULL) {
        char *campos[24];
        int ncampos = 0;
        char *tok;
        if (strncmp(linea, "idSesion;", 9) == 0)
            continue;
        snprintf(copia, (size_t)sizeof(copia), "%s", linea);
        copia[strcspn(copia, "\n")] = '\0';
        /* parseo con strchr: conserva campos vacios (docente 2.6) */
        tok = copia;
        while (ncampos < 24 && tok != NULL) {
            char *sep = strchr(tok, ';');
            campos[ncampos++] = tok;
            if (sep != NULL) {
                *sep = '\0';
                tok = sep + 1;
            } else {
                tok = NULL;
            }
        }
        if (ncampos >= NUM_COLS_HIST && strcmp(campos[2], e->idEst) == 0) {
            n++;
            printf("  Sesion %s | fecha %s | area %s | adapt %s/100 | cobertura %s%%\n",
                   campos[0], campos[1], campos[9], campos[16], campos[21]);
        }
    }
    fclose(f);
    if (n == 0)
        printf("  Todavia no hay sesiones guardadas de este estudiante.\n");
    else
        printf("  Total: %d sesion(es) registrada(s) para %s.\n", n, e->idEst);
    printf("  [E13/E05: el seguimiento temporal es la brecha mas repetida\n");
    printf("   de la literatura; esta tabla permite leer la evolucion.]\n");
    pausar();
}

/* ------------------------------------------------------------------ */
/* Estadisticas grupales                                              */
/* ------------------------------------------------------------------ */
static void imprimirDistribucion(const int conteo[], int total) {
    int a;
    if (total == 0)
        return;
    for (a = 0; a < NUM_AREAS; a++) {
        int marcas = conteo[a] * 30 / total;
        int j;
        printf("     %c %-38s %2d ", LETRAS[a], NOM_AREA[a], conteo[a]);
        for (j = 0; j < marcas; j++)
            printf("#");
        printf("\n");
    }
}

void estadisticasGrupales(void) {
    FILE *f = fopen(ARCH_HISTORIAL, "r");
    char linea[MAX_FILA_CSV];
    int n = 0;
    int conteoArea[NUM_AREAS] = { 0, 0, 0, 0, 0, 0 };
    double sumaAdapt = 0.0, sumaAdapt2 = 0.0;
    double sumaCob = 0.0;
    int sumaGanancia = 0;
    int conAdapt = 0, conCob = 0, conTerm = 0;
    int porGenero[3] = { 0, 0, 0 };

    printf("\n--- ESTADISTICAS GRUPALES (orientador) ---\n");
    if (f == NULL) {
        printf("  No existe el historial %s todavia.\n", ARCH_HISTORIAL);
        printf("  Guarda al menos una sesion y vuelve a intentarlo.\n");
        return;
    }
    while (fgets(linea, (int)sizeof(linea), f) != NULL) {
        char *campos[24];
        int ncampos = 0;
        char *tok = linea;
        if (strncmp(linea, "idSesion;", 9) == 0)
            continue;
        /* partir con strchr (los campos vacios se conservan) */
        while (ncampos < 24 && tok != NULL) {
            char *sep = strchr(tok, ';');
            campos[ncampos++] = tok;
            if (sep != NULL) {
                *sep = '\0';
                tok = sep + 1;
            } else {
                tok = NULL;
            }
        }
        if (ncampos != NUM_COLS_HIST) {
            printf("  [Fila con %d de %d columnas, revisar el historial: se omite.]\n",
                   ncampos, NUM_COLS_HIST);
            continue;
        }
        n++;
        {
            int a = -1, k;
            for (k = 0; k < NUM_AREAS; k++)
                if (campos[9][0] == LETRAS[k])
                    a = k;
            if (a >= 0)
                conteoArea[a]++;
        }
        if (campos[16][0] != '\0') {
            double v = atof(campos[16]);
            sumaAdapt += v;
            sumaAdapt2 += v * v;
            conAdapt++;
        }
        if (campos[21][0] != '\0') {
            sumaCob += atof(campos[21]);
            conCob++;
        }
        if (campos[22][0] != '\0' && campos[23][0] != '\0') {
            sumaGanancia += atoi(campos[23]) - atoi(campos[22]);
            conTerm++;
        }
        if (campos[5][0] == 'f') porGenero[0]++;
        else if (campos[5][0] == 'm') porGenero[1]++;
        else porGenero[2]++;
    }
    fclose(f);

    if (n == 0) {
        printf("  El historial existe pero no tiene sesiones registradas.\n");
        return;
    }
    printf("  Sesiones registradas: %d\n", n);
    printf("\n  Distribucion del area dominante:\n");
    imprimirDistribucion(conteoArea, n);
    if (conAdapt > 0) {
        double media = sumaAdapt / conAdapt;
        printf("\n  Adaptabilidad media: %.1f/100 (n = %d)", media, conAdapt);
        if (conAdapt > 1) {
            /* desviacion MUESTRAL (n-1), como corresponde a una muestra */
            double varianza = (sumaAdapt2 - conAdapt * media * media) / (conAdapt - 1);
            if (varianza > 0.0)
                printf(" - desviacion: %.1f", sqrt(varianza));
        }
        printf("\n");
    }
    if (conCob > 0)
        printf("  Cobertura regional media: %.1f%% (n = %d)\n",
               sumaCob / conCob, conCob);
    if (conTerm > 0)
        printf("  Cambio medio del termometro (post - pre): %+.1f puntos (n = %d)\n",
               (double)sumaGanancia / conTerm, conTerm);
    printf("\n  Participacion por genero: F %d, M %d, prefiero-no-decir %d\n",
           porGenero[0], porGenero[1], porGenero[2]);
    if (n < 5)
        printf("\n  AVISO: con n < 5, estos numeros son HIPOTESIS de trabajo para\n"
               "  conversar; no son conclusiones estadisticas.\n");
    else
        printf("\n  Nota de equidad: si un grupo concentra todas las areas dominantes,\n"
               "  revisa el vocabulario del motor antes de atribuir la diferencia a\n"
               "  las personas [E18: DOI 10.26707/1984-7270/2025v26n0212].\n");
    pausar();
}

/* ------------------------------------------------------------------ */
/* Base de evidencias                                                 */
/* ------------------------------------------------------------------ */
#define MAX_EVID 60
typedef struct {
    char id[8];
    char doi[64];
    char titulo[512];
    char hallazgo[512];
    char uso[512];
} Evidencia;

static int cargarEvidencias(Evidencia v[], int max) {
    FILE *f = fopen(ARCH_EVIDENCIAS, "r");
    char linea[512];
    int n = 0;
    if (f == NULL)
        return 0;
    while (fgets(linea, (int)sizeof(linea), f) != NULL && n < max) {
        size_t i;
        linea[strcspn(linea, "\n")] = '\0';
        if (linea[0] == '[') {
            char *fin = strchr(linea, ']');
            if (fin != NULL) {
                *fin = '\0';
                for (i = 0; linea[i + 1] != '\0' && i < sizeof(v[n].id) - 1; i++)
                    v[n].id[i] = linea[i + 1];
                v[n].id[i] = '\0';
                v[n].doi[0] = v[n].titulo[0] = v[n].hallazgo[0] = v[n].uso[0] = '\0';
                n++;
            }
            continue;
        }
        if (n == 0)
            continue;
        if (strncmp(linea, "DOI: ", 5) == 0) {
            for (i = 0; linea[i + 5] != '\0' && i < sizeof(v[n - 1].doi) - 1; i++)
                v[n - 1].doi[i] = linea[i + 5];
            v[n - 1].doi[i] = '\0';
        } else if (strncmp(linea, "Titulo: ", 8) == 0)
            snprintf(v[n - 1].titulo, (size_t)sizeof(v[n - 1].titulo), "%s", linea + 8);
        else if (strncmp(linea, "Hallazgo: ", 10) == 0)
            snprintf(v[n - 1].hallazgo, (size_t)sizeof(v[n - 1].hallazgo), "%s", linea + 10);
        else if (strncmp(linea, "Uso: ", 5) == 0)
            snprintf(v[n - 1].uso, (size_t)sizeof(v[n - 1].uso), "%s", linea + 5);
    }
    fclose(f);
    return n;
}

void mostrarEvidencias(void) {
    Evidencia v[MAX_EVID];
    int n = cargarEvidencias(v, MAX_EVID);
    int i;

    printf("\n--- BASE DE EVIDENCIAS DEL PROYECTO ---\n");
    if (n == 0) {
        printf("  No se encontro %s. Ejecuta el programa desde la carpeta del proyecto.\n",
               ARCH_EVIDENCIAS);
        return;
    }
    printf("  Registro generado a partir de la matriz investigaciones.xlsx\n");
    printf("  (53 estudios recolectados por el grupo; %d entradas en uso).\n\n", n);
    for (i = 0; i < n; i++)
        printf("  %2d) [%s] %s\n", i + 1, v[i].id, v[i].titulo);
    printf("\n  Digite el numero de un estudio para ver el detalle (0 vuelve): ");
    {
        int opc = leerEnteroRango(0, n);
        if (opc > 0) {
            const Evidencia *ev = &v[opc - 1];
            printf("\n  [%s]\n  DOI: %s\n  Titulo: %s\n", ev->id, ev->doi, ev->titulo);
            printf("  Hallazgo: %s\n  Uso en OrientaVida 3.0: %s\n",
                   ev->hallazgo, ev->uso);
        }
    }
    pausar();
}

/* ------------------------------------------------------------------ */
/* OrientaBot: asistente de REGLAS (no es IA; respuestas fijas)        */
/* ------------------------------------------------------------------ */
void orientaBot(void) {
    char pregunta[256];
    char norm[256];

    printf("\n--- ORIENTABOT (asistente de reglas, sin IA) ---\n");
    printf("Escribe tu pregunta (o \"salir\" para volver al menu).\n");
    printf("Entiende palabras clave: riasec, adaptabilidad, cobertura, compilar,\n");
    printf("empezar, anonimo, privacidad, borrar, evidencia, seguimiento, apoyo.\n");
    for (;;) {
        printf("\nTu pregunta: ");
        leerCadena(pregunta, (int)sizeof(pregunta));
        normalizar(pregunta, norm, (int)sizeof(norm));
        if (norm[0] == '\0') {
            printf("  Escriba una palabra clave o \"salir\".\n");
            continue;
        }
        if (strcmp(norm, "salir") == 0 || strcmp(norm, "fin") == 0) {
            printf("  OrientaBot: hasta pronto. Recuerda revisar tu plan de accion.\n");
            return;
        }
        if (strstr(norm, "riasec") != NULL)
            printf("  RIASEC son 6 areas de intereses: Realista, Investigativo,\n"
                   "  Artistico, Social, Emprendedor y Convencional (Holland).\n"
                   "  OrientaVida calcula tu perfil buscando palabras clave en tus\n"
                   "  respuestas y SIEMPRE muestra la evidencia de cada puntaje.\n");
        else if (strstr(norm, "adaptabilidad") != NULL)
            printf("  La escala de adaptabilidad tiene 12 items en 4 dimensiones\n"
                   "  (preocupacion, control, curiosidad, confianza). Es EXPLORATORIA:\n"
                   "  sirve para conversar, no es un diagnostico.\n");
        else if (strstr(norm, "cobertura") != NULL)
            printf("  La cobertura regional compara tus campos de interes con el\n"
                   "  catalogo de datos/oferta_regional.txt. Un porcentaje bajo\n"
                   "  significa poca oferta LOCAL, no poca capacidad tuya.\n");
        else if (strstr(norm, "compilar") != NULL || strstr(norm, "gcc") != NULL)
            printf("  En Linux: gcc -std=c99 -Wall -Wextra -Wpedantic -O2 -o bin/orientavida src/*.c -lm\n"
                   "  y ejecutar ./bin/orientavida desde la carpeta del proyecto.\n"
                   "  Con make: make. En Dev-C++: crea un proyecto y agrega los .c de src/.\n");
        else if (strstr(norm, "empezar") != NULL || strstr(norm, "primero") != NULL)
            printf("  Usa la opcion 1 del menu: aplica el consentimiento, la entrevista\n"
                   "  completa y te entrega resultados y plan de accion.\n");
        else if (strstr(norm, "anonimo") != NULL)
            printf("  El modo anonimo (opcion de consentimiento o al exportar) usa el\n"
                   "  codigo ANON-#### y omite nombre, edad, grado, institucion y fecha.\n");
        else if (strstr(norm, "privacidad") != NULL || strstr(norm, "datos") != NULL)
            printf("  Tus datos quedan solo en la carpeta resultados/ de este equipo.\n"
                   "  Sin tu consentimiento (y, si eres menor, sin autorizacion de tu\n"
                   "  representante) el programa no escribe ningun archivo.\n");
        else if (strstr(norm, "borrar") != NULL || strstr(norm, "eliminar") != NULL)
            printf("  Usa la opcion 11 del menu: borra tu portafolio y tus filas del\n"
                   "  historial inmediatamente (derecho de supresion).\n");
        else if (strstr(norm, "evidencia") != NULL || strstr(norm, "investigacion") != NULL)
            printf("  La opcion 9 del menu lista la base de evidencias con los DOI de\n"
                   "  las investigaciones que fundamentan cada modulo.\n");
        else if (strstr(norm, "seguimiento") != NULL)
            printf("  La opcion 6 muestra tus sesiones guardadas para comparar tu\n"
                   "  evolucion (area dominante, adaptabilidad, cobertura).\n");
        else if (strstr(norm, "apoyo") != NULL || strstr(norm, "ayuda") != NULL)
            printf("  Este programa no reemplaza a tu orientador: los resultados son\n"
                   "  puntos de partida para la conversacion con una persona adulta.\n");
        else
            printf("  No entendi la pregunta. Prueba con: riasec, adaptabilidad,\n"
                   "  cobertura, compilar, empezar, anonimo, privacidad, borrar,\n"
                   "  evidencia, seguimiento o apoyo.\n");
    }
}
