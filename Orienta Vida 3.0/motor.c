/* ============================================================================
 * motor.c - OrientaVida 3.0
 * Motor explicable: analisis RIASEC con evidencia, recomendaciones por
 * contenido con justificacion y cobertura regional.
 *
 * Decisiones declaradas (transparencia, hallazgo E01: solo el 10% de los
 * sistemas revisados era explicable):
 *  - Es un MOTOR DE REGLAS con pesos; no es IA ni semantica.
 *  - Coincidencia SOLO por palabra completa (>= 3 caracteres): "mente" no
 *    aparece dentro de "realmente" ni "arte" dentro de "parte" (H8/H10).
 *  - Cada campo narrativo tiene un peso declarado (PESO_TEXTOS) que se
 *    muestra en el informe.
 *  - Empates por orden clasico R-I-A-S-E-C (regla declarada).
 *  - La afinidad es para EXPLORAR, no predice exito ni es diagnostico.
 * ============================================================================ */
#include "motor.h"
#include "entrada.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ------------------------------------------------------------------ */
/* Analisis de palabras clave                                         */
/* ------------------------------------------------------------------ */

static int esParteDePalabra(char c) {
    return isalnum((unsigned char)c) ? 1 : 0;
}

/* Indice de area RIASEC por letra, o -1 si la letra no es valida.     */
static int indiceDeLetra(char letra) {
    int a;
    for (a = 0; a < NUM_AREAS; a++)
        if (letra == LETRAS[a])
            return a;
    return -1;
}

/* Pesos 3-2-1 segun la posicion dentro del codigo de carrera.         */
static double pesoPosicion(int pos) {
    if (pos == 0) return 3.0;
    if (pos == 1) return 2.0;
    return 1.0;
}

/* Cierta solo si 'clave' aparece en 'texto' como palabra completa: el
   caracter anterior y posterior no pueden ser letra ni digito. Para
   claves de varias palabras solo se validan los bordes externos.      */
static int palabraPresente(const char *texto, const char *clave) {
    const char *p = texto;
    size_t len = strlen(clave);
    while ((p = strstr(p, clave)) != NULL) {
        char antes   = (p == texto) ? ' ' : p[-1];
        char despues = p[len];
        if (!esParteDePalabra(antes) && !esParteDePalabra(despues))
            return 1;
        p++;
    }
    return 0;
}

/* Contexto del recorrido de claves: acumula evidencia legible.        */
typedef struct {
    char coincidencias[EVIDENCIA_TAM];  /* lista "clave(campo)"          */
    int  nCoincidencias;
    int  puntos;
    int  campoIdx;                      /* indice del campo analizado    */
    const char *campoNombre;
    int  peso;
} CtxClaves;

static void agregarEvidencia(CtxClaves *ctx, const char *clave) {
    int usado = (int)strlen(ctx->coincidencias);
    if (usado < EVIDENCIA_TAM - 60)
        snprintf(ctx->coincidencias + usado,
                 (size_t)(EVIDENCIA_TAM - usado), "%s%s (%s)",
                 usado > 0 ? ", " : "", clave, ctx->campoNombre);
}

/* Visita cada clave presente como palabra completa en el texto.       */
static void visitarClave(const char *clave, void *vctx) {
    CtxClaves *ctx = (CtxClaves *)vctx;
    ctx->puntos += ctx->peso;
    ctx->nCoincidencias++;
    agregarEvidencia(ctx, clave);
}

/* UNICA tokenizacion de listas separadas por comas (docente: elimina
   el codigo repetido entre sumarClaves, contarClaves y la evidencia). */
static int recorrerClaves(const char *textoNorm, const char *claves,
                          CtxClaves *ctx) {
    char copia[CLAVES_TAM];
    int coincidencias = 0;
    char *tok;
    snprintf(copia, sizeof(copia), "%s", claves);
    tok = strtok(copia, ",");
    while (tok != NULL) {
        while (*tok == ' ')
            tok++;
        if (strlen(tok) >= 3 && palabraPresente(textoNorm, tok)) {
            coincidencias++;
            if (ctx != NULL)
                visitarClave(tok, ctx);
        }
        tok = strtok(NULL, ",");
    }
    return coincidencias;
}

/* ------------------------------------------------------------------ */
/* Construccion del perfil con matriz de evidencia                    */
/* ------------------------------------------------------------------ */

/* Copia a un buffer de trabajo un campo narrativo combinado.          */
static void campoTexto(const Estudiante *e, int idxCampo,
                       char *destino, int tam) {
    switch (idxCampo) {
        case 0: /* modelos y sus cualidades */
            snprintf(destino, (size_t)tam, "%s %s %s %s %s %s",
                     e->modelos[0], e->cualidades[0], e->modelos[1],
                     e->cualidades[1], e->modelos[2], e->cualidades[2]);
            break;
        case 1: /* contenidos favoritos y canal propio */
            snprintf(destino, (size_t)tam, "%s %s %s %s",
                     e->contenido, e->atractivo, e->evita, e->canal);
            break;
        case 2: /* historia favorita */
            snprintf(destino, (size_t)tam, "%s %s %s %s",
                     e->historia, e->trama, e->inicioFin, e->parecidoVida);
            break;
        case 3: /* lema */
            snprintf(destino, (size_t)tam, "%s %s",
                     e->lema, e->significadoLema);
            break;
        case 4: /* recuerdos tempranos */
            snprintf(destino, (size_t)tam, "%s %s %s %s %s %s",
                     e->recuerdos[0], e->sentimientos[0], e->recuerdos[1],
                     e->sentimientos[1], e->recuerdos[2], e->sentimientos[2]);
            break;
        case 5: /* materias favoritas y su por que */
            snprintf(destino, (size_t)tam, "%s %s %s",
                     e->materiaFav, e->porQueMateria, e->materiaDif);
            break;
        case 6: /* tiempo libre y talento */
            snprintf(destino, (size_t)tam, "%s %s", e->tiempoLibre, e->talento);
            break;
        default: /* proyecto de vida (yo soy, problema, proximo paso) */
            snprintf(destino, (size_t)tam, "%s %s %s %s %s",
                     e->yoSoy1, e->yoSoy2, e->yoSoy3, e->problema,
                     e->proximoPaso);
            break;
    }
}

void calcularPerfil(Estudiante *e) {
    char texto[2048];
    char textoNorm[2048];
    int a, t;

    for (a = 0; a < NUM_AREAS; a++) {
        e->perfil[a] = 0;
        for (t = 0; t < NUM_TEXTOS; t++)
            e->matEvid[a][t] = 0;      /* matriz area x campo a cero */
    }
    e->dominante = '-';
    e->totalPerfil = 0;

    for (t = 0; t < NUM_TEXTOS; t++) {
        int area;
        campoTexto(e, t, texto, (int)sizeof(texto));
        normalizar(texto, textoNorm, (int)sizeof(textoNorm));
        if (textoNorm[0] == '\0')
            continue;
        for (area = 0; area < NUM_AREAS; area++) {
            CtxClaves ctx;
            memset(&ctx, 0, sizeof(ctx));
            ctx.campoIdx    = t;
            ctx.campoNombre = NOM_TEXTOS[t];
            ctx.peso        = PESO_TEXTOS[t];
            recorrerClaves(textoNorm, CLAVES_AREA[area], &ctx);
            if (ctx.puntos > 0) {
                e->perfil[area]    += ctx.puntos;
                e->matEvid[area][t] = ctx.puntos;   /* evidencia por campo */
            }
        }
    }
    for (a = 0; a < NUM_AREAS; a++)
        e->totalPerfil += e->perfil[a];
    if (e->totalPerfil > 0) {
        int mejor = 0;
        for (a = 1; a < NUM_AREAS; a++)
            if (e->perfil[a] > e->perfil[mejor])
                mejor = a;
        e->dominante = LETRAS[mejor];
    }
}

/* ------------------------------------------------------------------ */
/* Evidencia legible por area                                         */
/* ------------------------------------------------------------------ */

void evidenciaArea(const Estudiante *e, int area, char *destino, int tam) {
    char texto[2048];
    char textoNorm[2048];
    CtxClaves ctx;
    int t;

    memset(&ctx, 0, sizeof(ctx));
    for (t = 0; t < NUM_TEXTOS; t++) {
        campoTexto(e, t, texto, (int)sizeof(texto));
        normalizar(texto, textoNorm, (int)sizeof(textoNorm));
        if (textoNorm[0] == '\0' || e->matEvid[area][t] == 0)
            continue;
        ctx.campoIdx    = t;
        ctx.campoNombre = NOM_TEXTOS[t];
        ctx.peso        = PESO_TEXTOS[t];
        recorrerClaves(textoNorm, CLAVES_AREA[area], &ctx);
    }
    if (ctx.nCoincidencias == 0)
        snprintf(destino, (size_t)tam, "sin palabras clave en las respuestas");
    else
        snprintf(destino, (size_t)tam, "%s", ctx.coincidencias);
}

void ordenarAreas(int orden[], const int puntos[], int n) {
    int i, j;
    for (i = 0; i < n; i++)
        orden[i] = i;
    for (i = 1; i < n; i++) {
        int actual = orden[i];
        j = i - 1;
        while (j >= 0 && puntos[orden[j]] < puntos[actual]) {
            orden[j + 1] = orden[j];
            j--;
        }
        orden[j + 1] = actual;
    }
}

/* ------------------------------------------------------------------ */
/* Recomendaciones por contenido con justificacion                    */
/* ------------------------------------------------------------------ */

int mencionoCarrera(const Estudiante *e, int idx) {
    char camposJuntos[600];
    char norm[600];
    char copia[CLAVES_TAM];
    char *tok;
    int mencionada = 0;

    snprintf(camposJuntos, (size_t)sizeof(camposJuntos),
             "%s %s %s %s", e->campos[0], e->campos[1], e->campos[2],
             e->proximoPaso);
    normalizar(camposJuntos, norm, (int)sizeof(norm));
    if (norm[0] == '\0')
        return 0;

    snprintf(copia, (size_t)sizeof(copia), "%s", BASE_CARRERAS[idx].claves);
    tok = strtok(copia, ",");
    while (tok != NULL && !mencionada) {
        while (*tok == ' ')
            tok++;
        if (strlen(tok) >= 3 && palabraPresente(norm, tok))
            mencionada = 1;
        tok = strtok(NULL, ",");
    }
    /* tambien por cada segmento del nombre de la carrera: "Ingenieria
       de Sistemas / Software" se parte en dos frases verificables    */
    if (!mencionada) {
        char nombre[56];
        char segmento[56];
        char segmentoNorm[56];
        char *tok2;
        char *resto;
        size_t lenSeg;
        tituloCarrera(BASE_CARRERAS[idx].nombre, nombre, (int)sizeof(nombre));
        for (resto = nombre; *resto != '\0' && !mencionada; ) {
            tok2 = strchr(resto, '/');
            if (tok2 != NULL)
                *tok2 = '\0';
            while (*resto == ' ')
                resto++;
            snprintf(segmento, (size_t)sizeof(segmento), "%s", resto);
            /* recortar espacios finales del segmento */
            lenSeg = strlen(segmento);
            while (lenSeg > 0 && segmento[lenSeg - 1] == ' ')
                segmento[--lenSeg] = '\0';
            if (lenSeg >= 3) {
                normalizar(segmento, segmentoNorm, (int)sizeof(segmentoNorm));
                if (palabraPresente(norm, segmentoNorm))
                    mencionada = 1;
            }
            if (tok2 != NULL)
                resto = tok2 + 1;
            else
                break;
        }
    }
    return mencionada;
}

void calcularRecomendaciones(Estudiante *e) {
    int i, k;

    e->top[0] = e->top[1] = e->top[2] = -1;
    e->afin[0] = e->afin[1] = e->afin[2] = 0.0;
    if (e->totalPerfil <= 0)
        return;                          /* sin perfil: sin recomendaciones (H8) */

    for (i = 0; i < NUM_CARRERAS; i++) {
        const Carrera *c = &BASE_CARRERAS[i];
        double score = 0.0, maxScore = 0.0;
        double afin;
        int maxPerfil = 0;
        int a;
        for (a = 0; a < NUM_AREAS; a++)
            if (e->perfil[a] > maxPerfil)
                maxPerfil = e->perfil[a];
        for (k = 0; k < 3; k++) {
            int area = indiceDeLetra(c->codigo[k]);
            double peso = pesoPosicion(k);
            /* maximo teorico: todos los puntos del estudiante en el
               area principal de la carrera (formula declarada)       */
            maxScore += peso * (double)maxPerfil;
            if (area >= 0)
                score += peso * (double)e->perfil[area];
        }
        if (maxScore <= 0.0)
            continue;
        afin = 100.0 * score / maxScore;
        if (mencionoCarrera(e, i)) {
            afin += 10.0;                /* bono declarado: mencion explicita */
            if (afin > 100.0)
                afin = 100.0;
        }
        /* insertar en el top 3 por insercion (estable) */
        if (e->top[0] == -1 || afin > e->afin[0] ||
            (afin == e->afin[0] && e->top[0] >= 0 && i < e->top[0])) {
            e->top[2] = e->top[1]; e->afin[2] = e->afin[1];
            e->top[1] = e->top[0]; e->afin[1] = e->afin[0];
            e->top[0] = i;         e->afin[0] = afin;
        } else if (e->top[1] == -1 || afin > e->afin[1] ||
                   (afin == e->afin[1] && i < e->top[1])) {
            e->top[2] = e->top[1]; e->afin[2] = e->afin[1];
            e->top[1] = i;         e->afin[1] = afin;
        } else if (e->top[2] == -1 || afin > e->afin[2]) {
            e->top[2] = i;         e->afin[2] = afin;
        }
    }
}

void justificacionRecomendacion(const Estudiante *e, int idx,
                                char *destino, int tam) {
    const Carrera *c = &BASE_CARRERAS[idx];
    int k, nListadas = 0;
    char palabras[NOMBRE_TAM];
    int usado = 0;

    palabras[0] = '\0';
    for (k = 0; k < 3; k++) {
        int area = indiceDeLetra(c->codigo[k]);
        if (area >= 0 && e->perfil[area] > 0) {
            /* nombre corto del area: solo la palabra antes del parentesis */
            char corto[32];
            char separador[4];
            int j = 0;
            while (NOM_AREA[area][j] != '\0' && NOM_AREA[area][j] != '(' &&
                   j < (int)sizeof(corto) - 1) {
                corto[j] = NOM_AREA[area][j];
                j++;
            }
            while (j > 0 && corto[j - 1] == ' ')
                j--;
            corto[j] = '\0';
            /* separador: "" primero, ", " entre medias, " y " al final */
            if (nListadas == 0)
                separador[0] = '\0';
            else
                snprintf(separador, (size_t)sizeof(separador), "%s",
                         k == 2 ? " y " : ", ");
            nListadas++;
            {
                int escrito = snprintf(palabras + usado,
                                       (size_t)(sizeof(palabras) - usado),
                                       "%s%s", separador, corto);
                if (escrito > 0 && usado + escrito < (int)sizeof(palabras))
                    usado += escrito;
                else
                    break;
            }
        }
    }
    if (palabras[0] == '\0')
        snprintf(destino, (size_t)tam, "afinidad solo por el codigo de la carrera");
    else
        snprintf(destino, (size_t)tam, "tu perfil apunta a %s", palabras);
    if (mencionoCarrera(e, idx)) {
        int usado2 = (int)strlen(destino);
        snprintf(destino + usado2, (size_t)(tam - usado2),
                 "; mencionada por ti (+10%%)");
    }
}

/* ------------------------------------------------------------------ */
/* Cobertura regional (antes "IAV": nombre corregido por el docente)  */
/* ------------------------------------------------------------------ */

static void quitarConectores(char *palabra) {
    /* las palabras significativas tienen 4 o mas letras despues de
       quitar conectores tipicos: de, la, el, los, las, y, en, para   */
    static const char *CONECTORES[] = { "de", "la", "el", "los", "las",
                                        "y", "en", "para", "del", NULL };
    int i;
    for (i = 0; CONECTORES[i] != NULL; i++)
        if (strcmp(palabra, CONECTORES[i]) == 0)
            palabra[0] = '\0';
}

/* Deja en el vector solo las palabras significativas del texto.       */
static int palabrasSignificativas(const char *texto, char palabras[][32], int max) {
    char norm[160];
    char *tok;
    int n = 0;
    normalizar(texto, norm, (int)sizeof(norm));
    tok = strtok(norm, " ,.-;:()/");
    while (tok != NULL && n < max) {
        char palabra[32];
        snprintf(palabra, (size_t)sizeof(palabra), "%s", tok);
        quitarConectores(palabra);
        if (strlen(palabra) >= 4 && strlen(palabra) < 32) {
            snprintf(palabras[n], 32, "%s", palabra);
            n++;
        }
        tok = strtok(NULL, " ,.-;:()/");
    }
    return n;
}

/* Los dos conjuntos de palabras significativas deben ser iguales.     */
static int conjuntosIguales(char A[][32], int nA, char B[][32], int nB) {
    int i, j;
    if (nA == 0 || nB == 0 || nA != nB)
        return 0;
    for (i = 0; i < nA; i++) {
        int esta = 0;
        for (j = 0; j < nB; j++)
            if (strcmp(A[i], B[j]) == 0) { esta = 1; break; }
        if (!esta)
            return 0;
    }
    return 1;
}

int buscarPrograma(const char *campo, char catalogo[][160],
                   char instituciones[][64], int nCatalogo,
                   char *programa, int tamProg, char *institucion, int tamInst) {
    char palCampo[8][32];
    int nCampo = palabrasSignificativas(campo, palCampo, 8);
    int i;
    if (nCampo == 0)
        return 0;
    for (i = 0; i < nCatalogo; i++) {
        char palProg[8][32];
        int nProg = palabrasSignificativas(catalogo[i], palProg, 8);
        if (conjuntosIguales(palCampo, nCampo, palProg, nProg)) {
            snprintf(programa, (size_t)tamProg, "%s", catalogo[i]);
            snprintf(institucion, (size_t)tamInst, "%s", instituciones[i]);
            return 1;
        }
    }
    return 0;
}

int cargarOfertaRegional(char catalogo[][160], char instituciones[][64]) {
    FILE *f = fopen(ARCH_OFERTA, "r");
    char linea[300];
    int n = 0;
    if (f == NULL)
        return 0;
    while (fgets(linea, (int)sizeof(linea), f) != NULL && n < MAX_OFERTA) {
        char *sep = strchr(linea, '|');
        linea[strcspn(linea, "\n")] = '\0';
        if (linea[0] == '#' || linea[0] == '\0')
            continue;
        if (sep != NULL) {
            size_t i;
            /* copias explicitas y acotadas (sin snprintf para evitar
               truncamientos ambiguos) */
            char inst[64];
            char programa[160];
            *sep = '\0';
            sep++;
            while (*sep == ' ')
                sep++;
            for (i = 0; linea[i] != '\0' && i < sizeof(inst) - 1; i++)
                inst[i] = linea[i];
            inst[i] = '\0';
            for (i = 0; sep[i] != '\0' && i < sizeof(programa) - 1; i++)
                programa[i] = sep[i];
            programa[i] = '\0';
            for (i = 0; inst[i] != '\0'; i++)
                instituciones[n][i] = inst[i];
            instituciones[n][i] = '\0';
            for (i = 0; programa[i] != '\0'; i++)
                catalogo[n][i] = programa[i];
            catalogo[n][i] = '\0';
            /* recortar espacios finales de la institucion */
            {
                char *fin = instituciones[n] + strlen(instituciones[n]);
                while (fin > instituciones[n] && (*(fin - 1) == ' '))
                    *(--fin) = '\0';
            }
            n++;
        }
    }
    fclose(f);
    return n;
}

int calcularCobertura(Estudiante *e, char catalogo[][160],
                      char instituciones[][64], int nCatalogo) {
    int i, coincidencias = 0, escritos = 0;

    for (i = 0; i < 3; i++) {
        e->cobertCoincide[i] = 0;
        if (e->campos[i][0] != '\0')
            escritos++;
    }
    e->cobertura = 0;
    if (escritos == 0 || nCatalogo == 0)
        return nCatalogo;

    for (i = 0; i < 3; i++) {
        char programa[160], institucion[64];
        if (e->campos[i][0] == '\0')
            continue;
        if (buscarPrograma(e->campos[i], catalogo, instituciones, nCatalogo,
                           programa, (int)sizeof(programa),
                           institucion, (int)sizeof(institucion))) {
            e->cobertCoincide[i] = 1;
            coincidencias++;
        }
    }
    /* H9: se divide entre los campos REALMENTE escritos */
    e->cobertura = (coincidencias * 100 + escritos / 2) / escritos;
    return nCatalogo;
}
