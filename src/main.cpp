// La entrada del juego en la Xbox (UWP). El juego es un programa SDL2 + OpenGL normal: su main() se compila con el
// nombre Juego_Main y se llama desde aquí, con todo lo que en el PC da por hecho ya preparado.
//
// 1. La carpeta del paquete es de solo lectura, y el juego escribe al lado de donde está: el directorio de trabajo
//    pasa a ser LocalState. Lo que viaja en el paquete se copia allí: «datos\fijos» siempre que cambie, y
//    «datos\iniciales» solo si falta, para no pisar lo que el jugador haya ajustado.
// 2. En una consola no se ve la salida del programa: va a salida.txt y errores.txt, y arranque.txt cuenta el
//    arranque y las caídas. ritmo.txt dice cada 10 s a cuántas imágenes va; así se mide sin capturas, que frenan.
// 3. Presentar en las primeras imágenes estropea el OpenGL de Mesa para siempre: las 32 primeras no se enseñan.
// 4. argumentos.txt, si existe en LocalState, le pasa opciones al juego (una por línea), y mesa-env.txt, variables
//    de entorno (CLAVE=valor). Sirven para probar desde el PC sin volver a instalar.
// 5. En modo desarrollador la consola cierra el juego al rato de salir a Home. El sitio se guarda al salir y cada 10 s
//    (saves\save99.sav), y al abrir se vuelve a él, pero solo si lo cerró la consola: quien cierra el juego desde la
//    guía empieza por el título.
#include <windows.h>
#include <d3d12.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>
#include <vector>

#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Display.h>
#include <winrt/Windows.Security.ExchangeActiveSyncProvisioning.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.ViewManagement.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "recetas.h"

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

extern "C" {
int Juego_Main(int argc, char **argv);
// Lo que se usa del motor (src/zelda_rtl.h): guardar y cargar el estado entero en saves\save<n>.sav
void SaveLoadSlot(int orden, int n);
void ZeldaApuLock(void);
void ZeldaApuUnlock(void);
enum { kGuardar = 0, kCargar = 1 };
// Las cabeceras las esconden a las aplicaciones de la Store, pero el sistema las tiene
__declspec(dllimport) PVOID WINAPI AddVectoredExceptionHandler(ULONG, PVECTORED_EXCEPTION_HANDLER);
__declspec(dllimport) USHORT WINAPI RtlCaptureStackBackTrace(ULONG, ULONG, PVOID *, PULONG);
}

static const ULONGLONG g_abierto = GetTickCount64();
static std::wstring g_datos, g_paquete;  // LocalState y la carpeta del paquete, con la barra al final

static std::string Utf8(const std::wstring &t) {
  std::string s(WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), nullptr, 0, nullptr, nullptr), 0);
  WideCharToMultiByte(CP_UTF8, 0, t.data(), (int)t.size(), s.data(), (int)s.size(), nullptr, nullptr);
  return s;
}

static void Escribe(const wchar_t *archivo, const char *formato, va_list lista) {
  if (g_datos.empty()) return;
  FILE *f = nullptr;
  if (fopen_s(&f, Utf8(g_datos + archivo).c_str(), "a") || !f) return;
  fprintf(f, "%7.1f s  ", (GetTickCount64() - g_abierto) / 1000.0);
  vfprintf(f, formato, lista);
  fputc('\n', f);
  fclose(f);
}
void Apunta(const char *formato, ...) {
  va_list lista;
  va_start(lista, formato);
  Escribe(L"arranque.txt", formato, lista);
  va_end(lista);
}
static void Ritmo(const char *formato, ...) {
  va_list lista;
  va_start(lista, formato);
  Escribe(L"ritmo.txt", formato, lista);
  va_end(lista);
}

// ---- Lo que viaja en el paquete

static void Copia(const std::wstring &de, const std::wstring &a, bool solo_si_falta) {
  WIN32_FIND_DATAW d;
  HANDLE h = FindFirstFileExW((de + L"*").c_str(), FindExInfoBasic, &d, FindExSearchNameMatch, nullptr, 0);
  if (h == INVALID_HANDLE_VALUE) return;
  do {
    const std::wstring nombre = d.cFileName;
    if (nombre == L"." || nombre == L"..") continue;
    if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
      CreateDirectoryW((a + nombre).c_str(), nullptr);
      Copia(de + nombre + L"\\", a + nombre + L"\\", solo_si_falta);
      continue;
    }
    WIN32_FILE_ATTRIBUTE_DATA hay;
    if (GetFileAttributesExW((a + nombre).c_str(), GetFileExInfoStandard, &hay) &&
        (solo_si_falta || (hay.nFileSizeLow == d.nFileSizeLow && !CompareFileTime(&hay.ftLastWriteTime, &d.ftLastWriteTime))))
      continue;
    const bool bien = CopyFileW((de + nombre).c_str(), (a + nombre).c_str(), FALSE);
    const DWORD error = GetLastError();
    if (bien) SetFileAttributesW((a + nombre).c_str(), FILE_ATTRIBUTE_NORMAL), Apunta("copiado: %s", Utf8(nombre).c_str());
    else Apunta("NO se pudo copiar %s: error %lu", Utf8(nombre).c_str(), error);
  } while (FindNextFileW(h, &d));
  FindClose(h);
}

static std::vector<std::string> Lineas(const wchar_t *archivo) {
  std::vector<std::string> lineas;
  FILE *f = nullptr;
  if (fopen_s(&f, Utf8(g_datos + archivo).c_str(), "rb") || !f) return lineas;
  for (char l[2048]; fgets(l, sizeof(l), f);) {
    l[strcspn(l, "\r\n")] = 0;
    if (*l && *l != '#') lineas.push_back(l);
  }
  fclose(f);
  return lineas;
}

// ---- Las caídas

static std::string Donde(const void *direccion) {
  HMODULE m = nullptr;
  wchar_t ruta[512] = L"(sin módulo)";
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)direccion, &m) && m)
    GetModuleFileNameW(m, ruta, 512);
  const wchar_t *nombre = wcsrchr(ruta, L'\\');
  char texto[600];
  snprintf(texto, sizeof(texto), "%s+0x%llX", Utf8(nombre ? nombre + 1 : ruta).c_str(), (unsigned long long)((const char *)direccion - (const char *)m));
  return texto;
}
static void Pila() {
  void *pila[24];
  const USHORT n = RtlCaptureStackBackTrace(2, 24, pila, nullptr);
  for (USHORT i = 0; i < n; i++) Apunta("    %s", Donde(pila[i]).c_str());
}
// Solo mira: lo que el juego o Mesa sepan recoger, lo siguen recogiendo ellos
static LONG CALLBACK Caida(EXCEPTION_POINTERS *e) {
  static long cuantas;
  const EXCEPTION_RECORD *r = e->ExceptionRecord;
  if (r->ExceptionCode < 0xC0000000 || r->ExceptionCode == 0xE06D7363 || InterlockedIncrement(&cuantas) > 12) return EXCEPTION_CONTINUE_SEARCH;
  Apunta("EXCEPCIÓN 0x%08lX en %s", r->ExceptionCode, Donde(r->ExceptionAddress).c_str());
  if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
    Apunta("    %s 0x%llX", r->ExceptionInformation[0] ? "escribiendo en" : "leyendo de", (unsigned long long)r->ExceptionInformation[1]);
  Pila();
  return EXCEPTION_CONTINUE_SEARCH;
}
// Sin esto, cualquier llamada del CRT con un argumento malo cierra el programa sin dejar rastro
static void Invalido(const wchar_t *, const wchar_t *, const wchar_t *, unsigned, uintptr_t) {
  static long cuantas;
  if (InterlockedIncrement(&cuantas) > 12) return;
  Apunta("argumento inválido en el CRT");
  Pila();
}

// ---- Cómo acabó la vez pasada

// La consola lo dice en el aviso Activated de la vista, que llega antes de que SDL llame al juego, y SDL no lo pasa. Por
// eso su vista va envuelta en esta, que lo escucha desde el principio. SDL entrega la suya con CoreApplication::Run: se
// cambia esa entrada en la tabla de funciones del sistema por RunMio.
static int g_antes = -1;  // 3 la cerró la consola, 4 el jugador

namespace core = winrt::Windows::ApplicationModel::Core;
struct Vista : winrt::implements<Vista, core::IFrameworkView> {
  core::IFrameworkView de_sdl;
  Vista(const core::IFrameworkView &v) : de_sdl(v) {}
  void Initialize(const core::CoreApplicationView &v) {
    v.Activated([](auto &&, const winrt::Windows::ApplicationModel::Activation::IActivatedEventArgs &a) { g_antes = (int)a.PreviousExecutionState(); });
    de_sdl.Initialize(v);
  }
  void SetWindow(const winrt::Windows::UI::Core::CoreWindow &w) { de_sdl.SetWindow(w); }
  void Load(const winrt::hstring &entrada) { de_sdl.Load(entrada); }
  void Run() { de_sdl.Run(); }
  void Uninitialize() { de_sdl.Uninitialize(); }
};
struct Fuente : winrt::implements<Fuente, core::IFrameworkViewSource> {
  core::IFrameworkViewSource de_sdl;
  Fuente(const core::IFrameworkViewSource &f) : de_sdl(f) {}
  core::IFrameworkView CreateView() { return winrt::make<Vista>(de_sdl.CreateView()); }
};
static HRESULT(STDMETHODCALLTYPE *g_run)(void *, void *);
static HRESULT STDMETHODCALLTYPE RunMio(void *aplicacion, void *fuente) {
  core::IFrameworkViewSource de_sdl{nullptr};
  winrt::copy_from_abi(de_sdl, fuente);
  const auto mia = winrt::make<Fuente>(de_sdl);
  return g_run(aplicacion, winrt::get_abi(mia));
}
static void Escucha() {
  winrt::init_apartment();
  const auto aplicacion = winrt::get_activation_factory<core::CoreApplication, core::ICoreApplication>();
  void **run = *(void ***)winrt::get_abi(aplicacion) + 13;  // su sitio en ICoreApplication (windows.applicationmodel.core.h)
  DWORD como;
  if (!VirtualProtect(run, sizeof(*run), PAGE_READWRITE, &como)) return;
  g_run = (decltype(g_run))*run, *run = (void *)RunMio;
  VirtualProtect(run, sizeof(*run), como, &como);
}

// ---- El sitio donde se estaba

static unsigned g_cuadros;  // los que lleva el juego desde que se abrió
static bool g_prueba;       // con argumentos.txt manda lo que diga él

static void Estado(int orden, int n) {
  ZeldaApuLock();
  SaveLoadSlot(orden, n);
  ZeldaApuUnlock();
}
// Se escribe aparte y se cambia de golpe: si la consola corta a la mitad, queda el de antes
static void GuardaSitio() {
  Estado(kGuardar, 98);
  MoveFileExW((g_datos + L"saves\\save98.sav").c_str(), (g_datos + L"saves\\save99.sav").c_str(), MOVEFILE_REPLACE_EXISTING);
}
extern "C" void Uwp_Cuadro(void) {
  static bool mirado;
  g_cuadros++;
  if (!mirado && (g_antes >= 0 || g_cuadros > 120)) {  // la consola tarda un poco en decirlo
    mirado = true;
    const bool vuelve = g_antes == 3 && !g_prueba && GetFileAttributesW((g_datos + L"saves\\save99.sav").c_str()) != INVALID_FILE_ATTRIBUTES;
    Apunta("la vez pasada acabó en %d (cuadro %u)%s", g_antes, g_cuadros, vuelve ? ": sigue donde estaba" : "");
    if (vuelve) Estado(kCargar, 99);
  }
  if (g_cuadros % 600 == 0) GuardaSitio();
}
// SDL llama aquí desde el propio bucle del juego, entre dos cuadros
static int Avisos(void *, SDL_Event *e) {
  const bool sale = e->type == SDL_APP_WILLENTERBACKGROUND || (e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_FOCUS_LOST);
  if (sale && g_cuadros > 120) {
    GuardaSitio();
    Apunta("sale en el cuadro %u: sitio guardado", g_cuadros);
  }
  return 1;
}

// ---- Lo que el juego llama en lugar de lo de SDL (uwp.h)

// SDL se queda con el tamaño que se le pide aunque la consola no le haga caso, y el juego dibujaría en una esquina
extern "C" SDL_Window *Uwp_Ventana(const char *titulo, int x, int y, int ancho, int alto, Uint32 opciones) {
  try {
    const auto zona = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread().Bounds();
    const double escala = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
    ancho = (int)(zona.Width * escala + 0.5), alto = (int)(zona.Height * escala + 0.5);
    Apunta("pantalla: %.0f×%.0f a escala %.2f", zona.Width, zona.Height, escala);
  } catch (const winrt::hresult_error &e) {
    Apunta("no se sabe el tamaño de la pantalla: 0x%08X", (unsigned)e.code());
  }
  SDL_AddEventWatch(Avisos, nullptr);
  return SDL_CreateWindow(titulo, x, y, ancho, alto, opciones);
}

// Si la gráfica se cuelga, el juego se queda en la última imagen sin decir nada: que al menos quede escrito
static void MiraGrafica() {
  static ID3D12Device *d;  // el mismo que usa Mesa: hay uno por gráfica y programa
  static bool dicho;
  if (!d) D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&d));
  if (dicho || !d) return;
  const HRESULT r = d->GetDeviceRemovedReason();
  if (FAILED(r)) dicho = true, Apunta("la gráfica se ha perdido: 0x%08X en el cuadro %u", (unsigned)r, g_cuadros);
}

extern "C" void Uwp_Presenta(SDL_Window *ventana) {
  static unsigned presentadas, imagenes, largas, renglones;
  static LARGE_INTEGER frecuencia, antes, desde;
  static double peor;
  LARGE_INTEGER ahora;
  QueryPerformanceCounter(&ahora);
  if (++presentadas <= 32) {
    if (presentadas == 1) {
      QueryPerformanceFrequency(&frecuencia);
      const auto lee = (const char *(APIENTRY *)(unsigned))SDL_GL_GetProcAddress("glGetString");
      int ancho = 0, alto = 0;
      SDL_GL_GetDrawableSize(ventana, &ancho, &alto);
      if (lee) Apunta("OpenGL %s · %s · %d×%d", lee(0x1F02), lee(0x1F01), ancho, alto);
      Recetas_Enciende(5);
    }
    antes = desde = ahora;
    return;
  }
  SDL_GL_SwapWindow(ventana);
  MiraGrafica();
  const double ms = (ahora.QuadPart - antes.QuadPart) * 1000.0 / frecuencia.QuadPart, total = (ahora.QuadPart - desde.QuadPart) * 1000.0 / frecuencia.QuadPart;
  antes = ahora;
  imagenes++, largas += ms > 25, peor = ms > peor ? ms : peor;
  if (total < 10000) return;
  if (++renglones <= 3000)
    Ritmo("%5.1f imágenes por segundo, la más larga %.0f ms, %u de más de 25 ms", imagenes * 1000 / total, peor, largas);
  desde = ahora, imagenes = largas = 0, peor = 0;
}

// Sleep va a saltos de hasta 15 ms si nadie pide otra cosa, y una aplicación de la Store no puede pedirla
extern "C" void Uwp_Espera(Uint32 ms) {
  static thread_local HANDLE reloj = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  LARGE_INTEGER cuando;
  cuando.QuadPart = -10000LL * ms;
  if (reloj && SetWaitableTimer(reloj, &cuando, 0, nullptr, nullptr, FALSE)) WaitForSingleObjectEx(reloj, INFINITE, FALSE);
  else SDL_Delay(ms);
}

// ---- El arranque

static void Prepara() {
  g_datos = std::wstring(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path()) + L"\\";
  g_paquete = std::wstring(winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path()) + L"\\";
  MoveFileExW((g_datos + L"arranque.txt").c_str(), (g_datos + L"arranque-anterior.txt").c_str(), MOVEFILE_REPLACE_EXISTING);
  MoveFileExW((g_datos + L"ritmo.txt").c_str(), (g_datos + L"ritmo-anterior.txt").c_str(), MOVEFILE_REPLACE_EXISTING);
  const auto v = winrt::Windows::ApplicationModel::Package::Current().Id().Version();
  const winrt::Windows::Security::ExchangeActiveSyncProvisioning::EasClientDeviceInformation consola;
  Apunta("versión %u.%u.%u.%u en %s · %s", v.Major, v.Minor, v.Build, v.Revision, winrt::to_string(consola.SystemProductName()).c_str(), winrt::to_string(consola.SystemSku()).c_str());
  SetCurrentDirectoryW(g_datos.c_str());
  AddVectoredExceptionHandler(1, Caida);
  _set_invalid_parameter_handler(Invalido);
  // Con _wfreopen y no freopen_s, que no deja a nadie más leer el archivo mientras el juego está abierto
  if (_wfreopen((g_datos + L"salida.txt").c_str(), L"w", stdout)) setvbuf(stdout, nullptr, _IONBF, 0);
  if (_wfreopen((g_datos + L"errores.txt").c_str(), L"w", stderr)) setvbuf(stderr, nullptr, _IONBF, 0);
  Copia(g_paquete + L"datos\\fijos\\", g_datos, false);
  Copia(g_paquete + L"datos\\iniciales\\", g_datos, true);
  for (std::string &l : Lineas(L"mesa-env.txt")) {
    const size_t igual = l.find('=');
    if (igual == std::string::npos) continue;
    _putenv_s(l.substr(0, igual).c_str(), l.c_str() + igual + 1);
    Apunta("entorno: %s", l.c_str());
  }
  Recetas_Abre(g_paquete + L"datos\\recetas.bin", g_datos + L"recetas.bin");
}

static int Arranca(int, char **) {
  Prepara();
  try {
    auto ventana = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread();
    ventana.Activate();  // sin esto la consola lo da por colgado
    ventana.PointerCursor(nullptr);
    using namespace winrt::Windows::UI::ViewManagement;
    ApplicationView::GetForCurrentView().SetDesiredBoundsMode(ApplicationViewBoundsMode::UseCoreWindow);
  } catch (const winrt::hresult_error &e) {
    Apunta("la ventana: 0x%08X", (unsigned)e.code());
  }
  SDL_SetHint(SDL_HINT_WINRT_HANDLE_BACK_BUTTON, "1");  // si no, el botón B puede sacar del juego

  std::vector<std::string> opciones = Lineas(L"argumentos.txt");
  opciones.insert(opciones.begin(), "juego");
  std::vector<char *> argv;
  for (std::string &o : opciones) argv.push_back(o.data());
  argv.push_back(nullptr);
  g_prueba = opciones.size() > 1;
  for (size_t i = 1; i < opciones.size(); i++) Apunta("opción: %s", opciones[i].c_str());
  try {
    const int r = Juego_Main((int)opciones.size(), argv.data());
    Apunta("el juego terminó con %d", r);
    return r;
  } catch (const std::exception &e) {
    Apunta("excepción sin recoger: %s", e.what());
  } catch (const winrt::hresult_error &e) {
    Apunta("excepción sin recoger: 0x%08X", (unsigned)e.code());
  }
  return 1;
}

int CALLBACK WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
  Escucha();
  return SDL_WinRTRunApp(Arranca, nullptr);
}
