/*
 * Keyboard Troll (lib_key.so)
 * Intercepta read() amb LD_PRELOAD: quan es llegeix del canal 0 (teclat),
 * canvia algunes lletres per altres d'aleatòries abans de retornar el buffer.
 * Ús: LD_PRELOAD=./lib_key.so cat
 */
#define _GNU_SOURCE
#include <dlfcn.h> 
#include <unistd.h>
#include <stdlib.h>
#include <ctype.h> 

// Tipus "punter a una funció com read" (com sighandler_t a signal)
typedef ssize_t (*read_t)(int fd, void *buf, size_t count);

#define PROBABILITAT 25 // % de lletres que es canvien

// Mateix nom i paràmetres que read(): el programa crida aquesta en lloc de l'original
ssize_t read(int fd, void *buf, size_t count)
{
    static read_t real_read = NULL;   // read original (static: es conserva entre crides)
    static int llavor_iniciada = 0;   // per fer srand una sola vegada

    // Busquem el read original (el següent després del nostre) només la primera vegada
    if (real_read == NULL) {
        real_read = dlsym(RTLD_NEXT, "read");
    }

    // Si no el trobem, avisem pel canal 2 i retornem error
    if (real_read == NULL) {
        const char missatge[] = "Error: no s'ha pogut trobar read()\n";
        write(2, missatge, sizeof(missatge) - 1);   // -1: sense el '\0'
        return -1;
    }

    // Llavor diferent per a cada procés
    if (!llavor_iniciada) {
        srand(getpid());
        llavor_iniciada = 1;
    }

    // Lectura real
    ssize_t bllegits = real_read(fd, buf, count);

    // Només trollegem el canal 0 i si s'ha llegit alguna cosa
    if (fd == 0 && bllegits > 0) {
        char *bytes = (char *)buf;   // void* -> char* per accedir byte a byte

        for (ssize_t i = 0; i < bllegits; i++) {
            // Només lletres: no toquem '\n', espais ni caràcters de control
            if (isalpha((unsigned char)bytes[i])) {
                if (rand() % 100 < PROBABILITAT) {
                    bytes[i] = 'a' + rand() % 26;   // lletra aleatòria
                }
            }
        }
    }
    return bllegits;   // el programa rep el mateix nombre de bytes
}
