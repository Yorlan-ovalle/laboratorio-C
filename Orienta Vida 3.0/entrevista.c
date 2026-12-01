/* ============================================================================
 * entrevista.c - OrientaVida 3.0
 * Consentimiento informado y secciones narrativas de diseno de vida.
 *
 * Notas eticas exigidas por la retroalimentacion:
 *  - El aviso de privacidad describe EXACTAMENTE lo que el programa hace
 *    (sin prometer anonimato que no existe ni borrado que no existe).
 *  - Menores de edad: la Ley 1581 de 2012 exige autorizacion del
 *    representante legal; sin ella la sesion es SOLO en memoria.
 *  - Las respuestas pueden quedar vacias (docente H2): toda pregunta
 *    narrativa acepta ENTER directo para pasar a la siguiente.
 * ============================================================================ */
#include "entrevista.h"
#include "entrada.h"
#include "escalas.h"
#include "motor.h"
#include "persistencia.h"

#include <stdio.h>
#include <string.h>

void calcularPermisoEfectivo(Estudiante *e) {
    /* permiso EFECTIVO: consentimiento y, si es menor de edad, la
       autorizacion del representante legal (Ley 1581 de 2012)         */
    if (e->consentimiento && (e->edad >= 18 || e->autorizacionRep))
        e->guardarDatos = 1;
    else
        e->guardarDatos = 0;
}

void pedirConsentimiento(Estudiante *e) {
    printf("\n==================== CONSENTIMIENTO INFORMADO ====================\n");
    printf("Antes de empezar debes saber que hace esta aplicacion con tus datos:\n");
    printf("  1. Recolecta tus respuestas a las preguntas de la entrevista,\n");
    printf("     tu edad y, SOLO si tu lo escribes, tu nombre.\n");
    printf("  2. Guarda esa informacion LOCALMENTE en dos archivos dentro de la\n");
    printf("     carpeta resultados/ de este computador: un portafolio (texto\n");
    printf("     clave|valor) y un historial (CSV) para tu orientador.\n");
    printf("  3. NO se conecta a internet, NO instala nada mas y NO comparte\n");
    printf("     tus datos con nadie. Los archivos los administra tu institucion.\n");
    printf("  4. Puedes pedir BORRAR tus datos en el menu (opcion 11): se elimina\n");
    printf("     tu portafolio y tus filas del historial de una vez.\n");
    printf("  5. Si eliges el MODO ANONIMO, los informes exportados no incluyen\n");
    printf("     tu nombre, tu edad ni tu institucion (usaran un codigo ANON).\n");
    printf("  6. Si eres menor de 18 anios, la Ley 1581 de 2012 exige la\n");
    printf("     autorizacion de tu representante legal para guardar datos.\n");
    printf("  7. Si no das consentimiento, puedes usar la aplicacion igual:\n");
    printf("     todo se mantiene en memoria y NO se escribe ningun archivo.\n");
    printf("===================================================================\n");
    e->consentimiento = leerSiNo("  Aceptas participar en estas condiciones?");
    if (!e->consentimiento) {
        e->autorizacionRep = 0;
        e->anonimo = 0;
        calcularPermisoEfectivo(e);
        printf("  Entendido: la sesion sera SOLO EN MEMORIA (no se escribira ningun archivo).\n");
        return;
    }
    e->anonimo = leerSiNo("  Deseas activar el MODO ANONIMO para los informes exportados?");
    /* La edad todavia no se conoce: la autorizacion del representante
       legal se pide en la seccion de datos generales, justo despues de
       leer la edad (Ley 1581 de 2012). Aqui se deja pendiente.         */
    e->autorizacionRep = 0;
    calcularPermisoEfectivo(e);
    printf("  Nota: si eres menor de 18 anios se te pedira la autorizacion de\n");
    printf("  tu representante legal en el siguiente paso de datos generales.\n");
}

/* ------------------------------------------------------------------ */
/* Seccion 1: datos generales                                         */
/* ------------------------------------------------------------------ */
void seccionDatos(Estudiante *e) {
    char buffer[64];

    printf("\n--- SECCION 1 DE 8: DATOS GENERALES ---\n");
    siguienteIdEstudiante(e->idEst, (int)sizeof(e->idEst));
    {
        int sesiones = contarSesiones(e->idEst);
        snprintf(e->idSesion, (size_t)sizeof(e->idSesion), "SES-%03d", sesiones + 1);
    }
    fechaHora(e->fecha, (int)sizeof(e->fecha));
    printf("  Tu identificador de estudiante es %s (sesion %s).\n",
           e->idEst, e->idSesion);
    printf("  Los archivos se nombran por este ID: nunca por tu nombre.\n");

    printf("  Nombre completo (puedes dejarlo vacio): ");
    leerCadena(e->nombre, (int)sizeof(e->nombre));
    printf("  Edad (10-100): ");
    e->edad = leerEnteroRango(10, 100);
    /* La autorizacion del representante legal se resuelve AQUI, cuando
       la edad ya es conocida (Ley 1581 de 2012, menores de edad).     */
    if (e->edad < 18) {
        e->autorizacionRep = leerSiNo(
            "  Tienes la autorizacion de tu representante legal (padre, madre o tutor)?");
        if (!e->autorizacionRep)
            printf("  -> Sin esa autorizacion la sesion sera SOLO EN MEMORIA.\n");
    } else {
        e->autorizacionRep = 1;
    }
    calcularPermisoEfectivo(e);
    if (e->guardarDatos)
        printf("  Permiso efectivo de guardado: SI (archivos en resultados/).\n");
    else
        printf("  Permiso efectivo de guardado: NO (sesion solo en memoria).\n");
    printf("  Genero (f = femenino, m = masculino, x = prefiero no decir): ");
    leerCadena(buffer, (int)sizeof(buffer));
    e->genero = buffer[0];
    if (e->genero != 'f' && e->genero != 'm')
        e->genero = 'x';                 /* genero opcional (E14/E18)  */
    printf("  Grado o curso (ej. 11A): ");
    leerCadena(e->grado, (int)sizeof(e->grado));
    printf("  Institucion (ej. Instituto Tecnico Superior): ");
    leerCadena(e->institucion, (int)sizeof(e->institucion));
    printf("  Nombre del orientador o orientadora (opcional): ");
    leerCadena(e->orientador, (int)sizeof(e->orientador));
    printf("  Modalidad de esta sesion (i = individual, g = grupal): ");
    leerCadena(buffer, (int)sizeof(buffer));
    e->modalidad = (buffer[0] == 'g') ? 'g' : 'i';
    printf("  Motivo de la consulta (opcional, ENTER para omitir): ");
    leerCadena(e->motivo, (int)sizeof(e->motivo));

    pedirTermometro("  TERMOMETRO INICIAL: que tan seguro(a) te sientes hoy sobre tu decision de carrera?",
                    &e->certezaPre);
}

/* ------------------------------------------------------------------ */
/* Secciones narrativas (todas aceptan ENTER para dejar vacio)         */
/* ------------------------------------------------------------------ */
void seccionModelos(Estudiante *e) {
    int i;
    printf("\n--- SECCION 2 DE 8: MODELOS A SEGUIR ---\n");
    printf("Piensa en personas reales o ficticias que admiras (ENTER para omitir).\n");
    e->nModelos = 0;
    for (i = 0; i < 3; i++) {
        printf("  Modelo %d (nombre o apodo): ", i + 1);
        leerCadena(e->modelos[i], (int)sizeof(e->modelos[i]));
        if (e->modelos[i][0] == '\0')
            break;
        printf("  Que cualidades suyas admiras?: ");
        leerCadena(e->cualidades[i], (int)sizeof(e->cualidades[i]));
        e->nModelos++;
    }
    if (e->nModelos == 0)
        printf("  (No registraste modelos: seccion omitida.)\n");
}

void seccionContenidos(Estudiante *e) {
    printf("\n--- SECCION 3 DE 8: CONTENIDOS FAVORITOS ---\n");
    printf("  Que contenidos te gustan (videos, libros, paginas, temas)?\n");
    leerCadena(e->contenido, (int)sizeof(e->contenido));
    printf("  Que es exactamente lo que te atrae de ellos?: ");
    leerCadena(e->atractivo, (int)sizeof(e->atractivo));
    printf("  Que contenidos evitas o te aburren?: ");
    leerCadena(e->evita, (int)sizeof(e->evita));
    printf("  Si crearas contenido propio, por donde lo harias?: ");
    leerCadena(e->canal, (int)sizeof(e->canal));
}

void seccionHistoria(Estudiante *e) {
    printf("\n--- SECCION 4 DE 8: HISTORIA FAVORITA ---\n");
    printf("  Cual es tu historia favorita (libro, pelicula, serie, relato)?: ");
    leerCadena(e->historia, (int)sizeof(e->historia));
    printf("  De que se trata (la trama en pocas palabras)?: ");
    leerCadena(e->trama, (int)sizeof(e->trama));
    printf("  Como comienza y como termina?: ");
    leerCadena(e->inicioFin, (int)sizeof(e->inicioFin));
    printf("  En que se parece (o no) a tu vida?: ");
    leerCadena(e->parecidoVida, (int)sizeof(e->parecidoVida));
}

void seccionLema(Estudiante *e) {
    e->tieneLema = leerSiNo("\nTienes un lema o frase personal?");
    if (e->tieneLema) {
        printf("  Cual es tu lema?: ");
        leerCadena(e->lema, (int)sizeof(e->lema));
        printf("  De donde viene y que significa para ti?: ");
        leerCadena(e->significadoLema, (int)sizeof(e->significadoLema));
    } else {
        e->lema[0] = '\0';
        e->significadoLema[0] = '\0';
    }
}

void seccionRecuerdos(Estudiante *e) {
    int i;
    printf("\n--- SECCION 6 DE 8: RECUERDOS TEMPRANOS ---\n");
    printf("Cuenta de 1 a 3 recuerdos de tu ninez (los recuerdos tempranos\n");
    printf("aportan anclaje a la construccion de carrera [E10: DOI 10.1002/cdq.12327]).\n");
    e->nRecuerdos = 0;
    for (i = 0; i < 3; i++) {
        printf("  Recuerdo %d (que paso?): ", i + 1);
        leerCadena(e->recuerdos[i], (int)sizeof(e->recuerdos[i]));
        if (e->recuerdos[i][0] == '\0')
            break;
        printf("  Que sentiste?: ");
        leerCadena(e->sentimientos[i], (int)sizeof(e->sentimientos[i]));
        printf("  Ponle un titulo a ese recuerdo: ");
        leerCadena(e->titulos[i], (int)sizeof(e->titulos[i]));
        e->nRecuerdos++;
    }
}

void seccionMaterias(Estudiante *e) {
    printf("\n--- SECCION 7 DE 8: MATERIAS, TIEMPO LIBRE Y TALENTO ---\n");
    printf("  Cuales son tus materias favoritas?: ");
    leerCadena(e->materiaFav, (int)sizeof(e->materiaFav));
    printf("  Por que te gustan esas materias?: ");
    leerCadena(e->porQueMateria, (int)sizeof(e->porQueMateria));
    printf("  Cuales se te dificultan?: ");
    leerCadena(e->materiaDif, (int)sizeof(e->materiaDif));
    printf("  Que haces en tu tiempo libre?: ");
    leerCadena(e->tiempoLibre, (int)sizeof(e->tiempoLibre));
    printf("  En que crees que eres bueno(a) o podrias llegar a serlo?: ");
    leerCadena(e->talento, (int)sizeof(e->talento));
}

void seccionCierre(Estudiante *e) {
    printf("\n--- SECCION 8 DE 8: PROYECTO DE VIDA ---\n");
    printf("Completa tres veces la frase \"Yo soy...\" (ENTER para omitir):\n");
    printf("  Yo soy (1): ");
    leerCadena(e->yoSoy1, (int)sizeof(e->yoSoy1));
    printf("  Yo soy (2): ");
    leerCadena(e->yoSoy2, (int)sizeof(e->yoSoy2));
    printf("  Yo soy (3): ");
    leerCadena(e->yoSoy3, (int)sizeof(e->yoSoy3));
    printf("  Que problema de tu comunidad o del mundo te gustaria resolver?: ");
    leerCadena(e->problema, (int)sizeof(e->problema));

    printf("\n  Escribe hasta 3 campos o carreras que te interesen (se usaran\n");
    printf("  para la cobertura regional; ENTER las omite):\n");
    e->nCampos = 0;
    {
        int i;
        for (i = 0; i < 3; i++) {
            printf("  Campo/carrera %d: ", i + 1);
            leerCadena(e->campos[i], (int)sizeof(e->campos[i]));
            if (e->campos[i][0] == '\0')
                break;
            e->nCampos++;
        }
    }
    printf("  Tu proximo paso concreto (ej. informarme de X): ");
    leerCadena(e->proximoPaso, (int)sizeof(e->proximoPaso));
}

/* ------------------------------------------------------------------ */
/* Orquestador                                                        */
/* ------------------------------------------------------------------ */
int aplicarEntrevista(Estudiante *e) {
    char catalogo[MAX_OFERTA][160];
    char instituciones[MAX_OFERTA][64];
    int nCatalogo;

    pedirConsentimiento(e);
    seccionDatos(e);
    seccionModelos(e);
    seccionContenidos(e);
    seccionHistoria(e);
    seccionLema(e);
    seccionRecuerdos(e);
    seccionMaterias(e);
    seccionCierre(e);

    printf("\n  Ahora la aplicacion analiza tus respuestas con su motor de reglas...\n");
    calcularPerfil(e);
    calcularRecomendaciones(e);

    nCatalogo = cargarOfertaRegional(catalogo, instituciones);
    calcularCobertura(e, catalogo, instituciones, nCatalogo);
    if (nCatalogo == 0)
        printf("  [Aviso: no se encontro %s; la cobertura regional no pudo calcularse.]\n",
               ARCH_OFERTA);

    aplicarEscala(e);
    pedirTermometro("  TERMOMETRO FINAL: que tan seguro(a) te sientes AHORA sobre tu decision de carrera?",
                    &e->certezaPost);
    construirPlanAccion(e);
    return 1;
}
