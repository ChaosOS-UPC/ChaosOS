#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

// hi ha printfs innecessaris per comprovar que funciona

int nivell_caos = 0;
int disparar_climax = 0; // indica quan activar zenity (rep SIGUSR2)
int sortir = 0; // indica quan sortir del bucle principal (rep SIGINT o SIGTERM)
pid_t zenity_pid = -1; // pid del fill que executa zenity (-1 si no esta actiu)

// captura els senyals i actualitza les variables d'estat
void manejador_senyals(int sig){
    // reassigna el handler per que no es reestableixi a SIG_DFL
    signal(sig, manejador_senyals);
    if(sig == SIGUSR1) nivell_caos++;
    else if(sig == SIGUSR2) disparar_climax = 1;
    else if(sig == SIGINT || sig == SIGTERM) sortir = 1;
    else if(sig == SIGCHLD){} // desbloqueja el pause()
}

// crea un fill i substitueix la seva imatge per zenity a pantalla completa
void llancar_actualitzacio(){
    // evita obrir mes d'una finestra
    if(zenity_pid > 0) return;
    pid_t pid = fork();
    if(pid < 0){
        perror("Error en fork");
        return;
    }
    if(pid == 0){
        // executa zenity
        execlp("zenity", "zenity", "--progress", "--pulsate", "--no-cancel", "--text=Actualitzant el sistema...", "--width=1920", "--height=1080", (char*)NULL);
        perror("Error en execlp");
        exit(-1);
    }
    else{
        zenity_pid = pid;
        printf("[update_troll] Finestra llancada (PID fill: %d)\n", zenity_pid);
    }
}

// finalitza el fill que feia zenity i es recull amb waitpid
void netejar_fill(){
    if(zenity_pid > 0){
        kill(zenity_pid, SIGTERM);
        waitpid(zenity_pid, NULL, 0);
        printf("[update_troll] Proces zenity (%d) finalitzat i recollit.\n", zenity_pid);
        zenity_pid = -1;
    }
}

// registra els senyals i mante el proces en espera fins a rebre ordres
int main(){
    // configurem els senyals per ser manejats al handler
    signal(SIGUSR1, manejador_senyals);
    signal(SIGUSR2, manejador_senyals);
    signal(SIGINT, manejador_senyals);
    signal(SIGTERM, manejador_senyals);
    signal(SIGCHLD, manejador_senyals);
    printf("[update_troll] Iniciat (PID: %d). Esperant senyals...\n", getpid());
    int ultim_nivell = 0;
    while(!sortir){
        // bloqueja el proces fins que arribi alguna senyal
        pause();
        if(nivell_caos > ultim_nivell){
            ultim_nivell = nivell_caos;
            printf("[update_troll] Rebut SIGUSR1 -> Nivell de caos actual: %d\n", ultim_nivell);
        }
        // comença el caos, s'activa zenity en llancar_actualitzacio()
        if(disparar_climax){
            printf("[update_troll] Rebut SIGUSR2 -> Llancant climax...\n");
            llancar_actualitzacio();
            disparar_climax = 0;
        }
        // comprova si el proces fill ha acabat
        if(zenity_pid > 0){
            if(waitpid(zenity_pid, NULL, WNOHANG) == zenity_pid) zenity_pid = -1;
        }
    }
    printf("\n[update_troll] Senyal de parada rebut. Netejant recursos...\n");
    netejar_fill();
    exit(0);
}