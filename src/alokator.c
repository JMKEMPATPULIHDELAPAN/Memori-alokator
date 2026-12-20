#include "lengkapi/alokator.h"
#include <stdint.h>
#include <stdbool.h>

char        *buffer     = NULL;
BlokMemori  *mem        = NULL;
Terakhir    ter         = {0};
BlokMemori  *awal       = NULL;

//Inisiasi
void inisiasi(){
    //Inisiasi Buffer
    buffer = (char*)malloc(MAKS);

    //Isi blok kosong
    mem                     = (BlokMemori*)buffer;
    mem->digunakan          = false;
    mem->ukuran             = 0;
    mem->fisik_berikutnya   = NULL;
    mem->fisik_sebelumnya   = NULL;
    mem->bebas_berikutnya   = NULL;
    mem->bebas_sebelumnya   = NULL;

    //masukkan last pointer
    ter.terakhir            = mem;
    ter.bebas_terakhir      = NULL;

    //Masukkan awal
    awal = mem;
}

//ALLIGNMENT
size_t selaras(size_t ukuran, size_t jarak_byte){
    return (((ukuran) + (jarak_byte - 1)) & ~(jarak_byte - 1));
}

void* kosongkanKarakter(BlokMemori* target){
    size_t panjang = target->ukuran;

    unsigned char* karakter = (unsigned char*)target->payload;
    for(int i = 0; i < panjang; i++){
        karakter[i] = 0;
    }

    return karakter;
}

void tambahkanBebas(BlokMemori* trgt){
    //deteksi jika terbebas_terakhir mempunyai rwayat blok dibebaskan sebeumnya
    if(ter.bebas_terakhir !=  NULL){
        //jika bebas_terakhir memang punya riwayat pembebassan blok sebelumnya
        ter.bebas_terakhir->bebas_berikutnya    = trgt;
        trgt->bebas_sebelumnya                  = ter.bebas_terakhir;
    }

    //Tetapkan blok blok bebas terakhir dengan target
    ter.bebas_terakhir = trgt;
}

void hapusTarget(BlokMemori* trgt){
    //[belakang]--[<--TARGET-->]--[depan]
    BlokMemori* belakang    = trgt->bebas_sebelumnya;
    BlokMemori* depan       = trgt->bebas_berikutnya;

    //Periksa jika pointer target memiliki blok bebas disekitarnya
    if(depan != NULL && belakang != NULL){
        //Jika blok depan tersedia dan dan blok belakang juga ada, MAKA?
        //Blok target tersebut berada diposisi tengah
        depan->bebas_sebelumnya     = belakang; //atur depan->bebas_sebelumnya SEBAGAI belakang
        belakang->bebas_berikutnya  = depan;    //atur belakang->bebas_berikutnya SEBAGAI depan

        //return UNTUK menghentikan proses fungsi ini 
        return;
    } else if(belakang != NULL){
        //Jika pointer target memiliki blok belakang, maka?
        //pointer target disebut sebagai pointer bebas tail/ujung
        
        //atur belakang->bebas_berikutnya sebagai NULL
        belakang->bebas_berikutnya = NULL;

        //atur ter.bebas_terakhir sebagai belakang
        if(trgt == ter.bebas_terakhir) ter.bebas_terakhir = belakang;

        //return UNTUK menghentikan proses fungsi ini 
        return;
    } else if(depan != NULL){
        //Jika pointer target memiliki blok depan, maka?
        //pointer target disebut sebagai pointer bebas PERTAMA

        //atur depan->bebas_sebelumnya sebagai NULL
        depan->bebas_sebelumnya = NULL;

        //atur ter.bebas_terakhir sebagai belakang
        if(trgt == ter.bebas_terakhir) ter.bebas_terakhir = depan;

        //return UNTUK menghentikan proses fungsi ini 
        return;
    } else {
        //Jika tidak ada solusi? maka Pointer target adalah sendirian

        //atur ter.bebas_terakhir sebagai NULL
        if(trgt == ter.bebas_terakhir) ter.bebas_terakhir = NULL;
    }
}

//Alokasikan
void* alokasi(size_t ukuran){
    //sejajarkan ukuran
    ukuran = selaras(ukuran, 8);

    //deteksi jika Ukuran kosong
    if(ukuran == 0) return NULL;

    //Jika ditemukan blok Terakhir dengan ukuran == 0 dan digunalkan == false
    //dan juga secara fisik bisa ditambah
    if((ter.terakhir->ukuran == 0 && ter.terakhir->digunakan == false) && ((char*)ter.terakhir + sizeof(BlokMemori) + ukuran <= (char*)awal + MAKS)){
        //Tahap pertama - ISI heap terakhir
        BlokMemori* isi = ter.terakhir;
        
        //tandai blok tersebut itu DIGUNAKAN
        isi->digunakan  = true;
        
        //Tahap kedua adalah split. Untuk pertamanya  adalah buat pointer baru
        BlokMemori* baru = NULL;

        //Jika blok fisik bisa displit dengan cara:
        //1. pointer terakhir ditambah dengan sizeof memori yang dikalikan dua,
        //2. ditambah dengan ukuran payload, dan dijumlahkan lagi oleh 8byte 
        if((char*)isi + (sizeof(BlokMemori) * 2) + ukuran +  selaras(1, 8) <= (char*)awal + MAKS){
            isi->ukuran     = ukuran;

            //buatkan blok kosong
            baru                    = (BlokMemori*)((char*)isi + sizeof(BlokMemori) + ukuran);
            baru->ukuran            = 0;
            baru->digunakan         = false;
            baru->fisik_berikutnya  = NULL; //FISIK BERIKUTNYA
            baru->bebas_berikutnya  = NULL; // BEBAS BERIKUTNYA
            baru->bebas_sebelumnya  = NULL; //BEBAS SEBELUMNYA
            baru->fisik_sebelumnya  = isi;

            //Kaitkan blok kosong ke isi->fisik_berikutnya
            isi->fisik_berikutnya = baru;
        } else {
            //jika tidak ada blok fisik yang muat
            
            //Masukkan Ukuran
            isi->ukuran     = ukuran;
            
            //tetapkan pointer baru sebagai NULL
            baru = isi;
            isi->fisik_berikutnya = NULL;
        }

        ter.terakhir = baru;

        return isi->payload;
    }

    //Jika tidak ada blok dengan ukuran 0 dan tidak digunakan, maka ke tahap proses scanning
    //Scaning digunakan untuk menemukan blok bebas. Ini seperti cara di first fit
    BlokMemori* saatIni = ter.bebas_terakhir;
    while(saatIni != NULL){
        if(saatIni->digunakan == false && saatIni->ukuran >=8 && saatIni->ukuran >= ukuran){
            //Jika ditemukan blok depan (tidak digunakan, ukuran blok ditunjuk bisa sama atau lebih dari 8, dan blok ditunjuk bisa SAMA atau LEBIH dari ukuran)
            //maka gunakan blok tersebut

            //simpan ukuran pada blok pointer yang sudah ditemukan
            size_t simpan_ukuran = saatIni->ukuran; 
            saatIni->digunakan = true;

            //hapukan terlebih dahulu blok pointer saatIni yang sudah ditemukan, sebelum ke tahap split
            hapusTarget(saatIni);
            
            BlokMemori* baru;

            //cek apakah blok fisik DAPAT displit?
            if((char*)saatIni + (sizeof(BlokMemori) * 2) + ukuran + 8 <= (char*)saatIni->fisik_berikutnya){
                //Jika pointer saat ini dijumlahkan dengan (ukuran blok yang dikalikan dua) + ukuran + 8 (sebagai ukuran minimum)
                //maka dapat displit

                //atur saatIni->ukuran dengan ukuran
                saatIni->ukuran     = ukuran;

                //Buat blok kosong baru
                baru                    = (BlokMemori*)((char*)saatIni + sizeof(BlokMemori) + ukuran);
                baru->ukuran            = simpan_ukuran - ukuran;
                baru->digunakan         = false;
                
                //penyambungan blok bebas
                baru->bebas_berikutnya  = NULL;
                baru->bebas_sebelumnya  = ter.bebas_terakhir;

                //penyambungan blok fisik
                baru->fisik_berikutnya  = saatIni->fisik_berikutnya;
                baru->fisik_sebelumnya  = saatIni;

                //sambungkan blok fisik pointer depan yang ditunjukkan saatIni, untuk mengaitkan blok baru kepada depan fisik_sebelumnya
                if(saatIni->fisik_berikutnya  != NULL) saatIni->fisik_berikutnya->fisik_sebelumnya = baru;

                //tambahkan ke blok bebas
                tambahkanBebas(baru);

                saatIni->fisik_berikutnya = baru;
            } else {
                //gagal menemukan memori yang dapat displit

                //atur ukuran
                saatIni->ukuran = ukuran;

                //sambungkan blok fisik
                baru                        = saatIni->fisik_berikutnya;    //ambil pointer fisik sudah ada kedalam baru
                saatIni->fisik_berikutnya   = baru;                         //atur saatIni->fisik_berikutnya dengan baru
            }

            return saatIni->payload;
        }
        saatIni = saatIni->bebas_sebelumnya;
    }
    

    //Jika ditemukan blok Terakhir dengan ukuran == 0 dan digunalkan == false, TETAPI secara fisik itu menyempit
    //itu disebut Fragmentasi ekternal
    //solusinya adalah mengikatkan data paload ke beberapa bagian terpecah yaitu berbagai heap yang kosong dan kopong secara fisik
     
    //untuk error - OOM
    return NULL;
}

void bebaskan(void* ptr){
    //Jika ptr kosong
    if(!ptr) return;

    BlokMemori* pointer = (BlokMemori*)((char*)ptr - sizeof(BlokMemori));

    //jika pointer sudah penah dibebaskan
    if(pointer->digunakan == false) return;

    //[belakang]--[<--TARGET-->]--[depan]
    BlokMemori* target      = pointer;
    BlokMemori* depan       = target->fisik_berikutnya;
    BlokMemori* belakang    = target->fisik_sebelumnya;

    //Tandai sebagai bebas
    target->digunakan = false;

    //Jika target->fisik_berikutnya ADALAH NULL
    //maka buat ukuran target tersebut 0, untuk menandai blok tersebut adalah TAIL
    if(target->fisik_berikutnya == NULL){
        target->ukuran = 0;
    }

    //Tambahkan daftar bebas
    tambahkanBebas(target);

    //kosongkan Buffer
    kosongkanKarakter(target);

    //bagian tahap Penggabungan

    //penggabungkan blok [tengah] dengan [belakang]
    if(belakang != NULL && belakang->digunakan == false){
        belakang->ukuran            = belakang->ukuran + target->ukuran;
        belakang->fisik_berikutnya  = depan;

        //periksa jika blok [depan] memang ada
        if(depan != NULL) depan->fisik_sebelumnya = belakang;

        hapusTarget(target);

        target = belakang;
    }

    //penggabungan blok [depan] dengan [target]
    if(depan != NULL && depan->digunakan == false){
        // Jika depan adalah blok TAIL (ukuran 0 dan tidak punya berikutnya), jadikan target sebagai tail baru. target->ukuran = 0 karena tail
        // yang belum ditumbuhkan memang berukuran 0 (sesuai konvensi inisiasi).
        if(depan->ukuran == 0 && depan->fisik_berikutnya == NULL){
            target->ukuran              = 0;
            target->fisik_berikutnya    = NULL;

            hapusTarget(target);
            ter.terakhir                = target;
        } else {
            //Jika bukan, maka ini adalah blok tengah
            target->ukuran              = target->ukuran + depan->ukuran;
            target->fisik_berikutnya    = depan->fisik_berikutnya;

            //Jika blok fisik kedepannya memang ada?
            if(depan->fisik_berikutnya != NULL) depan->fisik_berikutnya->fisik_sebelumnya = target;
        }

        //hapus blok bebas depan
        hapusTarget(depan);
    }
}

void kosongkanSemuaMemori(){
    BlokMemori* saatIni = ter.terakhir;

     
}
