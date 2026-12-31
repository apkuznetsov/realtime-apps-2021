#include <dlfcn.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int (*so_func_t)(int);

static so_func_t so_func = NULL;
static void *so_handle = NULL;

bool init_library(const char *so_name, const char *f_name) {
    so_handle = dlopen(so_name, RTLD_LAZY);
    if (NULL == so_handle) {
        fprintf(stderr, "dlopen: %s\n", dlerror());
        return false;
    }

    so_func = (so_func_t) dlsym(so_handle, f_name);
    if (NULL == (void *) so_func) {
        fprintf(stderr, "dlsym: %s\n", dlerror());
        dlclose(so_handle);
        so_handle = NULL;
        return false;
    }

    return true;
}

int main(int argc, const char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: %s <lib.so> <function> <arg> [extra...]\n",
                argv[0]);
        return 1;
    }

    const char *so_name = argv[1];
    const char *f_name = argv[2];
    const int f_arg = atoi(argv[3]);
    int ret_val = 0;

    if (!init_library(so_name, f_name)) {
        fprintf(stderr, "init_library failed\n");
        return 1;
    }

    ret_val = so_func(f_arg);
    dlclose(so_handle);

    printf("%d\n", ret_val);
    return 0;
}
