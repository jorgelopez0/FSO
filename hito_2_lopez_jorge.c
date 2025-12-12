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

//Estructura del buffer de datos
typedef struct{
    char *linea;
    int longitud; 
}LINEA;

//Estructura de datos del productor
typedef struct{
    FILE *fichero;
    int tbuffer, *productorHaTerminado, nhilos, *contadorDatosBuffer;
}DATOS_HILO_PRODUCTOR;

//Estructura de datos del consumidor
typedef struct{
    int identificador, *productorHaTerminado, *indiceLectura, tbuffer, *contadorDatosBuffer;
    long int *lista;
}DATOS_HILO_CONSUMIDOR;

//Semaforos y buffer, variables globales
LINEA *BufferCircular;
sem_t hayEspacio;
sem_t hayDato;
sem_t mutex_indiceLectura;

//Verificar si una entrada es numerica
int esNumerica(char linea[]) {
    for (int i = 0; linea[i] != '\0' && linea[i] != '\n'; i++) {
        if (linea[i] > '9' || linea[i] < '0') {
            return 0;
        }
    }
    return 1;
}

//Pasar de binario a decimal
long long int bintoDec(char *binario){
    long long int decimal = 0;
    for(int i = 0; i < 32; i++){
        if(binario[i] == '1')
            decimal += 1LL << (31-i); 	
        }
    return decimal;
}

//Hilos consumidores
void *Consumidor(void *datos){
    DATOS_HILO_CONSUMIDOR *datosHilo = (DATOS_HILO_CONSUMIDOR *)datos;
    int identificador = datosHilo->identificador;
    int *indiceLectura = datosHilo->indiceLectura;
    int tBuffer = datosHilo->tbuffer;
    int sigue = 1;
    long int *lista = datosHilo->lista, numero_leido, suma = 0;
    LINEA lineaLeida;

    while(sigue){
        sem_wait(&hayDato);//p(hayDato)

        sem_wait(&mutex_indiceLectura);//p(mutex_indiceLectura)

        lineaLeida = BufferCircular[*indiceLectura];

        if(lineaLeida.longitud == -3){
            sem_post(&mutex_indiceLectura);//v(mutex_indiceLectura)
            sem_post(&hayDato);
            sigue = 0;
        }else{
            *indiceLectura = (*indiceLectura + 1)%tBuffer;
            sem_post(&mutex_indiceLectura);//v(mutex_indiceLectura)
            //sem_post(&hayEspacio);//v(hayEspacio)

            if(lineaLeida.longitud == 32){
                numero_leido = bintoDec(lineaLeida.linea);
                suma = (suma + numero_leido) % (RAND_MAX / 2);
            }
            sem_post(&hayEspacio);//v(hayEspacio)
        }
    }
    lista[identificador] = suma;
    pthread_exit(NULL);
}

//Verificar si un numero es binario
int EsNumeroBinario(char * numero, int tamaño){
    for(int i = 0; i < tamaño; i++){
        if(numero[i] != '1' && numero[i] != '0')
            return 0;
    }
    return 1;
}

//Hilo productor
void *Productor(void *datos){
    DATOS_HILO_PRODUCTOR *datosHilo = (DATOS_HILO_PRODUCTOR *)datos;
    int indiceEscritura = 0, tamañoLinea, tBuffer = datosHilo->tbuffer;
    FILE *fichero = datosHilo->fichero;
    char *numeroLeido = malloc(sizeof(char)*256);
    size_t n;

    while((fgets(numeroLeido, 255, fichero)) != NULL){
        tamañoLinea = strlen(numeroLeido)-1;
        if(tamañoLinea <= 32 && tamañoLinea != -1){
            if(EsNumeroBinario(numeroLeido, tamañoLinea)){
                sem_wait(&hayEspacio);//p(hayEspacio)
                BufferCircular[indiceEscritura].linea = malloc(sizeof(char)*256);
                strcpy(BufferCircular[indiceEscritura].linea, numeroLeido);
                if(BufferCircular[indiceEscritura].linea == NULL){
                    printf("ERROR: reservando memoria para la linea del buffer\n");
                    exit(-1);
                }
            
                BufferCircular[indiceEscritura].longitud = tamañoLinea;
                sem_post(&hayDato);//v(hayDato
                indiceEscritura = (indiceEscritura + 1)%tBuffer;
            }
        }
    }
    sem_wait(&hayEspacio);//p(hayEspacio)
    BufferCircular[indiceEscritura].longitud = -3;
    sem_post(&hayDato);//v(hayDato)
    free(numeroLeido);
    numeroLeido = NULL;
    pthread_exit(NULL);
}

int main(int argc, char **argv){
    char *listaArgumentos[] = {"procesa", argv[1],argv[2], NULL};
    int estado, nhilos, tbuffer, productorHaTerminado = 0, indiceLectura = 0, codigoSalida;
    long int *resultados;
    pid_t pid;
    FILE *fichero;
    DATOS_HILO_PRODUCTOR datosProductor;
    DATOS_HILO_CONSUMIDOR *datosConsumidores;
    pthread_t hiloProductor, *hilosConsumidores;

    //**********HITO 1**********//
    //Comprobamos si se han introducido los argumentos correctamente
    if(argc != 5){
        fprintf(stderr,"Uso: %s <fichero_entrada> <fichero_salida> <nhilos> <tbuffer>\n",argv[0]);
        exit(-1);
    }
    //Comprueba que no se hayan producido errores al crear el proceso hijo
    if(pid == -1){
        fprintf(stderr,"Error en la creacion del proceso hijo\n");
        exit(-1);
        
    //Ejecuta el proceso hijo
    }else if(pid == 0){
        execvp("./procesa",listaArgumentos);
        fprintf(stderr,"Error lanzando procesa\n");
        exit(1);

    //Muestra los mensajes de error o de exito
    }else {
        wait(&estado);
        codigoSalida = WEXITSTATUS(estado);
        if (codigoSalida == 2) {
            fprintf(stderr, "Error abriendo el fichero: %s \n", argv[2]);
            exit(-1);
        }else if (codigoSalida == 3){
            fprintf(stderr, "El fichero %s ya existe\n", argv[1]);
            exit(-1);
        }else{
            fprintf(stdout, "main: Procesando de fichero terminado con codigo de salida %d. \n", codigoSalida);
        }
    }

    //**********HITO 2**********//
    //Comprobamos si el tamaño de buffer y el numero de hilos son entradas numericas
    if(!esNumerica(argv[3]) || !esNumerica(argv[4])){
        fprintf(stderr, "main: Las entradas de nhilos o tbuffer no son un numero valido\n");
        exit(-1);
    }

    //Comprobamos que el numero de hilos pertenece al intervalo
    if((nhilos = atoi(argv[3])) > 1000 || nhilos < 1){
        fprintf(stderr, "main: El numero de hilos no esta en el intervalo [2,1000]\n");
        exit(-1);
    }

    //Comprobamos que el tamaño del buffer pertenece al intervalo
    if((tbuffer = atoi(argv[4])) > 1000 || tbuffer < 10){
        fprintf(stderr,"main: El tamaño del buffer no esta en el intervalo[10,1000]\n");
        exit(-1);
    }

    //Comprobamos que el fichero de salida existe
    if((fichero = fopen(argv[2], "r")) == NULL){
        fprintf(stderr, "main: El fichero de salida no puede abrirse. \n");
        exit(-1);
    }

    //Reserva de memoria para el buffer
    if((BufferCircular = malloc(sizeof(LINEA)*tbuffer)) == NULL){
        fprintf(stderr, "main: Error reservando memoria para el buffer\n");
        exit(-1);
    }

    //Inicializamos los semáforos
    sem_init(&hayEspacio, 0, tbuffer);
    sem_init(&hayDato, 0, 0);
    sem_init(&mutex_indiceLectura, 0, 1);
    
    //Configuramos los datos del hilo productor
    datosProductor.fichero = fichero;
    datosProductor.tbuffer = tbuffer;

    //Reserva de Memoria de los Hilos Consumidores
    if((hilosConsumidores = malloc(nhilos*sizeof(pthread_t))) == NULL){
        fprintf(stderr, "Error reservando memoria para los hilos consumidores\n");
        exit(-1);
    }

    //Reserva de memoria del array de resultados
    if((resultados = malloc(nhilos*sizeof(long int))) == NULL){
        fprintf(stderr, "Error reservando memoria para el array de resultados\n");
        exit(-1);
    }

    //Reserva de memoria de datos de los Hilos Consumidores
    if((datosConsumidores = malloc(nhilos*sizeof(DATOS_HILO_CONSUMIDOR))) == NULL){
        fprintf(stderr, "Error reservando memoria para el array de datos de los hilos consumidores\n");
        exit(-1);
    }

    //Configuramos los datos de los Hilos Consumidores
    for(int i = 0; i < nhilos; i++){
        datosConsumidores[i].identificador = i;
        datosConsumidores[i].lista = resultados;
        datosConsumidores[i].productorHaTerminado = &productorHaTerminado;
        datosConsumidores[i].indiceLectura = &indiceLectura;
        datosConsumidores[i].tbuffer = tbuffer; 
    }

    //Crear Hilo Productor
    pthread_create(&hiloProductor, NULL, Productor, (void *)&datosProductor);

    //Crear Hilos consumidores
    for(int i = 0; i < nhilos; i++){
        pthread_create(&hilosConsumidores[i], NULL, Consumidor, (void *)&datosConsumidores[i]);
        printf("El hilo consumidor %d ha sido creado\n", i);fflush(stdout);
    }
    printf("Hilos consumidores creados\n");fflush(stdout);

    //Espera a que el productor termine
    pthread_join(hiloProductor, NULL);
    for(int i = 0; i < nhilos; i++){
        pthread_join(hilosConsumidores[i], NULL);
    }
    fclose(fichero);
    
    //Muestra los resultados
    printf("Array de resultados:\n");
    for(int i = 0; i < nhilos; i++){
        printf("%ld\n", resultados[i]);
    }

    
    //Libera memoria
    for(int i = 0; i < tbuffer; i++){
        free(BufferCircular[i].linea);
    }
    free(resultados);
    free(hilosConsumidores);
    free(datosConsumidores);
    return 0;
}
