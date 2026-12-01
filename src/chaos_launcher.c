
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <string.h>

#define NUM_DAEMONS 3
#define MAX_NIVEL 5
#define INTERVALO_SEG 10
#define TEMPS_CAOS_MAXIM 15

volatile sig_atomic_t alarma_rebuda = 0;
volatile sig_atomic_t terminar = 0;

/* Manejador per al temporitzador (SIGALRM) */
void handler_alrm(int sig) {
    (void)sig;
    alarma_rebuda = 1;
}

/* Manejador per a l'aturada neta (SIGINT / SIGTERM) */
void handler_int(int sig) {
    (void)sig;
    terminar = 1;
}

/* Escriu el nivell actual de caos a /proc/chaos per comunicar-lo amb el kernel */
void actualizar_proc_chaos(int nivel) {
    int fd = open("/proc/chaos", O_WRONLY);
    if (fd >= 0) {
        char buf[16];
        int len = snprintf(buf, sizeof(buf), "%d\n", nivel);
        write(fd, buf, len);
        close(fd);
    }
}

/* Llança un mòdul puntual (alert_troll o print_troll) en un nivell concret */
void lanzar_puntual(const char *binario) {
    pid_t p = fork();
    if (p == 0) {
        execlp(binario, binario, (char *)NULL);
        perror(binario);
        _exit(1);
    }
}

int main(void) {
    /* Processos persistents que escolten SIGUSR1, SIGUSR2 i SIGINT */
    const char *daemons[NUM_DAEMONS] = {
        "./mouse_troll",
        "./win_troll",
        "./update_troll"
    };
    pid_t pids[NUM_DAEMONS];

    /* Configuració segura dels senyals amb sigaction() */
    struct sigaction sa_alrm, sa_int;
    memset(&sa_alrm, 0, sizeof(sa_alrm));
    sa_alrm.sa_handler = handler_alrm;
    sigaction(SIGALRM, &sa_alrm, NULL);

    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = handler_int;
    sigaction(SIGINT, &sa_int, NULL);
    sigaction(SIGTERM, &sa_int, NULL);

    printf("[ChaosLauncher] Iniciant orquestrador (PID: %d)...\n", getpid());

    /* Creació dels processos treballadors persistents */
    for (int i = 0; i < NUM_DAEMONS; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("[ChaosLauncher] Error en fork()");
        } else if (pids[i] == 0) {
            execlp(daemons[i], daemons[i], (char *)NULL);
            perror(daemons[i]);
            _exit(1);
        } else {
            printf("[ChaosLauncher] Treballador %s llançat (PID: %d)\n", daemons[i], pids[i]);
        }
    }

    int nivel = 0;
    alarm(INTERVALO_SEG);

    /* Bucle principal d'escalat progressiu i auto-aturada */
    while (!terminar) {
        pause();

        /* Recull els processos puntuals que ja hagin acabat per evitar zombies */
        while (waitpid(-1, NULL, WNOHANG) > 0);

        if (alarma_rebuda && !terminar) {
            alarma_rebuda = 0;

            if (nivel < MAX_NIVEL) {
                nivel++;
                actualizar_proc_chaos(nivel);
                printf("[ChaosLauncher] Nivell de caos pujat a %d/%d -> Enviant SIGUSR1\n", nivel, MAX_NIVEL);

                /* Notifiquem als treballadors persistents que pugin d'intensitat */
                for (int i = 0; i < NUM_DAEMONS; i++) {
                    if (pids[i] > 0) {
                        kill(pids[i], SIGUSR1);
                    }
                }

                /* Esdeveniments puntuals segons el nivell */
                if (nivel == 2 || nivel == 4) {
                    printf("[ChaosLauncher] Nivell %d -> Llançant avís sonor (alert_troll)\n", nivel);
                    lanzar_puntual("./alert_troll");
                }
                if (nivel == 3) {
                    printf("[ChaosLauncher] Nivell 3 -> Llançant escriptura fantasma (print_troll)\n");
                    lanzar_puntual("./print_troll");
                }

                if (nivel == MAX_NIVEL) {
                    printf("[ChaosLauncher] CAOS MÀXIM! -> Enviant SIGUSR2 (s'aturarà automàticament en %d segons)\n", TEMPS_CAOS_MAXIM);
                    for (int i = 0; i < NUM_DAEMONS; i++) {
                        if (pids[i] > 0) {
                            kill(pids[i], SIGUSR2);
                        }
                    }
                    alarm(TEMPS_CAOS_MAXIM);
                } else {
                    alarm(INTERVALO_SEG);
                }
            } else {
                /* S'ha esgotat el temps de caos màxim: activem l'aturada automàtica */
                printf("\n[ChaosLauncher] Temps de demostració finalitzat. Aturant tot automàticament...\n");
                terminar = 1;
            }
        }
    }

    /* Tancament net: atura els treballadors i espera la seva finalització */
    printf("[ChaosLauncher] Aturant treballadors...\n");
    for (int i = 0; i < NUM_DAEMONS; i++) {
        if (pids[i] > 0) {
            kill(pids[i], SIGINT);
            int status;
            waitpid(pids[i], &status, 0);
            if (WIFEXITED(status)) {
                printf("[ChaosLauncher] Fill PID %d ha acabat amb exit(%d)\n", pids[i], WEXITSTATUS(status));
            } else {
                printf("[ChaosLauncher] Fill PID %d finalitzat per senyal\n", pids[i]);
            }
        }
    }

    /* Tanca qualsevol finestra emergent residual (zenity, gedit, etc.) i recull zombies */
    system("pkill -f zenity 2>/dev/null");
    while (waitpid(-1, NULL, WNOHANG) > 0);
    printf("[ChaosLauncher] Tots els processos recollits sense zombies. Sistema restaurat!\n");
    return 0;
}
