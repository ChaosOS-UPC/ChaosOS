#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <pthread.h>
#include <sys/wait.h>

#define NIVEL_MAX 10

volatile sig_atomic_t seguir = 1;           // [T6] notas que dejan las RAS
volatile sig_atomic_t pendientes_usr1 = 0;
volatile sig_atomic_t recibido_usr2 = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;   // [T9] el pestillo
int nivel_senales = 0, nivel_archivo = 0;            // [T9] compartidas por los threads
const char *ruta = "/proc/chaos";

void ras_usr1(int s) { (void)s; pendientes_usr1++; }   // [T6] RAS de SIGUSR1
void ras_usr2(int s) { (void)s; recibido_usr2 = 1; }   // [T6] RAS de SIGUSR2
void ras_salir(int s) { (void)s; seguir = 0; }         // [T6] RAS de Ctrl+C

void dormir_ms(int ms) { usleep(ms * 1000); }

int nivel_actual(void)
{
    pthread_mutex_lock(&mutex);     // cierro el pestillo
    int n = nivel_senales > nivel_archivo ? nivel_senales : nivel_archivo;   // <- sección crítica
    pthread_mutex_unlock(&mutex);   // abro el pestillo
    return n;
}

int leer_archivo(void)
{
    char buff[16];
    int fd = open(ruta, O_RDONLY);              // [T4] abro el archivo -> me da un canal
    if (fd < 0) return 0;
    int n = read(fd, buff, sizeof(buff) - 1);   // [T4] leo por el canal
    close(fd);                                  // [T4] cierro el canal
    if (n <= 0) return 0;
    buff[n] = '\0';
    int v = atoi(buff);
    return v > NIVEL_MAX ? NIVEL_MAX : (v < 0 ? 0 : v);
}

void *thread_control(void *arg)                 // [T9] thread 1: atiende los signals
{
    (void)arg;
    char buff[100];
    for (int ticks = 0; seguir; ticks++) {
        pthread_mutex_lock(&mutex);             // cierro el pestillo
        if (pendientes_usr1 > 0) {
            nivel_senales += pendientes_usr1;   // SIGUSR1 -> +1 nivel
            pendientes_usr1 = 0;
            if (nivel_senales > NIVEL_MAX) nivel_senales = NIVEL_MAX;
            sprintf(buff, "[mouse_troll] SIGUSR1 -> nivel %d\n", nivel_senales);
            write(1, buff, strlen(buff));       // [T4] canal 1 = pantalla
        }
        if (recibido_usr2) {
            recibido_usr2 = 0;
            nivel_senales = NIVEL_MAX;          // SIGUSR2 -> nivel máximo
            write(1, "[mouse_troll] SIGUSR2 -> CAOS MAXIMO\n", 37);
        }
        if (ticks % 5 == 0) nivel_archivo = leer_archivo();
        pthread_mutex_unlock(&mutex);           // abro el pestillo
        dormir_ms(200);
    }
    return NULL;
}

void mover_raton(int dx, int dy)
{
    char sx[12], sy[12];
    sprintf(sx, "%d", dx);
    sprintf(sy, "%d", dy);
    int pid = fork();                           // [T3] creo un hijo
    if (pid == 0) {                             // soy el hijo
        execlp("xdotool", "xdotool", "mousemove_relative", "--", sx, sy, (char *)NULL);   // [T3] me convierto en xdotool
        perror("execlp xdotool");
        exit(1);
    }
    if (pid > 0) waitpid(pid, NULL, 0);         // [T3] el padre espera al hijo -> sin zombie
}

void *thread_raton(void *arg)                   // [T9] thread 2: mueve el ratón
{
    (void)arg;
    srand(time(NULL));
    while (seguir) {
        int nivel = nivel_actual();
        if (nivel == 0) { dormir_ms(300); continue; }
        int max = nivel * 8;                    // a más nivel, más lejos
        mover_raton(rand() % (2 * max + 1) - max, rand() % (2 * max + 1) - max);
        for (int t = 0; t < 3000 / nivel && seguir && nivel_actual() <= nivel; t += 100)
            dormir_ms(100);                     // a más nivel, menos espera
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc > 1) ruta = argv[1];

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = ras_usr1;  sigaction(SIGUSR1, &sa, NULL);   // [T6] SIGUSR1 -> ras_usr1
    sa.sa_handler = ras_usr2;  sigaction(SIGUSR2, &sa, NULL);   // [T6] SIGUSR2 -> ras_usr2
    sa.sa_handler = ras_salir; sigaction(SIGINT, &sa, NULL);    // [T6] Ctrl+C  -> ras_salir
    sigaction(SIGTERM, &sa, NULL);

    char buff[100];
    sprintf(buff, "[mouse_troll] PID %d, leyendo nivel de %s\n", getpid(), ruta);
    write(1, buff, strlen(buff));

    pthread_t t1, t2;
    pthread_create(&t1, NULL, thread_control, NULL);   // [T9] creo el thread 1
    pthread_create(&t2, NULL, thread_raton, NULL);     // [T9] creo el thread 2
    pthread_join(t1, NULL);                            // [T9] espero a que acaben
    pthread_join(t2, NULL);

    write(1, "[mouse_troll] Fin\n", 18);
    return 0;
}
