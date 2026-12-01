/* ============================================================================
 * entrada.c - OrientaVida 3.0
 * Implementacion de la capa de entrada robusta y utilidades de texto.
 *
 * Correcciones aplicadas segun la retroalimentacion del docente:
 *  - H1/H6: fgets + strtol; ante EOF el programa termina en orden (antes
 *    quedaba en ciclo infinito escribiendo el mensaje sin parar).
 *  - H2:    las respuestas vacias son validas y ENTER avanza la pausa.
 *  - 2.6:   las lineas mas largas que el buffer se drenan para no
 *    contaminar la siguiente respuesta.
 *  - 3.2:   strtol rechaza "15abc" y valores fuera del rango de int
 *    (con errno == ERANGE), cosa que scanf("%d") no hacia.
 * ============================================================================ */
#include "entrada.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <time.h>

#define LINEA_TAM 1024

void salirPorEOF(void) {
    printf("\n[Entrada terminada (EOF): OrientaVida 3.0 se cierra de forma segura.]\n");
    exit(0);
}

int leerLinea(char *buf, int tam) {
    size_t n;
    int c;
    if (fgets(buf, tam, stdin) == NULL) {
        buf[0] = '\0';
        return 0;                       /* EOF */
    }
    n = strcspn(buf, "\n");
    if (buf[n] == '\n') {
        buf[n] = '\0';
    } else {
        /* La linea no cupo: descartar el sobrante (2.6). */
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    return 1;
}

void leerCadena(char *destino, int tam) {
    if (!leerLinea(destino, tam))
        salirPorEOF();
}

void leerCadenaObligatoria(char *destino, int tam, const char *replica) {
    char lineal[LINEA_TAM];
    for (;;) {
        if (!leerLinea(lineal, sizeof(lineal)))
            salirPorEOF();
        /* recortar espacios iniciales */
        {
            int i = 0;
            while (lineal[i] == ' ' || lineal[i] == '\t')
                i++;
            if (lineal[i] != '\0') {
                snprintf(destino, (size_t)tam, "%s", lineal + i);
                return;
            }
        }
        printf("  %s", replica);
    }
}

int leerEnteroRango(int min, int max) {
    char linea[LINEA_TAM];
    char *fin;
    long valor;
    for (;;) {
        if (!leerLinea(linea, sizeof(linea)))
            salirPorEOF();
        errno = 0;
        valor = strtol(linea, &fin, 10);
        while (isspace((unsigned char)*fin))
            fin++;
        if (fin == linea || *fin != '\0' || errno == ERANGE ||
            valor < (long)min || valor > (long)max) {
            printf("  Entrada no valida. Digite un numero entre %d y %d: ", min, max);
            continue;
        }
        return (int)valor;
    }
}

int leerSiNo(const char *pregunta) {
    char linea[LINEA_TAM];
    for (;;) {
        printf("%s (s/n): ", pregunta);
        if (!leerLinea(linea, sizeof(linea)))
            salirPorEOF();
        {
            int i;
            for (i = 0; linea[i] != '\0'; i++) {
                char c = (char)tolower((unsigned char)linea[i]);
                if (c == 's')
                    return 1;
                if (c == 'n')
                    return 0;
                if (!isspace((unsigned char)c))
                    break;              /* primer caracter invalido */
            }
        }
        printf("  Digite un valor valido (s o n).\n");
    }
}

int leerOpcion(const char *etiqueta, int min, int max) {
    printf("%s", etiqueta);
    return leerEnteroRango(min, max);
}

void pausar(void) {
    char tmp[16];
    printf("\n  (Presione ENTER para continuar...)");
    if (!leerLinea(tmp, sizeof(tmp)))
        return;                          /* EOF: continuar sin bloquear */
}

void normalizar(const char *src, char *dst, int tam) {
    int i = 0, o = 0;
    while (src[i] != '\0' && o < tam - 2) {
        unsigned char c = (unsigned char)src[i];
        if (c == 0xC3 && src[i + 1] != '\0') {      /* tildes UTF-8 */
            unsigned char d = (unsigned char)src[i + 1];
            char r = 0;
            if (d == 0xA1 || d == 0x81 || d == 0xA2 || d == 0x82) r = 'a';
            else if (d == 0xA9 || d == 0x89 || d == 0xA8 || d == 0x88) r = 'e';
            else if (d == 0xAD || d == 0x8D) r = 'i';
            else if (d == 0xB3 || d == 0x93) r = 'o';
            else if (d == 0xBA || d == 0x9A || d == 0xBC || d == 0x9C) r = 'u';
            else if (d == 0xB1 || d == 0x91) r = 'n';
            if (r) {
                dst[o++] = r;
                i += 2;
                continue;
            }
        }
        dst[o++] = (char)tolower(c);
        i++;
    }
    dst[o] = '\0';
}

void sanitizarCSV(char *s) {
    int i;
    for (i = 0; s[i] != '\0'; i++) {
        if (s[i] == ';' || s[i] == '|' || s[i] == '\r')
            s[i] = ' ';
    }
}

void rutaArchivo(const char *carpeta, const char *prefijo,
                 const char *id, const char *ext, char *destino, int tam) {
    snprintf(destino, (size_t)tam, "%s/%s_%s%s", carpeta, prefijo, id, ext);
}

static void formatear(struct tm *t, char *destino, int tam, int conHora) {
    if (conHora)
        snprintf(destino, (size_t)tam, "%04d-%02d-%02d %02d:%02d",
                 t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                 t->tm_hour, t->tm_min);
    else
        snprintf(destino, (size_t)tam, "%04d-%02d-%02d",
                 t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
}

void fechaHora(char *destino, int tam) {
    time_t ahora = time(NULL);
    struct tm *t = localtime(&ahora);
    if (t == NULL) {                     /* raro, pero posible (docente 2.6) */
        snprintf(destino, (size_t)tam, "sin fecha");
        return;
    }
    formatear(t, destino, tam, 1);
}

void fechaSolo(char *destino, int tam) {
    time_t ahora = time(NULL);
    struct tm *t = localtime(&ahora);
    if (t == NULL) {
        snprintf(destino, (size_t)tam, "sin fecha");
        return;
    }
    formatear(t, destino, tam, 0);
}

void fechaMasDias(char *destino, int tam, int dias) {
    time_t ahora = time(NULL) + (time_t)dias * 24 * 60 * 60;
    struct tm *t = localtime(&ahora);
    if (t == NULL) {
        snprintf(destino, (size_t)tam, "sin fecha");
        return;
    }
    formatear(t, destino, tam, 0);
}
