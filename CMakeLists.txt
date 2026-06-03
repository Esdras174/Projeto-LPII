cmake_minimum_required(VERSION 3.10)
project(contagem_palavras C)

set(CMAKE_C_STANDARD 99)

# Flags exigidas pelo enunciado
add_compile_options(-O2 -Wall -Wextra)

# Localiza a biblioteca de threads do sistema (pthreads no Linux/macOS)
find_package(Threads REQUIRED)

add_executable(meu_exe src/main.c)
target_link_libraries(meu_exe Threads::Threads)
