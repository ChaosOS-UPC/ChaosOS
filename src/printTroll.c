#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

//  Hace falta instalar el xdotool:
//  sudo add-apt-repository -y universe
//  sudo apt update
//  sudo apt install -y xdotool

int main(){

    pid_t pid= fork();

    if (pid == 0){
        int ventana_abierta = 0;
        pid_t pid_aux = fork();

        if (pid_aux == 0) {
            int dev_null = open("/dev/null", O_WRONLY); 
            // para que el resultado de xdotool getwindowfocus no salga por pantalla 
            if (dev_null >= 0) {
                dup2(dev_null, STDOUT_FILENO);
                close(dev_null);
            }
            //revisa que haya una ventana abierta donde el programa pueda ecribir
            execlp("xdotool", "xdotool", "getwindowfocus", NULL);
            _exit(1);
        }

        int status;
        if (pid_aux > 0 && waitpid(pid_aux, &status, 0) > 0) {
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                ventana_abierta = 1;
            }
        }

        if (ventana_abierta == 0){
            pid_t pid_nieto = fork();

            if (pid_nieto==0){
                execlp("gedit", "gedit", NULL);
                _exit(1);
            }
        }

        sleep (2);
        const char *banner =
            "███████╗██╗ ██████╗ ██████╗ \n"
            "██╔════╝██║██╔═══██╗██╔══██╗\n"
            "███████╗██║██║   ██║██████╔╝\n"
            "╚════██║██║██║   ██║██╔═══╝ \n"
            "███████║██║╚██████╔╝██║     \n"
            "╚══════╝╚═╝ ╚═════╝ ╚═╝     \n";
        execlp("xdotool", "xdotool", "type", "--", banner, NULL);
        _exit(1);

    } 

    int status;
    waitpid (pid, &status, 0);

}