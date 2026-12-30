// Va delante de cada archivo del juego (-include). Cambia las pocas llamadas que en la consola no existen o no sirven,
// sin tocar el código del juego: lo que hay detrás de los nombres Uwp_ está en main.cpp.
#pragma once
#include <direct.h>
#include <stdio.h>
#include <string.h>
#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif
SDL_Window *Uwp_Ventana(const char *titulo, int x, int y, int ancho, int alto, Uint32 opciones);
void Uwp_Presenta(SDL_Window *ventana);
void Uwp_Espera(Uint32 ms);
void Uwp_Cuadro(void);  // la llama el bucle principal (patches/01-xbox.patch)
#ifdef __cplusplus
}
#endif
#define SDL_CreateWindow Uwp_Ventana
#define SDL_GL_SwapWindow Uwp_Presenta
#define SDL_Delay Uwp_Espera

// El CRT de la Store solo trae estas con el guion bajo delante
#define strdup _strdup
#define chdir _chdir
#define getcwd _getcwd

// Un paquete no puede abrir otros programas; popen solo lo usa el modo de desarrollo del juego
#define popen(orden, modo) ((FILE *)0)
#define pclose(archivo) ((void)(archivo), 0)
