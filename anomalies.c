#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <conio.h> // Attenzione: libreria specifica per Windows (usata per _kbhit e _getch)

// --- COSTANTI GLOBALI E COLORI ---
#define FILE_DEVICES "smart_home_db.csv" // File database condiviso con l'app principale
#define MAX_DEVICES 100
#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[1;31m"
#define COLOR_GREEN   "\033[1;32m"
#define COLOR_YELLOW  "\033[1;33m"
#define BG_BLUE       "\033[44m"
#define COLOR_CYAN    "\033[1;36m"

// --- STRUTTURA DATI ---
// Definisce le caratteristiche di ogni dispositivo domotico
typedef struct {
    int id; 
    char tipo[50]; 
    char marca[50]; 
    char stanza[50];
    bool stato;          // 1 = Acceso, 0 = Spento
    float consumo_kwh;   // Valori speciali usati per le anomalie: -1.0 (Offline), >10.0 (Overload)
    char owner[30]; 
    int h;               // Ora di programmazione
    int m;               // Minuti di programmazione
} Device;

// Variabili globali per memorizzare i dispositivi in RAM
Device devices[MAX_DEVICES];
int count = 0;

// --- FUNZIONE: CARICAMENTO DATI ---
void load() {
    FILE *fp = fopen(FILE_DEVICES, "r"); 
    if(!fp) return; // Se il file non esiste, esce senza fare nulla

    char b[1024]; 
    fgets(b, 1024, fp); // Legge e salta la prima riga (l'intestazione del CSV)
    count = 0;
    
    // Legge riga per riga fino alla fine del file
    while(fgets(b, 1024, fp)) {
        int st;
        // Analizza la riga CSV. %[^,] legge le stringhe fermandosi alla virgola
        sscanf(b, "%d,%[^,],%[^,],%[^,],%d,%f,%[^,],%d,%d", 
            &devices[count].id, devices[count].tipo, devices[count].marca, devices[count].stanza,
            &st, &devices[count].consumo_kwh, devices[count].owner, &devices[count].h, &devices[count].m);
        
        devices[count].stato = (bool)st; // Converte l'intero letto in booleano
        count++;
    }
    fclose(fp);
}

// --- FUNZIONE: SALVATAGGIO DATI ---
void save() {
    FILE *fp = fopen(FILE_DEVICES, "w"); 
    if(!fp) return;
    
    // Scrive l'intestazione del file CSV
    fprintf(fp, "ID,Tipo,Marca,Stanza,Stato,Consumo,Owner,SchedH,SchedM\n");
    
    // Scrive tutti i dispositivi attualmente in memoria
    for(int i = 0; i < count; i++) {
        fprintf(fp, "%d,%s,%s,%s,%d,%.2f,%s,%d,%d\n", 
            devices[i].id, devices[i].tipo, devices[i].marca, devices[i].stanza, 
            devices[i].stato, devices[i].consumo_kwh, devices[i].owner, devices[i].h, devices[i].m);
    }
    fclose(fp);
}

// --- FUNZIONE: INPUT CON TIMEOUT ---
// Attende l'input dell'utente per un massimo di 's' secondi
int getInp(int s) {
    time_t st = time(NULL); // Memorizza il tempo di inizio
    printf("> ");
    
    while(1) {
        // Se è trascorso il tempo limite (s), ritorna -1 per segnalare il timeout
        if(difftime(time(NULL), st) >= s) return -1;
        
        // Verifica se un tasto è stato premuto senza bloccare l'esecuzione
        if(_kbhit()) { 
            char c = _getch(); // Legge il carattere premuto
            // Se è un numero tra 0 e 9, lo stampa e lo restituisce come intero
            if(c >= '0' && c <= '9') { 
                printf("%c\n", c); 
                return c - '0'; 
            } 
        }
    }
}

int main() {
    while(1) {
        system("cls"); // Pulisce lo schermo (comando Windows)
        load();        // Ricarica costantemente i dati per vedere i cambiamenti fatti dall'app principale
        
        // --- INTERFACCIA UTENTE ---
        printf(BG_BLUE COLOR_CYAN "==================================================\n");
        printf("   VIRUS GENERATOR (EXTERNAL)   \n");
        printf("==================================================" COLOR_RESET "\n\n");
        
        // Intestazione tabella
        printf("%-4s %-15s %-15s %s\n", "ID", "UTENTE", "DEVICE", "STATO");
        printf("--------------------------------------------------\n");
        
        // Stampa la lista dei dispositivi e determina il loro stato basandosi sul consumo
        for(int i = 0; i < count; i++) {
            char stat[20] = "OK"; 
            char *c = COLOR_GREEN; // Colore di default
            
            // Logica per determinare le anomalie
            if(devices[i].consumo_kwh == -1.0) { 
                strcpy(stat, "OFFLINE"); 
                c = COLOR_RED; 
            }
            else if(devices[i].consumo_kwh > 10.0) { 
                strcpy(stat, "OVERLOAD"); 
                c = COLOR_YELLOW; 
            }
            
            // Stampa la riga del dispositivo con i colori appropriati
            printf("#%-4d %-15s %-15s %s%s" COLOR_RESET "\n", 
                devices[i].id, devices[i].owner, devices[i].tipo, c, stat);
        }
        printf("--------------------------------------------------\n");
        
        // Menu delle azioni
        printf("1. Simula SOVRACCARICO\n2. Simula DISCONNESSIONE\n3. Ripara Tutto\n0. Esci\n");
        
        // Attende la scelta per 5 secondi, poi ricarica la schermata se non c'è input
        int c = getInp(5);
        if(c == -1) continue; 
        if(c == 0) break; // Esce dal programma
        
        // --- APPLICAZIONE DELL'ANOMALIA ---
        int tid; 
        printf("ID Dispositivo: "); 
        scanf("%d", &tid);
        
        // Cerca l'indice del dispositivo nell'array basandosi sull'ID inserito
        int idx = -1; 
        for(int i = 0; i < count; i++) {
            if(devices[i].id == tid) idx = i;
        }
        
        // Se il dispositivo è stato trovato, applica l'azione richiesta
        if(idx != -1) {
            if(c == 1) { 
                // SOVRACCARICO: Alza il consumo oltre la soglia e forza l'accensione
                devices[idx].consumo_kwh = 15.5; 
                devices[idx].stato = 1; 
            }
            else if(c == 2) { 
                // DISCONNESSIONE: Imposta il consumo al valore flag -1.0 e spegne
                devices[idx].consumo_kwh = -1.0; 
                devices[idx].stato = 0; 
            }
            else if(c == 3) {
                // RIPARA: Ripristina un consumo normale (Nota: ripara solo il singolo ID selezionato, non "Tutto")
                devices[idx].consumo_kwh = 0.5;
            }
            
            save(); // Salva immediatamente le modifiche nel CSV
            printf(COLOR_GREEN "Guasto generato/riparato!\n" COLOR_RESET);
        }
        system("pause"); // Mette in pausa per far leggere il messaggio di conferma
    }
    return 0;
}