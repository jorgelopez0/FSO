//Autores Jorge Lopez, Antonio Torres
//Practica Fundamentos de sistemas operativos curso 2024/2025

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>


int main(int argc, char *argv[]){
    char *listaArgumentos[]= {"procesa", argv[1],argv[2], NULL};
    int estado, codigoSalida;
    pid_t pid = fork();
    FILE *fichero;

    //Comprueba si se han introducido los argumentos correctamente
    if(argc != 3){
        fprintf(stderr,"Uso: %s <arc_entrada> <arc_salida> ",argv[0]);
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


}
