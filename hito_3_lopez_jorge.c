//Autores Jorge Lopez, Antonio Torres
//Practica Fundamentos de sistemas operativos curso 2024/2025

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <semaphore.h>
#include <math.h>

typedef struct{
        int identificador;
        long long int suma;
}ESTRUCTURANODO;

typedef struct NODO{
        ESTRUCTURANODO posicion;
        struct NODO *sig;
}NODO;

typedef struct{
        char *linea;
        int longitud;
}LINEA;

typedef struct{
        FILE *fichero;
        int tbuffer;
}DATOS_HILO_PRODUCTOR;

typedef struct{
        FILE *fichero;
        NODO *listaEnlazada;
        int nhilos;
}DATOS_HILO_SUMADOR;

typedef struct{
        int identificador, *indiceLectura, tbuffer;
        long long int *lista;
        NODO **listaEnlazada;
}DATOS_HILO_CONSUMIDOR;

LINEA *BufferCircular;
sem_t hayEspacio;
sem_t hayDato;
sem_t mutex_indiceLectura;
sem_t mutex_nodo;
sem_t entraSumador;

long long int binToDec(char *binario) {
    long long int decimal = 0;
    int longitud = 32;
    if(binario[0] == '1')
            return 0;

    for (int i = 0; i < longitud; i++) {
        // Convertir el carácter a un número (0 o 1)
        if (binario[longitud - 1 - i] == '1') {
            decimal += 1LL << i; // Desplazamiento a la izquierda
        }
    }

    return decimal;
}

void *Consumidor(void *datos){
        DATOS_HILO_CONSUMIDOR *datosHilo = (DATOS_HILO_CONSUMIDOR *)datos;
        int identificador = datosHilo->identificador, *indiceLectura = datosHilo->indiceLectura,terminar = 0, tBuffer = datosHilo->tbuffer, indiceLocal;
        long long int *lista = datosHilo->lista, suma = 0, numero_leido;
        LINEA lineaLeida;
        NODO **listaEnlazada = datosHilo->listaEnlazada;
        while(terminar == 0){

                sem_wait(&hayDato);//p(HayDato)

                sem_wait(&mutex_indiceLectura);//p(mutex_indiceLectura)

                lineaLeida = BufferCircular[*indiceLectura];

                if(lineaLeida.longitud == -3){
                        sem_post(&mutex_indiceLectura);//v(mutex_indiceLectura)
                        sem_post(&hayDato);//v(HayDato)
                        terminar = 1;
                 }else{
                        if((identificador % 2 == binToDec(lineaLeida.linea) % 2) || lineaLeida.longitud != 32){
                                *indiceLectura = (*indiceLectura+1)%tBuffer;
                        }
                        sem_post(&mutex_indiceLectura);//v(mutex_indiceLectura)

                        if(lineaLeida.longitud == 32 && identificador % 2 == binToDec(lineaLeida.linea) % 2){
                                numero_leido = binToDec(lineaLeida.linea);
                                suma = (suma + numero_leido) % (RAND_MAX / 2);
                        }

                        if((identificador % 2 == binToDec(lineaLeida.linea) % 2) || lineaLeida.longitud != 32)
                                sem_post(&hayEspacio);//v(HayEspacio)
                        else
                                sem_post(&hayDato);//v(HayDato)
                }
        }
        if(*listaEnlazada == NULL)
                exit(-1);
        lista[identificador] = suma;
        sem_wait(&mutex_nodo);//p(mutex_nodo)
        (*listaEnlazada)->posicion.identificador = identificador;
        (*listaEnlazada)->posicion.suma = suma;
        *listaEnlazada = (*listaEnlazada)->sig;
        sem_post(&mutex_nodo);//v(mutex_nodo)
        sem_post(&entraSumador);//v(entraSumador)
        pthread_exit(NULL);
}

void *Sumador(void *datos){
        DATOS_HILO_SUMADOR *datosHilo = (DATOS_HILO_SUMADOR *)datos;
        FILE *fichero = datosHilo->fichero;
        NODO *listaEnlazada = datosHilo->listaEnlazada;
        int nhilos = datosHilo->nhilos;
        long long int sumaParcial = 0, sumaHilo;
        for(int i = 0; i < nhilos; i++){
                sem_wait(&entraSumador);//p(entraSumador)
                sumaHilo = listaEnlazada->posicion.suma;
                fprintf(fichero, "El hilo %d ha calculado % lld\n", listaEnlazada->posicion.identificador, sumaHilo);
                sumaParcial = (sumaParcial + sumaHilo) % (RAND_MAX / 2);
                listaEnlazada = listaEnlazada->sig;
        }
        fprintf(fichero, "La suma total es: %lld\n", sumaParcial);
}

int EsNumeroBinario(char * numero, int tamaño){
        int sol = 1;
        if(numero[tamaño] == '\n')
                numero[tamaño] = '\0';
        for(int i = 0; i < tamaño; i++){
                if(numero[i] != '1' && numero[i]!= '0')
                        sol = 0;
        }
        return sol;
}

void *Productor(void *datos){
        DATOS_HILO_PRODUCTOR *datosHilo = (DATOS_HILO_PRODUCTOR *)datos;
        int indiceEscritura = 0, tbuffer = datosHilo->tbuffer, tamañoLinea;
        FILE *fichero = datosHilo->fichero;
        char *numeroLeido = malloc(sizeof(char)*256);
        size_t n;
        while((fgets(numeroLeido, 255, fichero)) != NULL){
                tamañoLinea = strlen(numeroLeido)-1;
                if(tamañoLinea <= 32 && tamañoLinea >= 1){
                        if(EsNumeroBinario(numeroLeido,strlen(numeroLeido)-1) != 0){
                                sem_wait(&hayEspacio);
                                BufferCircular[indiceEscritura].linea = malloc(sizeof(char)*256);
                                strcpy(BufferCircular[indiceEscritura].linea, numeroLeido);
                                BufferCircular[indiceEscritura].longitud = tamañoLinea;
                                sem_post(&hayDato);
                                indiceEscritura = (indiceEscritura + 1)%tbuffer;
                        }
                }
        }
        sem_wait(&hayEspacio);
        BufferCircular[indiceEscritura].longitud = -3;
        sem_post(&hayDato);
        free(numeroLeido);
        numeroLeido = NULL;
        pthread_exit(NULL);
}

int main(int argc, char *argv[]) {
        char *listaArgumentos[] = {"procesa", argv[1], argv[2], NULL};
        int estado, codigoSalida, nhilos, tbuffer, productorHaTerminado = 0, indiceLectura = 0, contadorDatosBuffer = 0;
        long long int *resultados, sumaResultados = 0;
        pid_t pid;
        FILE *fichero, *ficheroSalida;
        DATOS_HILO_PRODUCTOR datosProductor;
        DATOS_HILO_CONSUMIDOR *datosConsumidores;
        DATOS_HILO_SUMADOR datosSumador;
        pthread_t hiloProductor, *hilosConsumidores, hiloSumador;
        NODO *listaEnlazada = NULL, *punteroTemporal, *nuevoNodo;

        if (argc != 6) {
                fprintf(stderr, "El numero de argumentos %d es incorrecto\n", argc - 1);
                exit(-1);
        }

        if ((pid = fork()) == -1) {
                fprintf(stderr, "Error en la creacion del proceso hijo\n");
                exit(-1);
        } else if (pid == 0) {
                execvp("./procesa", listaArgumentos);
                fprintf(stderr, "Error lanzando procesa.\n");
                exit(-1);
        } else {
                wait(&estado);
                codigoSalida = WEXITSTATUS(estado);
                if (codigoSalida == 2) {
                        fprintf(stderr, "Error abriendo el fichero: %s \n", argv[1]);
                        exit(-1);
                } else if (codigoSalida == 3) {
                        fprintf(stderr, "El fichero %s ya existe.\n", argv[2]);
                        exit(-1);
                }else if(codigoSalida != 1){
                        fprintf(stdout, "main : Procesado de fichero terminado con codigo de salida %d.\n", codigoSalida);
                }
        }
        //*********** Hito2 ***********
        if((nhilos = atoi(argv[3])) >1000 || nhilos < 2){
                fprintf(stderr, "main:El numero de hilos no esta en el intervalo[2,1000]\n");
                exit(-1);
        }
        if((tbuffer = atoi(argv[4])) > 1000 || tbuffer < 10){
                fprintf(stderr, "main:El tamaño del buffer no esta en el intervalo[10,1000]\n");
                exit(-1);
        }
        if((fichero = fopen(argv[2], "r")) == NULL){
                fprintf(stderr, "main:El fichero de salida no puede abrirse.\n");
                exit(-1);
        }
        if((ficheroSalida = fopen(argv[5], "w")) == NULL){
                fprintf(stderr, "main:El fichero de resultados no puede abrirse.\n");
                exit(-1);
        }
        if((BufferCircular = malloc(sizeof(LINEA)*tbuffer)) == NULL){
                fprintf(stderr, "main : Error al reservar memoria\n");
                exit(-1);
        }
        
        //Inicializamos los semaforos
        sem_init(&hayEspacio,0, tbuffer);
        sem_init(&hayDato, 0, 0);
        sem_init(&mutex_indiceLectura, 0, 1);
        sem_init(&mutex_nodo, 0, 1);
        sem_init(&entraSumador, 0, 0);

        //Configuramos los datos del hilo productor
        datosProductor.fichero = fichero;
        datosProductor.tbuffer = tbuffer;

        //Configuramos los datos de los hilos consumidores
        if((hilosConsumidores = malloc(sizeof(pthread_t) * nhilos)) == NULL){
                fprintf(stderr, "Error reservando memoria en los hilos consumidores\n");
                exit(-1);
        }
        if((resultados = malloc(sizeof(long long int) * nhilos)) == NULL){
                fprintf(stderr, "Error reservando memoria en el array resultados\n");
                exit(-1);
        }
        if((datosConsumidores = malloc(sizeof(DATOS_HILO_CONSUMIDOR) * nhilos)) == NULL){
                fprintf(stderr, "Error reservando memoria en el array de datos de los consumidores");
                exit(-1);
        }
        //Inicializamos la lista enlazada
        punteroTemporal = listaEnlazada;
        for(int i = 0; i < nhilos; i++){
                if((nuevoNodo = malloc(sizeof(NODO))) == NULL ){
                        fprintf(stderr, "Error reservando memoria en la lista enlazada\n");
                        exit(-1);
                }
                if(punteroTemporal == NULL)
                        listaEnlazada = nuevoNodo;
                else
                        punteroTemporal -> sig = nuevoNodo;
                punteroTemporal = nuevoNodo;
        }
        punteroTemporal->sig = NULL;
        punteroTemporal = listaEnlazada;
        for(int i = 0; i < nhilos; i++){
                datosConsumidores[i].identificador = i;
                datosConsumidores[i].lista = resultados;
                datosConsumidores[i].indiceLectura = &indiceLectura;
                datosConsumidores[i].tbuffer = tbuffer;
                datosConsumidores[i].listaEnlazada = &listaEnlazada;
        }

        //Configuramos los datos del hilo sumador
        datosSumador.listaEnlazada = listaEnlazada;
        datosSumador.fichero = ficheroSalida;
        datosSumador.nhilos = nhilos;

        pthread_create(&hiloProductor, NULL, Productor, (void *)&datosProductor);
        for(int i = 0; i < nhilos; i++){
                pthread_create(&hilosConsumidores[i], NULL, Consumidor, (void *)&datosConsumidores[i]);
                printf("Hilo Consumidor %d creado\n", i);fflush(stdout);
        }
        pthread_create(&hiloSumador, NULL, Sumador, (void *)&datosSumador);
        printf("Hilos Consumidores creados\n");
        pthread_join(hiloProductor,NULL);
        for(int i = 0; i < nhilos; i++){
                pthread_join(hilosConsumidores[i], NULL);
        }
        fclose(fichero);
        printf("Array resultados:\n");
        for(int i = 0; i < nhilos; i++){
                sumaResultados = (sumaResultados+resultados[i]) % (RAND_MAX/2);
                printf("El hilo numero %d ha calculado: %lld\n", i, resultados[i]);
        }
        printf("La suma es: %lld\n", sumaResultados);
}