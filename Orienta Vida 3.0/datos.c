/* ============================================================================
 * datos.c - OrientaVida 3.0
 * Tablas de conocimiento: carreras, RIASEC, adaptabilidad y textos de uso.
 * Todas las tablas son static const (solo lectura) y viven separadas de la
 * logica, de modo que se puedan editar o ampliar sin tocar los algoritmos.
 * ============================================================================ */
#include "datos.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

const char LETRAS[NUM_AREAS + 1] = "RIASEC";

const char *NOM_AREA[NUM_AREAS] = {
    "Realista (hacer, construir, manipular)",
    "Investigativo (analizar, experimentar)",
    "Artistico (crear, expresar)",
    "Social (ayudar, ensenar, cuidar)",
    "Emprendedor (liderar, vender, convencer)",
    "Convencional (organizar, ordenar, calcular)"
};

/* Palabras clave por area (sin tildes). Se comparan sobre texto normalizado
   y SOLO como palabra completa: "arte" ya no aparece dentro de "parte" y
   "mente" ya no aparece dentro de "realmente" (hallazgos H8/H10).        */
const char *CLAVES_AREA[NUM_AREAS] = {
    /* R */ "deportes,futbol,baloncesto,atletismo,gimnasio,maquinaria,construir,"
            "herramientas,mecanica,autos,motos,plantar,animales,naturaleza,"
            "ejercicio,entrenar,cocinar,cocina,comida,recetas,campo,exteriores",
    /* I */ "matematicas,fisica,quimica,biologia,ciencias,investigar,experimentos,"
            "tecnologia,computadores,programacion,informatica,robots,datos,logica,"
            "puzzles,videojuegos,medicina,enfermedades,cerebro,resolver,ciencia",
    /* A */ "arte,musica,dibujo,pintar,cantar,bailar,teatro,fotografia,diseno,"
            "literatura,novelas,poesia,series,peliculas,creatividad,ilustracion,"
            "edicion,colores,escritura,youtube,videos,podcast,cine",
    /* S */ "ayudar,ensenar,ninos,cuidar,salud,comunidad,voluntariado,escuchar,"
            "orientar,compartir,adultos mayores,consejos,dialogar,orientador",
    /* E */ "lider,vender,negocios,empresa,emprender,eventos,campanas,"
            "competir,presidenta,presidente,dinero,proyectos,publicidad,marcas,"
            "debates,liderazgo,redes sociales",
    /* C */ "contabilidad,numeros,orden,archivos,excel,listas,planificar,"
            "administrar,reglas,tramites,economia,precision,contaduria"
};

/* ------------------------------------------------------------------ */
/* Escala breve de adaptabilidad: 3 items por dimension.              */
/* Dimensiones inspiradas en la CAAS de Savickas (preocupacion,       */
/* control, curiosidad, confianza). Instrumento EXPLORATORIO:         */
/* redactado por el equipo y sin evidencia local de confiabilidad;    */
/* los cortes son referenciales para orientar la conversacion         */
/* (docente: exactitud y honestidad psicometrica).                    */
/* ------------------------------------------------------------------ */
const char *ITEMS_ADAPT[NUM_ITEMS_AD] = {
    /* Preocupacion (futuro) */
    "1.  Pienso en como sera mi vida despues del colegio",
    "2.  Me preparo para oportunidades que aun no existen",
    "3.  Mis planes de hoy conectan con lo que quiero manana",
    /* Control (disciplina) */
    "4.  Cuando algo se complica, busco formas de resolverlo",
    "5.  Decido sin dejar que la duda me paralice",
    "6.  Cumplo lo que me propongo, aunque cueste",
    /* Curiosidad (exploracion) */
    "7.  Me gusta explorar actividades y areas nuevas",
    "8.  Pregunto para entender como funciona el mundo laboral",
    "9.  Busco informacion sobre carreras que me llaman la atencion",
    /* Confianza (creencia en si mismo) */
    "10. Creo que puedo lograr mis metas aunque haya obstaculos",
    "11. Puedo hablar de mis habilidades frente a otras personas",
    "12. Me adapto a los cambios sin sentirme perdido"
};

const char *NOM_DIM_AD[NUM_DIM_AD] = {
    "Preocupacion (mirar el futuro)",
    "Control (disciplina y decision)",
    "Curiosidad (explorar opciones)",
    "Confianza (creer en mis fuerzas)"
};

/* Dimension a la que pertenece cada item (0..3). */
const int DIM_ITEM_AD[NUM_ITEMS_AD] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3 };

/* ------------------------------------------------------------------ */
/* Campos narrativos que analiza el motor, con peso DECLARADO.        */
/* Los campos nucleares (materias, tiempo libre, talento y problema)  */
/* pesan 2; los narrativos pesan 1. Los pesos son reglas del equipo,  */
/* se muestran en el informe y pueden revisarse con el orientador.    */
/* ------------------------------------------------------------------ */
const char *NOM_TEXTOS[NUM_TEXTOS] = {
    "Modelos a seguir",
    "Contenidos favoritos",
    "Historia favorita",
    "Lema personal",
    "Recuerdos tempranos",
    "Materias favoritas",
    "Tiempo libre y talento",
    "Proyecto de vida"
};

const int PESO_TEXTOS[NUM_TEXTOS] = { 1, 1, 1, 1, 1, 2, 2, 2 };

/* ------------------------------------------------------------------ */
/* Catalogo de carreras. Codigos RIASEC con pesos 3-2-1 por posicion. */
/* La categoria de EXPOSICION (enfoque por tareas, hallazgo E14/E02)  */
/* es una CATEGORIZACION PEDAGOGICA del equipo, no una probabilidad   */
/* cientifica: 0 BAJO, 1 MODERADO, 2 ALTO. El orientador puede        */
/* revisarla y ajustarla en el codigo con facilidad.                  */
/* ------------------------------------------------------------------ */
const Carrera BASE_CARRERAS[NUM_CARRERAS] = {
 {"Ingenieria de Sistemas / Software","IRC",
  "programacion,software,computadores,informatica,apps,videojuegos,robots,"
  "datos,inteligencia artificial,codigo,paginas web,tecnologia",
  "Disena soluciones digitales. Competencia humana: trabajo en equipo y comunicacion tecnica.",1},
 {"Analitica de Datos / Inteligencia Artificial","ICR",
  "datos,estadistica,analitica,inteligencia artificial,matematicas,modelos,prediccion",
  "Convierte datos en decisiones. Competencia humana: pensamiento critico y comunicacion de resultados.",1},
 {"Ingenieria Civil","RIC",
  "construcciones,edificios,puentes,caminos,obras,civil,maquinaria pesada",
  "Planea infraestructura. Competencia humana: liderazgo de equipos y etica profesional.",1},
 {"Medicina","ISR",
  "medicina,salud,enfermedades,hospital,cuerpo humano,medico,cirugia,biologia",
  "Diagnostica y trata personas. Competencia humana: empatia y comunicacion con pacientes.",0},
 {"Enfermeria / Cuidado de la salud","SIR",
  "enfermeria,cuidar,enfermos,clinica,primeros auxilios,pacientes",
  "Acompana la recuperacion de pacientes. Competencia humana: vocacion de servicio.",0},
 {"Psicologia","SAI",
  "psicologia,mente,conducta,emociones,escuchar,orientar,ayudar,terapia",
  "Comprende y acompana procesos humanos. Competencia humana: escucha activa y etica.",0},
 {"Educacion / Pedagogia","SAE",
  "educacion,ensenar,pedagogia,docente,clases,ninos,escuela,formar",
  "Forma a las nuevas generaciones. Competencia humana: paciencia y creatividad didactica.",0},
 {"Derecho","SEC",
  "derecho,leyes,justicia,abogado,defender,derechos,juicios,normas",
  "Defiende derechos. Competencia humana: argumentacion y sentido de justicia.",1},
 {"Ciencias Politicas / Relaciones Internacionales","SEI",
  "gobierno,politica,diplomacia,paises,organizaciones,ciudadania",
  "Analiza el poder publico. Competencia humana: dialogo y negociacion.",1},
 {"Administracion de Empresas","ECS",
  "administracion,negocios,empresa,gerencia,lider,proyectos,organizar,emprender",
  "Coordina recursos y personas. Competencia humana: liderazgo colaborativo.",2},
 {"Contaduria / Finanzas","CEI",
  "contaduria,contabilidad,cuentas,finanzas,presupuesto,impuestos,economia",
  "Gestiona informacion financiera. Competencia humana: integridad y detalle.",2},
 {"Mercadeo / Publicidad","ECA",
  "mercadeo,marketing,publicidad,ventas,marcas,campanas,clientes,redes sociales",
  "Conecta productos con personas. Competencia humana: creatividad y escucha del cliente.",1},
 {"Arquitectura y Diseno de Espacios","ARI",
  "arquitectura,planos,diseno de espacios,casas,maquetas,urbanismo",
  "Disena espacios habitables. Competencia humana: vision estetica y funcional.",1},
 {"Diseno Grafico / Artes","ARE",
  "diseno grafico,dibujo,pintar,ilustracion,fotografia,arte,colores,animacion",
  "Comunica visualmente. Competencia humana: sensibilidad estetica y originalidad.",1},
 {"Comunicacion Social / Periodismo","ASE",
  "periodismo,noticias,escribir,narrar,camaras,youtube,podcast,videos,comunicacion",
  "Informa y narra la realidad. Competencia humana: veracidad y criterio etico.",1},
 {"Agronomia / Ciencias Ambientales","RIE",
  "agronomia,plantas,cultivos,animales,ambiente,naturaleza,suelos,clima,reciclaje",
  "Cuida la produccion y el ambiente. Competencia humana: sostenibilidad y comunidad.",1},
 {"Agroindustria / Tecnico Agropecuario","RIE",
  "agroindustria,cultivar,siembras,animales,granja,agropecuario,rural",
  "Produce alimentos y valor rural. Competencia humana: gestion sostenible del territorio.",1},
 {"Ciencias del Deporte","RSE",
  "deporte,futbol,baloncesto,atletismo,ejercicio,entrenar,gimnasio,rendimiento",
  "Entrena el cuerpo y la salud. Competencia humana: motivacion y disciplina positiva.",0},
 {"Turismo y Gastronomia","RSE",
  "turismo,gastronomia,cocinar,restaurantes,viajar,hospitalidad,recepcion",
  "Crea experiencias. Competencia humana: hospitalidad y atencion al detalle.",1}
};

/* ------------------------------------------------------------------ */
/* Utilidades de texto compartidas                                    */
/* ------------------------------------------------------------------ */

/* Descripcion larga del genero registrado (f/m/x). */
const char *generoTexto(char genero) {
    switch (genero) {
        case 'f': return "Femenino";
        case 'm': return "Masculino";
        case 'x': return "Prefiere no decir";
        default:  return "No registrado";
    }
}

/* Codigo anonimo determinista: ANON-#### derivado del numero de ID.   */
void codigoAnonimoDeNumero(int num, char *destino, int tam) {
    snprintf(destino, (size_t)tam, "ANON-%04d", num * 7 % 9000 + 1000);
}

void codigoAnonimo(const Estudiante *e, char *destino, int tam) {
    codigoAnonimoDeNumero(atoi(e->idEst + 4), destino, tam);
}

/* Nombre de la categoria de exposicion de tareas (E14: no son
   probabilidades de desaparicion; son categorias pedagogicas).        */
const char *exposicionTexto(int nivel) {
    switch (nivel) {
        case 0: return "BAJO     (fuerte componente humano)";
        case 1: return "MODERADO (se transformara: convivir con la IA)";
        case 2: return "ALTO     (tareas repetibles: reforzar habilidades humanas)";
        default: return "Sin evaluar";
    }
}

/* Quita la parte entre parentesis de un nombre para titulos cortos. */
void tituloCarrera(const char *nombre, char *destino, int tam) {
    int i = 0;
    while (nombre[i] != '\0' && nombre[i] != '(' && i < tam - 1) {
        destino[i] = nombre[i];
        i++;
    }
    /* quitar espacio final */
    while (i > 0 && destino[i - 1] == ' ')
        i--;
    destino[i] = '\0';
}
