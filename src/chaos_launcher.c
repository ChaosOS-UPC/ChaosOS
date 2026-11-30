/*
 * Llancem els mòduls treballadors mitjançant fork() + excelp(), programem temporitzadors amb alarm(10) per pujar el nivell de caos periodicament enciant SIGURSR1 als fills , també podem sincronitzar el nivell amb el mòdul kernel amb open/write, campturem SIGINT per terminar tots els fills i recollir-los amb waitpid evitant processos zombie
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>

#define MAX_NIVEL 5        
#define INTERVALO_SEC 10   // Segons entre cada pujada de caos (alarm)

/* Llista d'executables treballadors que llançarà l'orquestador */
const char *workers[] = {
    "./mouse_troll",
    "./win_troll",
    "./alert_troll",
    "./update_troll"
};
#define NUM_WORKERS 4

pid_t hijos[NUM_WORKERS];  // Array per guardar els PIDs dels processos fills
int nivel_caos = 0;       
volatile sig_atomic_t ejecutar = 1; // flag segura pel bucle principal

/* Funció auxiliar: actualiza /proc/chaos si el mòdul del kernel est carregat */
void actualizar_kernel_proc(int nivel) {
    int fd = open("/proc/chaos", O_WRONLY);
    if (fd >= 0) {
        char buf[16];
        int len = snprintf(buf, sizeof(buf), "%d\n", nivel);
        write(fd, buf, len);
        close(fd);
    }
}

/* Envia una senyal (SIGUSR1, SIGUSR2 o SIGTERM) a tots els fills actius */
void enviar_a_todos(int sig) {
    for (int i = 0; i < NUM_WORKERS; i++) {
        if (hijos[i] > 0) {
            kill(hijos[i], sig);
        }
    }
}

/* Controlador de SIGALRM: se executa cada 10 segons al saltar alarm() */
void handler_alarma(int sig) {
    (void)sig;
    if (!ejecutar) return;

    if (nivel_caos < MAX_NIVEL) {
        nivel_caos++;
        printf("\n[ChaosLauncher] Nivell de caos pujat a %d/%d -> Enviant SIGUSR1\n",
               nivel_caos, MAX_NIVEL);
        actualizar_kernel_proc(nivel_caos);
        enviar_a_todos(SIGUSR1);

        if (nivel_caos == MAX_NIVEL) {
            printf("[ChaosLauncher] CAOS MÀXIM! -> Enviant SIGUSR2 (esdeveniment crític)\n");
            enviar_a_todos(SIGUSR2);
        }
    }

    /* Reprogramem l'alarma per dins de 10 segons */
    alarm(INTERVALO_SEC);
}

/* Controlador de SIGINT (Ctrl+C): aturada d'emergencia neta */
void handler_sigint(int sig) {
    (void)sig;
    ejecutar = 0;
}

int main(int argc, char *argv[]) {
    int modo_prueba = (argc > 1 && strcmp(argv[1], "--test") == 0);

    /* 1.Configurem els controladors de senyals (POSIX) */
    struct sigaction sa_alrm, sa_int;
    memset(&sa_alrm, 0, sizeof(sa_alrm));
    sa_alrm.sa_handler = handler_alarma;
    sigaction(SIGALRM, &sa_alrm, NULL);

    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = handler_sigint;
    sigaction(SIGINT, &sa_int, NULL);

    /* Reiniciem l'estat en el kernel a 0 al començar */
    actualizar_kernel_proc(0);

    /* 2.Creem els processos treballadors amb fork() + execlp() */
    for (int i = 0; i < NUM_WORKERS; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("Error en fork");
            exit(EXIT_FAILURE);
        }

        if (pid == 0) {
            /* PROCÉS FILL*/
            /* Restaurem SIGINT per defecte en el fill per que pugui terminar al rebre-lo */
            signal(SIGINT, SIG_DFL);

            if (modo_prueba) {
                /* Prova individual descrita al pla: llança 'sleep 60' */
                execlp("sleep", "sleep", "60", (char *)NULL);
            } else {
                /* Llançament real del mòdul treballador */
                execlp(workers[i], workers[i], (char *)NULL);
            }

            /* Si execlp retorna, significa que l'executable encara no esta compilat */
            fprintf(stderr, "[Fill %d] Avís: no s'ha trobat %s (encara no compilat)\n",
                    getpid(), modo_prueba ? "sleep" : workers[i]);
            exit(EXIT_FAILURE);
        }

        /*PROCÉS PARE*/
        hijos[i] = pid;
        printf("[ChaosLauncher] Llançat treballador %d -> PID %d (%s)\n",
               i + 1, pid, modo_prueba ? "sleep 60" : workers[i]);
    }

    /* 3.Iniciem el cicle de caos amb alarm() i esperem senyals amb pause() */
    printf("[ChaosLauncher] Sistema actiu. Pujant caos cada %ds. Prem Ctrl+C per aturar.\n",
           INTERVALO_SEC);
    alarm(INTERVALO_SEC);

    while (ejecutar) {
        pause(); // Dorm sense consumir CPU fins que arribi SIGALRM o SIGINT
    }

    /* 4.Parada neta (després Ctrl+C): parem fills i recollim l'estat amb waitpid() */
    printf("\n[ChaosLauncher] SIGINT rebut. Aturant treballadors...\n");
    alarm(0); // Cancel·lem qualsevol alarma pendent
    enviar_a_todos(SIGINT);

    int status;
    pid_t pid_terminado;
    while ((pid_terminado = waitpid(-1, &status, 0)) > 0) {
        if (WIFEXITED(status)) {
            printf("[ChaosLauncher] Fill PID %d ha acabat amb exit(%d)\n",
                   pid_terminado, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("[ChaosLauncher] Fill PID %d ha acabat per la senyal %d\n",
                   pid_terminado, WTERMSIG(status));
        }
    }

    actualizar_kernel_proc(0);
    printf("[ChaosLauncher] Tots els processos recollits sense zombies. Fi.\n");
    return 0;
}
