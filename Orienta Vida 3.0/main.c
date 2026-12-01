/* ============================================================================
 * main.c - OrientaVida 3.0
 * Programa principal: banner, menu principal y ciclo de opciones.
 *
 * COMPILACION:  make                     (o la orden de README.md)
 * EJECUCION:    ./bin/orientavida        (desde la carpeta del proyecto)
 *
 * La estructura Estudiante vive en main() y viaja SIEMPRE por puntero:
 * el programa no tiene variables globales mutables (docente 2.3).
 * ============================================================================ */
#include <stdio.h>
#include <string.h>

#include "datos.h"
#include "entrada.h"
#include "entrevista.h"
#include "escalas.h"
#include "motor.h"
#include "persistencia.h"
#include "informe.h"

static void banner(void) {
    printf("========================================================================\n");
    printf("   ORIENTAVIDA 3.0  -  Orientacion vocacional y diseno de vida\n");
    printf("   Aplicacion de consola en lenguaje C (proyecto de grupo)\n");
    printf("   Universidad del Cauca - Popayan, Colombia - 2026\n");
    printf("------------------------------------------------------------------------\n");
    printf("   Motor de reglas transparente con evidencia mostrada [E01].\n");
    printf("   Base de evidencias: %s (53 estudios del grupo).\n", ARCH_EVIDENCIAS);
    printf("   Los resultados son insumos para conversar: NO son diagnosticos.\n");
    printf("========================================================================\n");
}

static void menuPrincipal(void) {
    printf("\n====================== MENU PRINCIPAL ======================\n");
    printf("  1. Aplicar la entrevista completa (nueva sesion)\n");
    printf("  2. Cargar un portafolio guardado (por ID)\n");
    printf("  3. Ver el portafolio y resultados en pantalla\n");
    printf("  4. Exportar el informe a archivo (con opcion anonima)\n");
    printf("  5. Guardar el portafolio en archivos\n");
    printf("  6. Ver la evolucion de este estudiante (seguimiento)\n");
    printf("  7. Aplicar (o repetir) la escala de adaptabilidad\n");
    printf("  8. Estadisticas grupales (orientador)\n");
    printf("  9. Base de evidencias (investigaciones del proyecto)\n");
    printf(" 10. OrientaBot (preguntas frecuentes)\n");
    printf(" 11. Borrar mis datos (derecho de supresion)\n");
    printf("  0. Salir\n");
    printf("============================================================\n");
}

/* Refresca los resultados dependientes de los datos actuales.        */
static void recalcularTodo(Estudiante *e) {
    calcularPerfil(e);
    calcularRecomendaciones(e);
    if (e->nCampos > 0) {
        char catalogo[MAX_OFERTA][160];
        char instituciones[MAX_OFERTA][64];
        int nCatalogo = cargarOfertaRegional(catalogo, instituciones);
        calcularCobertura(e, catalogo, instituciones, nCatalogo);
    } else {
        e->cobertura = 0;
    }
}

static int hayDatos(const Estudiante *e) {
    return e->idEst[0] != '\0';
}

int main(void) {
    Estudiante e;
    char catalogo[MAX_OFERTA][160];
    char instituciones[MAX_OFERTA][64];
    int nCatalogo;
    int opcion;

    memset(&e, 0, sizeof(e));
    prepararCarpetaResultados();
    nCatalogo = cargarOfertaRegional(catalogo, instituciones);
    if (nCatalogo == 0)
        printf("[Aviso: no se pudo cargar %s. La cobertura regional quedara sin catalogo.]\n",
               ARCH_OFERTA);
    else
        printf("[Catalogo regional cargado: %d programas de datos/oferta_regional.txt]\n",
               nCatalogo);

    banner();
    for (;;) {
        menuPrincipal();
        opcion = leerOpcion("  Selecciona una opcion: ", 0, 11);
        switch (opcion) {
            case 1: /* entrevista completa */
                memset(&e, 0, sizeof(e));
                aplicarEntrevista(&e);
                if (e.guardarDatos) {
                    printf("\n  Sesion completa. Recuerda guardar con la opcion 5 si deseas\n");
                    printf("  conservarla (la opcion 4 exporta el informe).");
                } else {
                    printf("\n  Sesion completa en MODO SOLO MEMORIA: no se escribira ningun\n");
                    printf("  archivo (sin consentimiento o menor sin autorizacion).");
                }
                pausar();
                break;

            case 2: { /* cargar portafolio */
                char id[ID_TAM];
                printf("\n  Digita el ID del portafolio (ej. EST-001): ");
                leerCadena(id, (int)sizeof(id));
                if (cargarPortafolio(&e, id)) {
                    calcularPermisoEfectivo(&e);
                    printf("  Portafolio %s cargado. Resultados recalculados desde las\n", e.idEst);
                    printf("  respuestas (perfil, recomendaciones y cobertura).\n");
                    recalcularTodo(&e);
                } else {
                    printf("  No existe un portafolio con ese ID en resultados/.\n");
                }
                pausar();
                break;
            }

            case 3: /* ver informe en pantalla */
                if (!hayDatos(&e)) {
                    printf("\n  Todavia no hay datos: usa la opcion 1 o la opcion 2.\n");
                    pausar();
                } else {
                    mostrarInforme(&e);
                }
                break;

            case 4: /* exportar informe */
                if (!hayDatos(&e)) {
                    printf("\n  Todavia no hay datos: usa la opcion 1 o la opcion 2.\n");
                    pausar();
                } else {
                    exportarInforme(&e);
                    pausar();
                }
                break;

            case 5: /* guardar portafolio */
                if (!hayDatos(&e)) {
                    printf("\n  Todavia no hay datos: usa la opcion 1 o la opcion 2.\n");
                    pausar();
                } else if (!e.guardarDatos) {
                    printf("\n  Sin permiso efectivo de guardado (consentimiento o autorizacion\n");
                    printf("  del representante legal): la sesion permanece solo en memoria.\n");
                    pausar();
                } else if (guardarPortafolio(&e)) {
                    printf("\n  Portafolio guardado en resultados/portafolio_%s.txt\n", e.idEst);
                    if (registrarHistorial(&e))
                        printf("  Sesion registrada en resultados/historial.csv\n");
                    else
                        printf("  [El historial no pudo escribirse: revisa permisos de carpeta.]\n");
                    pausar();
                }
                break;

            case 6: /* seguimiento */
                if (!hayDatos(&e)) {
                    printf("\n  Todavia no hay datos: usa la opcion 1 o la opcion 2.\n");
                    pausar();
                } else {
                    verSeguimiento(&e);
                }
                break;

            case 7: /* escala de adaptabilidad */
                if (!hayDatos(&e)) {
                    printf("\n  Abre primero una sesion (opcion 1) o un portafolio (opcion 2).\n");
                    pausar();
                } else {
                    aplicarEscala(&e);
                    pausar();
                }
                break;

            case 8: /* estadisticas grupales */
                estadisticasGrupales();
                break;

            case 9: /* evidencias */
                mostrarEvidencias();
                break;

            case 10: /* OrientaBot */
                orientaBot();
                break;

            case 11: { /* borrar datos */
                char id[ID_TAM];
                int borradas;
                printf("\n  DERECHO DE SUPRESION: borra el portafolio y las filas del\n");
                printf("  historial de un estudiante.\n");
                printf("  Digita el ID (ej. EST-001) o ENTER para cancelar: ");
                leerCadena(id, (int)sizeof(id));
                if (id[0] == '\0') {
                    printf("  Operacion cancelada.\n");
                    pausar();
                    break;
                }
                if (!leerSiNo("  Confirma el borrado definitivo?")) {
                    printf("  Operacion cancelada.\n");
                    pausar();
                    break;
                }
                borradas = borrarDatos(id);
                if (borradas == 0)
                    printf("  No se encontro nada que borrar para %s.\n", id);
                else
                    printf("  Borrado completado: %d elemento(s) eliminado(s).\n", borradas);
                if (strcmp(e.idEst, id) == 0)
                    memset(&e, 0, sizeof(e));   /* sesion actual borrada */
                pausar();
                break;
            }

            case 0:
                printf("\n  Gracias por usar OrientaVida 3.0. Tu proyecto de vida avanza\n");
                printf("  con cada pregunta. Hasta la proxima sesion.\n");
                return 0;

            default:
                break;
        }
    }
}
