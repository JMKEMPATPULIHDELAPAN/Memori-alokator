// alokator.h
#ifndef ALOKATOR_H
#define ALOKATOR_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>

#define MAKS (1024 * 1024)
extern char *buffer;

//BLOK MEMORI
//struktur blok memori
typedef struct BlokMemori{
    size_t ukuran;
    bool digunakan;

    //mengarahkan blok fisik sebelumnya atau berikutnya
    struct BlokMemori *fisik_sebelumnya;
    struct BlokMemori *fisik_berikutnya;

    //Mengarahkan blok bebas yang sudah tertandai
    struct BlokMemori *bebas_sebelumnya;
    struct BlokMemori *bebas_berikutnya;

    struct BlokMemori *lanjut;
    char payload[];
} BlokMemori;
//Perlindungan Di awal
typedef struct{
    uint64_t nomor_unik;
    char payload;
} Perlindungan;
//Perlindungan tingkat batasan
typedef struct{
    size_t ukuran;
} footer;

//Ini adalah TAIL HEAP
//LAST POINTER UNTUK TAIL HEAP
typedef struct {
    BlokMemori *terakhir;
    BlokMemori *bebas_terakhir;
} Terakhir;


//eksternalisasi memori
extern BlokMemori *mem;
extern Terakhir ter;
extern BlokMemori *awal;

//fungsi
size_t selaras(size_t ukuran, size_t jarak_byte);
void inisiasi(void);
void *alokasi(size_t ukuran);
void bebaskan(void *ptr);   // <-- TAMBAH: dideklarasikan di .h
void kosongkanSemuaMemori(void);

#endif // ALOKATOR_H
