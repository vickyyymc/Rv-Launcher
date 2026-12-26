#ifndef RV_ENGINE_H
#define RV_ENGINE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
  #if defined(RV_ENGINE_BUILD)
    #define RV_ENGINE_API __declspec(dllexport)
  #else
    #define RV_ENGINE_API __declspec(dllimport)
  #endif
#else
  #define RV_ENGINE_API
#endif

RV_ENGINE_API uint32_t rv_engine_abi_version(void);
RV_ENGINE_API const char *rv_engine_status(void);
RV_ENGINE_API uint32_t rv_engine_is_64_bit(void);

#ifdef __cplusplus
}
#endif

#endif
