/* ============================================================================
 * escalas.c - OrientaVida 3.0
 * Implementacion de la escala de adaptabilidad, el termometro y el plan.
 *
 * Correcciones psicometricas segun el docente:
 *  - H1: la formula correcta para llevar una dimension de 3 items
 *    (suma 3..15) a escala 0..100 es (suma - 3) * 100 / 12. La formula
 *    antigua (suma*100)/15 tenia un piso de 20 y prometia "0 a 100"
 *    sin cumplirlo.
 *  - El total es el PROMEDIO de las 4 dimensiones (0..100).
 *  - Los cortes 0-33 / 34-66 / 67-100 se DECLARAN referenciales para
 *    orientar la conversacion: no son puntos de corte validados ni
 *    categorias clinicas.
 * ============================================================================ */
#include "escalas.h"
#include "entrada.h"

#include <stdio.h>
#include <string.h>

void aplicarEscala(Estudiante *e) {
    int i;
    printf("\n--- ESCALA BREVE DE ADAPTABILIDAD PROFESIONAL (exploratoria) ---\n");
    printf("Piensa en tu actualidad y responde 1 = nada cierto ... 5 = totalmente cierto.\n");
    printf("Es un insumo para conversar con tu orientador, NO un diagnostico.\n");
    for (i = 0; i < NUM_ITEMS_AD; i++) {
        printf("  %s\n", ITEMS_ADAPT[i]);
        printf("  Respuesta (1-5): ");
        e->adapt[i] = leerEnteroRango(1, 5);
    }
    calcularAdaptabilidad(e);
    mostrarAdaptabilidad(e);
    e->adaptHecha = 1;
}

void calcularAdaptabilidad(Estudiante *e) {
    int dim, i;
    int sumaDim[NUM_DIM_AD];
    for (dim = 0; dim < NUM_DIM_AD; dim++)
        sumaDim[dim] = 0;
    for (i = 0; i < NUM_ITEMS_AD; i++)
        sumaDim[DIM_ITEM_AD[i]] += e->adapt[i];
    /* H1: cada dimension (3 items, suma 3..15) pasa a 0..100. */
    for (dim = 0; dim < NUM_DIM_AD; dim++)
        e->adaptDims[dim] = (sumaDim[dim] - 3) * 100 / 12;
    /* total = promedio de las 4 dimensiones */
    e->adaptTotal = (e->adaptDims[0] + e->adaptDims[1] +
                     e->adaptDims[2] + e->adaptDims[3]) / NUM_DIM_AD;
}

void mostrarAdaptabilidad(const Estudiante *e) {
    int dim;
    printf("\n  RESULTADO DE ADAPTABILIDAD (escala 0-100, exploratoria)\n");
    for (dim = 0; dim < NUM_DIM_AD; dim++) {
        int marcas = e->adaptDims[dim] / 5;
        int j;
        printf("  %-34s %3d/100 ", NOM_DIM_AD[dim], e->adaptDims[dim]);
        for (j = 0; j < 20; j++)
            printf("%c", j < marcas ? '#' : '.');
        printf("\n");
    }
    printf("  %-34s %3d/100\n", "TOTAL", e->adaptTotal);
    printf("  Bandas referenciales (no son diagnosticos):\n");
    if (e->adaptTotal <= 33)
        printf("   -> zona de APOYO: conviene explorar con calma y buscar referentes.\n");
    else if (e->adaptTotal <= 66)
        printf("   -> zona EN DESARROLLO: hay base; el plan de accion puede consolidarla.\n");
    else
        printf("   -> zona SOLIDA: puedes asumir retos de exploracion mas ambiciosos.\n");
    printf("  Fundamento: dimensiones inspiradas en la CAAS de Savickas\n");
    printf("  [E08: DOI 10.1002/cdq.12268; E09: DOI 10.1002/cdq.12289].\n");
}

void pedirTermometro(const char *frase, int *valor) {
    printf("\n%s\n", frase);
    printf("  0 = nada seguro ... 10 = completamente seguro.\n");
    printf("  Tu respuesta (0-10): ");
    *valor = leerEnteroRango(0, 10);
}

void construirPlanAccion(Estudiante *e) {
    char areaNombre[NOMBRE_TAM];
    e->nPlan = 0;
    {
        int areaIdx = 0;
        int a;
        for (a = 1; a < NUM_AREAS; a++)
            if (e->perfil[a] > e->perfil[areaIdx])
                areaIdx = a;
        snprintf(areaNombre, (size_t)sizeof(areaNombre), "%s", NOM_AREA[areaIdx]);

        if (e->totalPerfil == 0) {
            snprintf(e->plan[0], EVID_TAM,
                     "Conversa con tu orientador: el motor no detecto palabras clave");
            snprintf(e->plan[1], EVID_TAM,
                     "Escribe con mas detalle tus materias y tu tiempo libre");
            snprintf(e->plan[2], EVID_TAM,
                     "Explora 2 opciones academicas distintas en una semana");
            e->nPlan = 3;
        } else {
            const char *accionesArea[6][3] = {
                { /* R: Realista */
                  "Visita un taller, laboratorio o huerta y anota 3 cosas que haria alli",
                  "Observa a un tecnico o artesano de tu municipio durante una jornada",
                  "Practica una habilidad manual (reparar, cocinar, cultivar) y documentala" },
                { /* I: Investigativo */
                  "Elige un fenomeno que te intrigue y disena un miniexperimento",
                  "Entrevista a un profesional de ciencia o salud de tu region",
                  "Explora un curso introductorio de datos, biologia o fisica" },
                { /* A: Artistico */
                  "Crea una obra (musica, dibujo, video) y muestrala a 3 personas",
                  "Visita un evento cultural de Popayan y describe lo que te movio",
                  "Mantenga un cuaderno de ideas visuales durante dos semanas" },
                { /* S: Social */
                  "Organiza una jornada de apoyo para alguien de tu comunidad",
                  "Haz sombra (acompanamiento) a un docente, enfermera o lider local",
                  "Practica escucha activa con 3 conversaciones y anota lo aprendido" },
                { /* E: Emprendedor */
                  "Disena un miniemprendimiento de una semana con un presupuesto real",
                  "Presenta una propuesta ante tu clase o consejo estudiantil",
                  "Entrevista a un comerciante sobre como organiza su negocio" },
                { /* C: Convencional */
                  "Organiza los archivos de tu casa o de un negocio familiar",
                  "Aprende a usar una hoja de calculo para planear tus gastos",
                  "Elabora un cronograma real de tus tareas de la semana" }
            };
            int k;
            for (k = 0; k < 3; k++)
                snprintf(e->plan[k], EVID_TAM, "%s", accionesArea[areaIdx][k]);
            e->nPlan = 3;
        }
    }
    /* Agenda de seguimiento con fechas reales (docente: el post-test
       inmediato no basta; dia 14, semana 6 y semana 12).              */
    fechaMasDias(e->agenda[0], FECHA_TAM, 14);   /* revisar plan        */
    fechaMasDias(e->agenda[1], FECHA_TAM, 42);   /* refuerzo 6 semanas  */
    fechaMasDias(e->agenda[2], FECHA_TAM, 84);   /* revision 12 semanas */

    printf("\n--- PLAN DE ACCION DE 14 DIAS (exploracion en el mundo real) ---\n");
    printf("Segun tu area dominante (%s), tres acciones concretas:\n",
           e->totalPerfil > 0 ? areaNombre : "sin perfil detectado");
    {
        int k;
        for (k = 0; k < e->nPlan; k++)
            printf("  %d) %s\n", k + 1, e->plan[k]);
    }
    printf("\nAgenda de seguimiento sugerida:\n");
    printf("  - %s: revisa el plan con tu orientador (dia 14).\n", e->agenda[0]);
    printf("  - %s: refuerzo de adaptabilidad y exploracion (semana 6).\n", e->agenda[1]);
    printf("  - %s: revision del proyecto de vida (semana 12).\n", e->agenda[2]);
    printf("  Fundamento: las intervenciones breves necesitan refuerzo\n");
    printf("  [E03: DOI 10.1177/1038416219857567; E12: DOI 10.3389/fpsyg.2024.1461503].\n");
}
