#include "fcaseopen.h"

#include <unistd.h> // fix "implicit declaration of function chdir"

#if !defined(_WIN32)
#include <stdlib.h>
#include <string.h>

#include <dirent.h>
#include <errno.h>


#ifdef __HAIKU__
// this function seems to not exist under haiku??
char *strsep(char **stringp, const char *delim)
{
	char *begin, *end;
	begin = *stringp;
	if (begin == NULL) return NULL;

	if (delim[0] == '\0' || begin[0] == '\0')
	{
		*stringp = NULL;
		return begin;
	}

	end = strpbrk(begin, delim);
	if (end)
	{
		*end = '\0';
		*stringp = end + 1;
	}
	else
	{
		*stringp = NULL;
	}
	return begin;
}
#endif


// r must have strlen(path) + 3 bytes
/* R36S: cache de listados de directorio. Sin esto cada fopen fallido (el juego prueba
   .tga/.jpg/.png/.gif y variantes de alfa por cada imagen) hacia readdir() de todo el
   directorio (reanim/ tiene ~2000 archivos): ~10 ms por imagen. */
#include <pthread.h>

typedef struct DirCacheEntry
{
    char *path;
    char **names;
    int count;
    struct DirCacheEntry *next;
} DirCacheEntry;

static DirCacheEntry *gDirCache = NULL;
static pthread_mutex_t gDirCacheLock = PTHREAD_MUTEX_INITIALIZER;

/* Devuelve el listado (cacheado) de un directorio, o NULL si no existe. Llamar con el lock tomado. */
static DirCacheEntry *dircache_get(const char *path)
{
    DirCacheEntry *e;
    for (e = gDirCache; e; e = e->next)
        if (strcmp(e->path, path) == 0)
            return e;

    DIR *d = opendir(path);
    if (!d)
        return NULL;

    e = (DirCacheEntry *)calloc(1, sizeof(DirCacheEntry));
    e->path = strdup(path);
    int cap = 64;
    e->names = (char **)malloc(cap * sizeof(char *));
    struct dirent *de;
    while ((de = readdir(d)) != NULL)
    {
        if (e->count == cap)
        {
            cap *= 2;
            e->names = (char **)realloc(e->names, cap * sizeof(char *));
        }
        e->names[e->count++] = strdup(de->d_name);
    }
    closedir(d);
    e->next = gDirCache;
    gDirCache = e;
    return e;
}

static int casepath(char const *path, char *r)
{
    size_t l = strlen(path);
    char *p = alloca(l + 1);
    strcpy(p, path);
    size_t rl = 0;

    if (p[0] == '/')
    {
        r[0] = 0;
        p = p + 1;
    }
    else
    {
        r[0] = '.';
        r[1] = 0;
        rl = 1;
    }

    pthread_mutex_lock(&gDirCacheLock);
    DirCacheEntry *d = dircache_get(rl ? "." : "/");
    int last = 0;
    char *c = strsep(&p, "/");
    while (c)
    {
        if (!d || last)
        {
            pthread_mutex_unlock(&gDirCacheLock);
            return 0;
        }

        r[rl] = '/';
        rl += 1;
        r[rl] = 0;

        int i, found = 0;
        for (i = 0; i < d->count; i++)
        {
            if (strcasecmp(c, d->names[i]) == 0)
            {
                strcpy(r + rl, d->names[i]);
                rl += strlen(d->names[i]);
                found = 1;
                break;
            }
        }

        if (found)
            d = dircache_get(r);
        else
        {
            strcpy(r + rl, c);
            rl += strlen(c);
            last = 1;
        }

        c = strsep(&p, "/");
    }
    pthread_mutex_unlock(&gDirCacheLock);
    return 1;
}
#endif

FILE *fcaseopen(char const *path, char const *mode)
{
    FILE *f = fopen(path, mode);
#if !defined(_WIN32)
    if (!f)
    {
        char *r = alloca(strlen(path) + 3);
        if (casepath(path, r))
        {
            f = fopen(r, mode);
        }
    }
#endif
    return f;
}

void casechdir(char const *path)
{
#if !defined(_WIN32)
    char *r = alloca(strlen(path) + 3);
    if (casepath(path, r))
    {
        chdir(r);
    }
    else
    {
        errno = ENOENT;
    }
#else
    chdir(path);
#endif
}
