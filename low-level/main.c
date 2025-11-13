#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#ifdef _WIN32 //se sono su windows,importa queste specifiche librere
#include <direct.h>
#include <windows.h>
#else
#include <unistd.h>
#include <dirent.h>
#endif

static int make_dir(const char *path) {
#ifdef _WIN32
    return _mkdir(path); 
    //se sono su windows,usa _mkdir:funzione di librerie di windows
#else
    return mkdir(path, 0755);
#endif
}

static int remove_dir(const char *path) {
#ifdef _WIN32
    return _rmdir(path);//stesso indentico discorso di make_dir
#else
    return rmdir(path);
#endif
}

static void list_dir(const char *path) {
#ifdef _WIN32
    char pattern[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    snprintf(pattern, sizeof(pattern), "%s\\*", path);//path scritto cosi è un indirizzo
    //assegna a pattern il valore della stringa puntata path con l'aggiunta di \*
    h = FindFirstFileA(pattern, &fd); 
    //mettiamo dentro l'oggetto fd le info sul file
    if (h == INVALID_HANDLE_VALUE) {
        printf("Cannot list directory '%s'\n", path);
        return;
    }
    do {
        printf("%s\n", fd.cFileName);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(path);
    if (!d) { perror("opendir"); return; }
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        printf("%s\n", ent->d_name);
    }
    closedir(d);
#endif
}

static int write_file(const char *filepath, const char *content) {
    FILE *f = fopen(filepath, "w");
    if (!f) return -1;
    if (fputs(content, f) == EOF) { fclose(f); return -1; }
    fclose(f);
    return 0;
}

static int read_file(const char *filepath) {
    FILE *f = fopen(filepath, "r");
    char buf[256];
    if (!f) return -1;
    printf("Contents of %s:\n", filepath);
    while (fgets(buf, sizeof(buf), f)) {
        fputs(buf, stdout);
    }
    fclose(f);
    return 0;
}
// helper per leggere una chiave da file
static int read_key_file(const char *filepath, char *key, size_t keysize) {
    FILE *f = fopen(filepath, "r");
    if (!f) return -1;
    
    // Legge la prima riga del file
    if (fgets(key, keysize, f) == NULL) {
        fclose(f);
        return -1;
    }
    
    // Rimuove il carattere newline se presente
    size_t len = strlen(key);
    if (len > 0 && key[len-1] == '\n') {
        key[len-1] = '\0';
    }
    
    fclose(f);
    return 0;
}

// helper per riconoscere percorsi assoluti (semplice)
static int is_absolute_path(const char *s) {
    if (!s || !s[0]) return 0;
#ifdef _WIN32
    // C:\... or \abs\path
    if ((s[0] && s[1] == ':' && (s[2] == '\\' || s[2] == '/')) ||
        s[0] == '\\' || s[0] == '/') return 1;
#else
    if (s[0] == '/') return 1;
#endif
    return 0;
}

/* build_path_snprintf: se rel è assoluto copia rel; altrimenti scrive local + sep + rel in out.
   Restituisce 0 OK, -1 buffer troppo piccolo. */
static int build_path_snprintf(const char *local, const char *rel, char *out, size_t outlen, char sep) {
    if (!rel || !out || outlen == 0) return -1;
    if (is_absolute_path(rel)) {
        int n = snprintf(out, outlen, "%s", rel);
        return (n < 0 || (size_t)n >= outlen) ? -1 : 0;
    }
    if (!local || !local[0] || (local[0] == '.' && local[1] == '\0')) {
        int n = snprintf(out, outlen, "%s", rel);
        return (n < 0 || (size_t)n >= outlen) ? -1 : 0;
    }
    size_t llen = strlen(local);
    const char *r = rel;
    if (r[0] == '/' || r[0] == '\\') r++; /* rimuovi leading sep da rel */
    int need_sep = 1;
    if (llen > 0 && (local[llen-1] == '/' || local[llen-1] == '\\')) need_sep = 0;
    if (need_sep)
        return (snprintf(out, outlen, "%s%c%s", local, sep, r) >= (int)outlen) ? -1 : 0;
    else
        return (snprintf(out, outlen, "%s%s", local, r) >= (int)outlen) ? -1 : 0;
}

int main(void)
{
    // rendi local_dir modificabile
    char local_dir[512];
    strcpy(local_dir, "."); 
    char path[512]; // buffer per directory da attaccare a path
    char file[512]; // buffer per file da attaccare a path
    char newfile[512]; // buffer per nuovo nome file/dir
#ifdef _WIN32
    const char sep = '\\';
#else
    const char sep = '/';
#endif

    int option = 1;
    char dir[512];     // unico buffer riutilizzato per input (file o directory)
    //char dir = local_dir + path o file ---> percorso completo
    char other[512];    // buffer temporaneo per rename / nuovo nome

    char geminai_key[128]; // buffer per la chiave geminai

        //ci ha gia pensato build_path_snprintf a mettere insieme i pezzi del path in file
        //indiscriminatamente se l'if è vero o falso
        if (build_path_snprintf(local_dir, "geminai_key.txt", file, sizeof(file), sep) != 0) {
            fprintf(stderr, "Path too long\n");
        } else if (read_key_file(file, geminai_key, sizeof(geminai_key)) != 0) {
            fprintf(stderr, "Failed to read geminai key file\n");
        } else {
            printf("Geminai key loaded successfully\n");
        }

        


    while (option != 0)
    {
        printf("Current local directory: low-level\\ %s\n\n", local_dir);
        printf("\nMenu:\n");
        printf("1. directory section\n");
        printf("2. file section\n");
        printf("\n0. Exit\n");
        if (scanf("%d", &option) != 1) {        // protezione input
            fprintf(stderr, "Invalid input\n");
            return 1;
        }
        if(option == 0) return 0;

        if(option == 1)
        {
            int dopt = 1;
            while (dopt != 0)
            {
                printf("\nDirectory menu:\n");
                printf("1: create directory\n");
                printf("2: remove directory\n");
                printf("3: list directory\n");
                printf("4: rename directory\n");
                printf("5: set new local directory\n");
                printf("0: go back to main menu\n");
                if (scanf("%d", &dopt) != 1) { fprintf(stderr, "Invalid input\n"); return 1; }

                switch (dopt)
                {
                case 1:
                    printf("Insert the directory name (relative or absolute):\n");
                    scanf("%511s", path);
                    if (build_path_snprintf(local_dir, path, dir, sizeof(dir), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else if (make_dir(dir) != 0) {
                        perror("make_dir");
                    } else {
                        printf("Directory created: %s\n", dir);
                    }
                    break;
                case 2:
                    printf("Insert the directory name (relative or absolute) to remove:\n");
                    scanf("%511s", path);
                    if (build_path_snprintf(local_dir, path, dir, sizeof(dir), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else if (remove_dir(dir) != 0) {
                        perror("remove_dir");
                    } else {
                        printf("Directory removed successfully: %s\n", dir);
                    }
                    break;
                case 3:
                    printf("Insert the directory name (relative or absolute) to list:\n");
                    scanf("%511s", path);
                    if (build_path_snprintf(local_dir, path, dir, sizeof(dir), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else {
                        printf("Listing directory '%s':\n", dir);
                        list_dir(dir);
                    }
                    break;
                case 4:
                    printf("Insert the directory name (relative or absolute) to rename:\n");
                    scanf("%511s", path);
                    printf("Insert the new directory name (relative or absolute):\n");
                    scanf("%511s", other);
                    if (build_path_snprintf(local_dir, path, dir, sizeof(dir), sep) != 0 ||
                        build_path_snprintf(local_dir, other, newfile, sizeof(newfile), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else if (rename(dir, newfile) != 0) {
                        perror("rename");
                    } else {
                        printf("Directory renamed successfully: %s -> %s\n", dir, newfile);
                    }
                    break;
                case 5:
                    printf("Insert new local directory (absolute or relative):\n");
                    scanf("%511s", path);
                    if (strlen(path) >= sizeof(local_dir)) {
                        fprintf(stderr, "Local path too long\n");
                    } else {
                        strcpy(local_dir, path);
                        printf("New local directory: %s\n", local_dir);
                    }
                    break;
                case 0:
                    break;
                default:
                    printf("%d is not a valid number\n", dopt);
                    break;
                }
            }
        }
        else if(option == 2)
        {
            int fopt = 1;
            while (fopt != 0)
            {
                printf("\nFile menu:\n");
                printf("1: create file (writes sample content)\n");
                printf("2: remove file\n");
                printf("3: rename file\n");
                printf("4: read file\n");
                printf("5: write file (overwrite)\n");
                printf("0: go back to main menu\n");
                if (scanf("%d", &fopt) != 1) { fprintf(stderr, "Invalid input\n"); return 1; }

                switch (fopt)
                {
                case 1:
                    printf("Insert the file name (relative or absolute) to create:\n");
                    scanf("%511s", path);
                    if (build_path_snprintf(local_dir, path, file, sizeof(file), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else if (write_file(file, "Hello from C\n") != 0) {
                        perror("write_file");
                    } else {
                        printf("File created: %s\n", file);
                    }
                    break;
                case 2:
                    printf("Insert the file name (relative or absolute) to remove:\n");
                    scanf("%511s", path);
                    if (build_path_snprintf(local_dir, path, file, sizeof(file), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else if (remove(file) != 0) {
                        perror("remove");
                    } else {
                        printf("File removed: %s\n", file);
                    }
                    break;
                case 3:
                    printf("Insert the file name (relative or absolute) to rename:\n");
                    scanf("%511s", path);
                    printf("Insert the new file name (relative or absolute):\n");
                    scanf("%511s", other);
                    if (build_path_snprintf(local_dir, path, file, sizeof(file), sep) != 0 ||
                        build_path_snprintf(local_dir, other, newfile, sizeof(newfile), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else if (rename(file, newfile) != 0) {
                        perror("rename");
                    } else {
                        printf("File renamed: %s -> %s\n", file, newfile);
                    }
                    break;
                case 4:
                    printf("Insert the file name (relative or absolute) to read:\n");
                    scanf("%511s", path);
                    if (build_path_snprintf(local_dir, path, file, sizeof(file), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else if (read_file(file) != 0) {
                        perror("read_file");
                    }
                    break;
                case 5:
                    printf("Insert the file name (relative or absolute) to write (overwrite):\n");
                    scanf("%511s", path);
                    if (build_path_snprintf(local_dir, path, file, sizeof(file), sep) != 0) {
                        fprintf(stderr, "Path too long\n");
                    } else {
                        printf("Insert content to write (no spaces, one word):\n");
                        scanf("%511s", other);
                        if (write_file(file, other) != 0) {
                            perror("write_file");
                        } else {
                            printf("Wrote to file: %s\n", file);
                        }
                    }
                    break;
                case 0:
                    break;
                default:
                    printf("%d is not a valid number\n", fopt);
                    break;
                }
            }
        }
        else {
            printf("%d is not a valid number\n", option);
        }
    }

    return 0;
}