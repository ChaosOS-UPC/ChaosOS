
#define _GNU_SOURCE
#include <dlfcn.h>
#include <unistd.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#define PROBABILIDAD 10

ssize_t read(int fd, void *buf, size_t count){
    // Puntero a la función read original
    static ssize_t (*real_read)(int fd, void *buf, size_t count) = NULL;

    // Bandera para inicializar la semilla una sola vez
    static int semilla_iniciada = 0;

    // Buscar la función read original
    if (real_read == NULL) {
        real_read = dlsym(RTLD_NEXT, "read");
    }

    // Comprobar si se ha encontrado la función original
    if (real_read == NULL) {
        return -1;
    }

    // Inicializar el generador de números aleatorios
    if (!semilla_iniciada) {
        srand(time(NULL));
        semilla_iniciada = 1;
    }

    // Ejecutar la función read original
    ssize_t n = real_read(fd, buf, count);

    // Modificar únicamente la entrada estándar
    if (fd == 0 && n > 0) {

        // Convertir el buffer void* en char*
        char *bytes = (char *)buf;

        // Recorrer los bytes recibidos
        for (ssize_t i = 0; i < n; i++) {

            // Comprobar si el carácter es una letra
            if (isalpha((unsigned char)bytes[i])) {

                // Aplicar la probabilidad de modificación
                if (rand() % 100 < PROBABILIDAD) {

                    // Sustituir por una letra aleatoria
                    bytes[i] = 'a' + rand() % 26;
                }
            }
        }
    }
    // Devolver el número de bytes leídos
    return n;
}
