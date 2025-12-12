//Autores Jorge Lopez, Antonio Torres
//Practica Fundamentos de sistemas operativos 2024/2025
#include <stdio.h>
#include <stdlib.h>

// Comprueba si la cadena es numérica
int esNumerica(char linea[]) {
    for (int i = 0; linea[i] != '\0' && linea[i] != '\n'; i++) {
        if (linea[i] > '9' || linea[i] < '0') {
            return 0;
        }
    }
    return 1;
}

int main(int argc, char *argv[]) {
    FILE *ficheroEntrada, *ficheroSalida;
    char **lineaLeida;
    long unsigned int n = 0; 

    // Comprueba si se han introducido los argumentos correctamente
    if (argc != 3) {
        fprintf(stderr, "Error: Número incorrecto de argumentos.\n");
        fprintf(stderr, "Uso: %s <arc_entrada> <arc_salida>\n", argv[0]);
        exit(-1);
    }

    // Comprueba que el fichero de entrda exista
    ficheroEntrada = fopen(argv[1], "r");
    if(ficheroEntrada == NULL){
        fprintf(stderr, "Error: No se pudo abrir el fichero de entrada.\n");
        exit(2);
    }

    // Comprueba que el fichero de salida no exista
    ficheroSalida = fopen(argv[2], "r");
    if (ficheroSalida != NULL) {
        fprintf(stderr, "Error: El archivo de salida '%s' ya existe.\n", argv[2]);
        fclose(ficheroEntrada);
        exit(3);
    }

    // Mientras no se termine el fichero de entrada, lee la siguiente linea y la procesa
    ficheroSalida = fopen(argv[2], "w");
    while( (n = getline(lineaLeida, &n, ficheroEntrada)) != -1){
        if (esNumerica(*lineaLeida)) {
            fputs(*lineaLeida, ficheroSalida);
        }
    }

    //Mensaje de exito
    printf("procesa: Procesado el fichero <%s>. Resultado escrito en <%s>.\n", argv[1], argv[2]);

    // Libera memoria y cierra ficheros
    free(*lineaLeida);
    fclose(ficheroEntrada);
    fclose(ficheroSalida);
    
    return 0;
}