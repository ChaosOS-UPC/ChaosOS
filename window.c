#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <time.h>

volatile sig_atomic_t nivel_caos = 0;
volatile sig_atomic_t activar_movimiento = 0;
volatile sig_atomic_t ejecutar = 1;

void handler_sigusr1(int sig) {
    (void)sig;
    nivel_caos++;
    activar_movimiento = 1;
}

void handler_sigint(int sig) {
    (void)sig;
    ejecutar = 0;
}

void alterar_ventana(int intensidad) {
    int rango = 45 * intensidad;
    if (rango > 400) rango = 400;

    int dx = (rand() % (2 * rango + 1)) - rango;
    int dy = (rand() % (2 * rango + 1)) - rango;
    if (dx == 0 && dy == 0) dx = 50;

    const char *session_type = getenv("XDG_SESSION_TYPE");
    int es_wayland = (session_type != NULL && strcmp(session_type, "wayland") == 0);

    if (es_wayland) {
        printf("\033]0;CHAOS MODE [Nivel %d] - ¡Atrápame si puedes!\007", intensidad);
        fflush(stdout);

        int ancho = 250 + ((intensidad * 150) % 700);
        int alto  = 120 + ((intensidad * 110) % 500);

        pid_t pid = fork();
        if (pid == 0) {
            if (freopen("/dev/null", "w", stdout) == NULL) _exit(EXIT_FAILURE);
            if (freopen("/dev/null", "w", stderr) == NULL) _exit(EXIT_FAILURE);

            char titulo[64], str_ancho[16], str_alto[16];
            snprintf(titulo, sizeof(titulo), "ChaosOS Alert #%d (%dx%d)", intensidad, ancho, alto);
            snprintf(str_ancho, sizeof(str_ancho), "%d", ancho);
            snprintf(str_alto, sizeof(str_alto), "%d", alto);

            execlp("zenity", "zenity",
                   "--warning",
                   "--title", titulo,
                   "--text", "¡Inestabilidad crítica en el gestor de ventanas!",
                   "--width", str_ancho,
                   "--height", str_alto,
                   "--timeout", "3",
                   (char *)NULL);
            _exit(EXIT_FAILURE);
        } else if (pid > 0) {
            waitpid(-1, NULL, WNOHANG);
        }

        printf("[win_troll] (Wayland) Nivel caos: %d | Ventana generada: %dx%d px\n",
               intensidad, ancho, alto);
    } else {
        pid_t pid = fork();
        if (pid < 0) {
            perror("[win_troll] Error en fork()");
            return;
        }

        if (pid == 0) {
            char str_dx[16], str_dy[16];
            snprintf(str_dx, sizeof(str_dx), "%d", dx);
            snprintf(str_dy, sizeof(str_dy), "%d", dy);

            execlp("xdotool", "xdotool",
                   "getactivewindow",
                   "windowmove", "--relative", "--",
                   str_dx, str_dy,
                   (char *)NULL);

            perror("[win_troll] Error ejecutando xdotool");
            _exit(EXIT_FAILURE);
        } else {
            int status;
            waitpid(pid, &status, 0);
            printf("[win_troll] (X11) Nivel caos: %d | Ventana desplazada (%d, %d) px\n",
                   intensidad, dx, dy);
        }
    }
}

int main(void) {
    srand((unsigned int)time(NULL));

    struct sigaction sa_usr1, sa_int;
    sa_usr1.sa_handler = handler_sigusr1;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = 0;
    sigaction(SIGUSR1, &sa_usr1, NULL);

    sa_int.sa_handler = handler_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    sigaction(SIGINT, &sa_int, NULL);

    const char *sesion = getenv("XDG_SESSION_TYPE");
    printf("=== Window Troll iniciado (PID: %d | Entorno: %s) ===\n",
           getpid(), sesion ? sesion : "desconocido");
    printf("Esperando señal SIGUSR1 para alterar ventanas (Ctrl+C para salir)...\n");

    while (ejecutar) {
        pause();
        while (waitpid(-1, NULL, WNOHANG) > 0);

        if (activar_movimiento && ejecutar) {
            activar_movimiento = 0;
            alterar_ventana(nivel_caos);
        }
    }

    while (waitpid(-1, NULL, WNOHANG) > 0);
    printf("\n[win_troll] Señal SIGINT recibida. Cerrando limpiamente.\n");
    return EXIT_SUCCESS;
}
