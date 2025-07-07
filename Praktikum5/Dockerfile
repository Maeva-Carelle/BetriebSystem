# Base image
FROM ubuntu:latest

# Installer GCC
RUN apt-get update && apt-get install -y g++

# Copier le programme
COPY cpu_ram_stress.cpp /cpu_ram_stress.cpp

# Compiler le programme
RUN g++ /cpu_ram_stress.cpp -o /cpu_ram_stress

# Lancer le programme
CMD ["/cpu_ram_stress"]
