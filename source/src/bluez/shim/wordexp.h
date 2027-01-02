typedef struct { int we_wordc; char **we_wordv; } wordexp_t;
#define WRDE_NOCMD 0
#define wordexp(a, b, c) 1
#define wordfree(x) ((void)0)
