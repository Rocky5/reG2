/* Clean <assert.h> wrapper for OXDK so re-including <assert.h> never erases __cdecl. */
#undef assert
#ifdef NDEBUG
#define assert(expr) ((void)0)
#else
#ifdef __cplusplus
extern "C" {
#endif
void __cdecl _assert(void*, void*, unsigned);
#ifdef __cplusplus
}
#endif
#define assert(expr) ((void)((expr) || (_assert((void*)#expr, (void*)__FILE__, __LINE__), 0)))
#endif
