#ifndef COMMON_COMPARTIDO_HPP
#define COMMON_COMPARTIDO_HPP

#include <stddef.h>
#include <stdint.h>
#include <type_traits>
#include <utility>

#include "FreeRTOS.h"
#include "task.h"

// ---- Compartido<T>: un valor que se puede leer y escribir desde varias tareas ----
// Solo para tareas, NO para interrupciones (usa taskENTER_CRITICAL, no la version FromISR).
// T tiene que ser pequeno y copiable a bytes (int, float, struct de pocos campos...).
template <typename T>
class Compartido
    {
    static_assert(std::is_trivially_copyable<T>::value, "Compartido<T>: T debe ser trivialmente copiable");

public:
    explicit Compartido(T inicial = T()) : valor_(inicial)
        {
        }

    T leer() const
        {
        taskENTER_CRITICAL();
        T copia = valor_;
        taskEXIT_CRITICAL();
        return copia;
        }

    void escribir(T nuevo)
        {
        taskENTER_CRITICAL();
        valor_ = nuevo;
        taskEXIT_CRITICAL();
        }

private:
    T valor_;
    };

// ---- ejecucionFunciones: una llamada ya preparada (funcion + de donde saca los parametros + donde deja el resultado) ----
// Es una estructura plana de punteros, se puede copiar y guardar en listas sin memoria dinamica.
constexpr uint8_t MAX_ARGUMENTOS_EJECUCION = 3;

struct ejecucionFunciones
    {
    void (*ejecutar_)(const ejecucionFunciones &);               // trampolin que sabe los tipos reales
    void (*funcion)();                             // la funcion del usuario, sin tipo
    void *retorno;                                 // Compartido<R>*, o nullptr si la funcion es void
    void *argumentos[MAX_ARGUMENTOS_EJECUCION];         // Compartido<A>* de cada parametro

    void ejecutar() const
        {
        ejecutar_(*this);
        }
    };

namespace detalle
    {
    // Funcion con retorno: lee cada argumento, llama, y guarda el resultado
    template <typename R, typename... A, size_t... I>
    void ejecutarConRetorno(const ejecucionFunciones &ejecucion, std::index_sequence<I...>)
        {
        auto fn = reinterpret_cast<R (*)(A...)>(ejecucion.funcion);
        auto *ret = static_cast<Compartido<R> *>(ejecucion.retorno);
        ret->escribir(fn(static_cast<Compartido<A> *>(ejecucion.argumentos[I])->leer()...));
        }

    template <typename R, typename... A>
    void trampolinConRetorno(const ejecucionFunciones &ejecucion)
        {
        ejecutarConRetorno<R, A...>(ejecucion, std::index_sequence_for<A...>());
        }

    // Funcion void: igual pero sin guardar nada
    template <typename... A, size_t... I>
    void ejecutarSinRetorno(const ejecucionFunciones &ejecucion, std::index_sequence<I...>)
        {
        auto fn = reinterpret_cast<void (*)(A...)>(ejecucion.funcion);
        fn(static_cast<Compartido<A> *>(ejecucion.argumentos[I])->leer()...);
        }

    template <typename... A>
    void trampolinSinRetorno(const ejecucionFunciones &ejecucion)
        {
        ejecutarSinRetorno<A...>(ejecucion, std::index_sequence_for<A...>());
        }

    // Rellena los huecos de argumentos con los punteros que nos pasan
    // Caso final: no quedan parametros por guardar
    inline void guardarArgumentos(ejecucionFunciones &, uint8_t) {}

    template <typename C, typename... Resto>
    void guardarArgumentos(ejecucionFunciones &ejecucion, uint8_t indice, C &primero, Resto &... resto)
        {
        ejecucion.argumentos[indice] = &primero;
        guardarArgumentos(ejecucion, static_cast<uint8_t>(indice + 1), resto...);
        }
    }

// crearEjecucionFunciones(funcion, resultado, param1, param2...)  -> la funcion devuelve algo, va a "resultado"
// Los tipos se comprueban al compilar: si el Compartido no es del tipo del parametro, no compila.
template <typename R, typename... A>
ejecucionFunciones crearEjecucionFunciones(R (*fn)(A...), Compartido<R> &resultado, Compartido<A> &... parametros)
    {
    static_assert(sizeof...(A) <= MAX_ARGUMENTOS_EJECUCION, "demasiados parametros para una ejecucionFunciones");
    ejecucionFunciones ejecucion = {};
    ejecucion.ejecutar_ = &detalle::trampolinConRetorno<R, A...>;
    ejecucion.funcion = reinterpret_cast<void (*)()>(fn);
    ejecucion.retorno = &resultado;
    detalle::guardarArgumentos(ejecucion, 0, parametros...);
    return ejecucion;
    }

// crearEjecucionFunciones(funcion, param1, param2...)  -> la funcion es void, no hay resultado
template <typename... A>
ejecucionFunciones crearEjecucionFunciones(void (*fn)(A...), Compartido<A> &... parametros)
    {
    static_assert(sizeof...(A) <= MAX_ARGUMENTOS_EJECUCION, "demasiados parametros para una ejecucionFunciones");
    ejecucionFunciones ejecucion = {};
    ejecucion.ejecutar_ = &detalle::trampolinSinRetorno<A...>;
    ejecucion.funcion = reinterpret_cast<void (*)()>(fn);
    ejecucion.retorno = nullptr;
    detalle::guardarArgumentos(ejecucion, 0, parametros...);
    return ejecucion;
    }

#endif /* COMMON_COMPARTIDO_HPP */
