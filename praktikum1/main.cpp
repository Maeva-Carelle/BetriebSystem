#include<fstream>
#include <iostream>
#include <sys/resource.h>
#include <unistd.h>
#include <cstdlib>

using namespace std;

void showUsage(const string& context, ofstream& logFile) {
    rusage usage;//füllt die struktur mit usage mit resourcendaten des aktuellen prozesses
    getrusage(RUSAGE_SELF, &usage);
    logFile<< "[" << context << "]" << endl;
    logFile<< "User CPU time: " << usage.ru_utime.tv_sec + usage.ru_utime.tv_usec / 1e6 << " sec" << endl;
    logFile<< "System CPU time: " << usage.ru_stime.tv_sec + usage.ru_stime.tv_usec / 1e6 << " sec" << endl;
    logFile<< "Max resident set size: " << usage.ru_maxrss << " KB (Linux-specific)" << endl;
    logFile<< "----------------------" << endl;
}

void funcMem(size_t n,ofstream& logFile) {
     const size_t step=100000000;
    int* array = new int[n];
    for (size_t i = 0; i < n; ++i) {
        array[i] = i;
          if(i%step ==0){
     logFile<<"Allocated up to: "<<i<<" elements"<<endl;
    showUsage("Inside funcMem",logFile);
}
    }
    showUsage("After funcMem allocation",logFile);

    delete[] array;
}

void funcRec(int depth, int maxDepth, int* baseAddr,ofstream& logFile) {
    int localVar = 0;//bei jeder ebene wird eine lokale variable angelegt
    if (depth % 1000 == 0) {
        logFile<< "Recursion depth: " << depth << endl;
        logFile << "Stack size approx: " << abs(&localVar - baseAddr) * sizeof(int) << " bytes" << endl;
        showUsage("Inside funcRec",logFile);
    }

    if (depth < maxDepth) {
        funcRec(depth + 1, maxDepth, baseAddr,logFile);
    }
}

void printLimits(ofstream& logFile) {
    rlimit lim;

    getrlimit(RLIMIT_STACK, &lim);
    logFile << "Stack limit: " << lim.rlim_cur / 1024 << " KB" << endl;

    getrlimit(RLIMIT_DATA, &lim);
    logFile << "Heap (data) limit: " << lim.rlim_cur / 1024 << " KB" << endl;

    logFile<< "======================" << endl;
}


int main() {
ofstream logFile("memory_usage_results.txt");
if(!logFile.is_open()){
cerr<<"Error opening file for writing!"<<endl;
return 1;
}
    printLimits(logFile);
logFile<<"Testing memory allocation..."<<endl;



    funcMem(1000000000,logFile);//nach dem wert von 2000000000 killed



    int base = 0;
logFile<<"testing recursion..."<<endl;
    funcRec(0, 10000, &base,logFile); //nach dem  wert von 65400 stackoverflow

logFile.close();
    return 0;

}
