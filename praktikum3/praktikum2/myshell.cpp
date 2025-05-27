#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <unistd.h>//für systemaufrufe wie fork und execvp
#include <sys/wait.h>//für waitpid
#include <cstring>
# include<limits>
using namespace std;


vector<pid_t> background_pids;//liste der hintergrundprozess id

//Anzeigen hintergrundprozesse
void printBackgroundPIDs() {
    cout << "[Hintergrund: ";
    for (pid_t pid : background_pids) {
        cout << pid << " ";
    }
    cout << "]" << endl;
}

//entfernt beendete prozesse aus der hintergrundliste
void cleanupBackgroundProcesses() {
    for (size_t i = 0; i < background_pids.size(); ) {
        int status;
        pid_t result = waitpid(background_pids[i], &status, WNOHANG);//pas blocker ,controle si le prozess est fini
        if (result > 0) {//le processus est fini,supprimer de la liste
            background_pids.erase(background_pids.begin() + i);
        } else {
            ++i;//au processus suivant
        }
    }
}


int main() {
    string line;

    while (true) {
        cleanupBackgroundProcesses();//hintergrung alte rangee

        cout << "myshell> ";
        getline(cin, line);
        if (line.empty()) continue;


        if (line == "logout") {
            cout << "Wollen Sie die Shell wirklich beenden (J/N)? ";
            char antwort;
            cin >> antwort;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (antwort == 'J' || antwort == 'j') {
                break;
            } else {
                continue;
            }
        }

//eingabezeile in Tokens aufteilen
        vector<string> tokens;
        istringstream iss(line);
        string token;
        bool background = false;//wird true wenn man & eingegeben hat

        while (iss >> token) {
            if (token == "&") {
                background = true;//hintergrungausführung aktivieren
            } else {
                tokens.push_back(token);
            }
        }

        if (tokens.empty()) continue;

        //excvp vorbereiten
        vector<char*> args;
        for (string& arg : tokens) {
            args.push_back(&arg[0]);
        }
        args.push_back(nullptr);  //zeiger auf den ersten buchstaben
   pid_t pid = fork();//neues prozess mit fork
        if (pid < 0) {
            perror("Fehler bei fork()");
            continue;
        } else if (pid == 0) {
            //kindprozess
            execvp(args[0], args.data());//führt das programm auf
            perror("Fehler bei execvp");//wenn execvp fehlschlägt
            exit(EXIT_FAILURE);//beendet sich mit fehler
        } else {
            //elternprozess
            if (background) {
                background_pids.push_back(pid);//pid für prozess im hintergrung speichern und anzeigen
                printBackgroundPIDs();
            } else {
                waitpid(pid, nullptr, 0);//vordergrung auf beendigung warten
            }
        }
    }


    cout << "Shell beendet." << endl;
    return 0;
}
