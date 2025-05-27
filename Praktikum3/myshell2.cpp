#include <string>
#include<iostream>
#include<vector>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>
#include <csignal>
#include <signal.h>
#include <cstring>
#include <algorithm>
#include <limits>
using namespace std;

vector<pid_t> background_pids;
pid_t foreground_pid = -1;
bool foreground_stopped=false;//ob der vordergrundProzesse gestoppt wurde



// liste im hintergrundprozesse
void printBackgroundPIDs() {
    if (!background_pids.empty()) {
        cout << "[Hintergrund: ";
        for (pid_t pid : background_pids) cout << pid << " ";
        cout << "]" << endl;
    }
}

// entfernt die beendete hintergrundprozesse(zommbies)
void cleanupBackgroundProcesses() {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        auto it = find(background_pids.begin(), background_pids.end(), pid);
        if (it != background_pids.end()) {
            background_pids.erase(it);
        }
    }
}

// verwaltung von cntl Z
void handle_SIGTSTP(int sig) {
    if (foreground_pid > 0) {
        kill(foreground_pid, SIGTSTP);
foreground_stopped=true;
        cout << " [SIGTSTP: pid " << foreground_pid << "]" << endl;
    }
}


//signal-handler für beendete kindprozesse
void handle_SIGCHLD(int sig) {
    cleanupBackgroundProcesses();
}

int main() {
    signal(SIGTSTP, handle_SIGTSTP);//reaktion auf Ctrl Z aktivieren
    signal(SIGCHLD, handle_SIGCHLD);

    string line;
    cout << "Welcome to myshell!" << endl;



    while (true) {
        cleanupBackgroundProcesses();
        cout << "$ ";
        getline(cin, line);
        if (line.empty()) continue;

        istringstream iss(line);
        string command;
        iss >> command;
//logout

if (command == "logout") {
            if (!background_pids.empty()) {
                cout << "logout nicht möglich. Es laufen noch Prozesse im Hintergrund mit den PIDs: ";
                for (pid_t pid : background_pids) cout << pid << " ";
                cout << endl;

 // Hinterprozesse beenden
                for (pid_t pid : background_pids) {
                    cout << "... hier den Hintergrundprozess " << pid << " beenden ..." << endl;
                    kill(pid, SIGTERM);
                    waitpid(pid, nullptr, 0);
                }
                background_pids.clear();

                continue;
            }
            char antwort;
            cout << "Wollen Sie die Shell wirklich beenden (J/N)? ";
            cin >> antwort;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (antwort == 'J' || antwort == 'j') break;
            else continue;
        }

        // stop <pid>
        if (command == "stop") {
            pid_t pid;
            if (iss >> pid) {
                if (kill(pid, SIGTSTP) == 0)
                    cout << "Prozess " << pid << " wurde angehalten." << endl;
                else
                    perror("Fehler bei stop");
            } else {
                cout << "Benutzung: stop <pid>" << endl;
            }
            continue;
        }

        // cont <pid>
        if (command == "cont") {
            pid_t pid;
            if (iss >> pid) {
                if (kill(pid, SIGCONT) == 0){
                    cout << "Prozess " << pid << " läuft weiter." << endl;



 // simulieren die reaktivierung von prozesse falss die im vordergrung war
                    if (foreground_pid == pid) {
                        sleep(1);
                        cout << "^Z [SIGTSTP: pid " << pid <<"]"<<endl;
                        cout << "... hier den Vordergrundprozess " << pid << " beenden ..." << endl;
                       kill(pid, SIGTERM);
                        waitpid(pid, nullptr,0);


                       foreground_pid =-1;
                    foreground_stopped=false;
                    }
                  } else {
                    perror("Fehler bei cont");
                }
          }else {
                cout << "Benutzung: cont <pid>" << endl;
            }
            continue;
        }


 // Befehle ausführung
        vector<string> tokens;
        tokens.push_back(command);
        string token;
        bool background = false;

        while (iss >> token) {
            if (token == "&") background = true;
            else tokens.push_back(token);
        }

        vector<char*> args;
        for (string& t : tokens) args.push_back(&t[0]);
        args.push_back(nullptr);

        pid_t pid = fork();
        if (pid < 0) {
            perror("Fehler bei fork()");
            continue;
        }
//kindprozesse  führt befehl auf
         if (pid == 0) {
            setpgid(0, 0); // neue Prozessgruppe
            execvp(args[0], args.data());
            perror("Fehler bei execvp");
            exit(1);
        } else {
            if (background) {
                background_pids.push_back(pid);//prozesse im hintergrund speichein
                printBackgroundPIDs();
            } else {
                foreground_pid = pid;
         waitpid (pid,nullptr,WUNTRACED);//warten auf stop
               if(!foreground_stopped){
                foreground_pid=-1;
     }
                foreground_stopped =false;
            }
        }
    }

    cout << "Shell beendet." << endl;
    return 0;
}
