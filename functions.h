// --- INCLUDE GUARDS ---
// Queste tre righe (#ifndef, #define, e #endif alla fine) sono fondamentali.
// Evitano che il compilatore includa questo file più di una volta per errore, 
// cosa che causerebbe errori di "ridefinizione" durante la compilazione.
#ifndef FUNCTIONS_H
#define FUNCTIONS_H

// --- LIBRERIE STANDARD ---
#include <stdio.h>   // Input/Output standard (printf, scanf, file I/O)
#include <stdlib.h>  // Funzioni di utilità generale (system, atoi)
#include <string.h>  // Manipolazione delle stringhe (strcmp, strcpy, strcspn)
#include <stdbool.h> // Aggiunge il tipo booleano (true/false) in C
#include <conio.h>   // LIBRERIA WINDOWS: Necessaria per l'input non bloccante (_kbhit, _getch)
#include <time.h>    // Gestione del tempo, usata per i timer di refresh (time, difftime)

// --- PALETTE COLORI (ANSI) ---
// Codici di escape ANSI usati per colorare il testo nel terminale.
// Funzionano sulla maggior parte dei terminali moderni (incluso il prompt di Windows 10/11).
#define COLOR_RESET   "\033[0m"    // Ripristina il colore di default
#define COLOR_RED     "\033[1;31m" // Rosso acceso (usato per errori e allarmi)
#define COLOR_GREEN   "\033[1;32m" // Verde acceso (usato per conferme di successo)
#define COLOR_YELLOW  "\033[1;33m" // Giallo acceso (usato per avvisi e intestazioni)
#define COLOR_BLUE    "\033[1;34m" // Blu acceso (usato per i divisori)
#define COLOR_CYAN    "\033[1;36m" // Ciano acceso (usato per menu principali)
#define BG_BLUE       "\033[44m"   // Sfondo blu (usato per i banner in alto)

// --- CONFIGURAZIONE GLOBALE (LIMITI E FILE) ---
// Centralizzare queste costanti qui rende facilissimo modificare le impostazioni 
// dell'intero programma senza dover cercare i numeri sparsi per il codice.
#define MAX_DEVICES 100
#define MAX_TICKETS 50

// Nomi dei file di database CSV
#define FILE_DEVICES "smart_home_db.csv"
#define FILE_TICKETS "tickets.csv"
#define FILE_USERS   "users.csv"
#define FILE_FEEDBACK "feedback.csv"

// ==========================================
// --- STRUTTURE DATI ---
// ==========================================

// Rappresenta un singolo dispositivo domotico
typedef struct {
    int id;              // Identificatore univoco globale
    char tipo[50];       // Es: "Luce", "Termostato"
    char marca[50];      // Es: "Philips", "Nest"
    char stanza[50];     // Es: "Salotto", "Cucina"
    bool stato;          // true = ON, false = OFF
    float consumo_kwh;   // Consumo in tempo reale. Usa flag speciali: -1.0 (offline) o >10.0 (sovraccarico)
    char owner[30];      // Username del proprietario del dispositivo
    int sched_h;         // Ora di accensione programmata (-1 = Nessun timer impostato)
    int sched_m;         // Minuti di accensione programmata
} Device;

// Rappresenta una richiesta di assistenza al supporto tecnico
typedef struct {
    int id;                 // ID univoco del ticket
    int device_id;          // Riferimento all'ID del dispositivo guasto
    char descrizione[100];  // Dettagli del problema scritti dall'utente
    char stato[20];         // Può essere: "APERTO", "IN LAVORAZIONE", "RISOLTO"
} Ticket;

// Rappresenta un account utente (sia cliente che admin)
typedef struct {
    char username[30];
    char password[30];
    int role;            // Sistema di permessi: 0 = Utente standard, 1 = Tecnico/Amministratore
} User;

// Rappresenta una recensione del sistema
typedef struct {
    char username[30];
    int rating;          // Voto da 1 a 5
    char comment[100];   // Testo della recensione
} Feedback;

// --- VARIABILI GLOBALI (EXTERN) ---
// La parola chiave 'extern' indica al compilatore che questa variabile esiste,
// ma è creata e allocata fisicamente in un altro file (in questo caso dentro functions.c).
// Permette a client.c e admin.c di sapere sempre chi è l'utente attualmente loggato.
extern User currentUser;

// ==========================================
// --- PROTOTIPI DELLE FUNZIONI ---
// ==========================================
// Dichiarare le funzioni qui permette di usarle nei file .c in qualsiasi ordine, 
// senza doversi preoccupare di quale funzione viene scritta prima o dopo.

// 1. Utility & Grafica
void clearScreen();                               // Pulisce il terminale
void printHeader(char* title);                    // Stampa il banner in alto
void printDivider();                              // Stampa la linea di separazione
void waitForInput();                              // Mette in pausa attendendo l'Invio
int getMenuInputWithTimeout(int seconds);         // Input speciale che non blocca il programma (Auto-Refresh)

// 2. Gestione Dati (Lettura/Scrittura su CSV)
void loadData();
void saveData();
void loadTickets();
void saveTickets();
bool checkUserAnomalies();                        // Controlla silenziosamente se ci sono guasti (-1.0 o >10.0)

// 3. Helper (Funzioni di supporto interno)
void sortDevicesByOwner();                        // Ordina l'array in memoria (usato dall'admin)
int getGlobalIDFromLocalIndex(char* owner, int localIndex); // Converte la scelta a schermo (es. "1") nell'ID reale del DB

// 4. Autenticazione
int showAuthMenu();
void registerUser();
void registerAdmin();
bool loginUser();
bool isUserAdmin();                               // Ritorna true se currentUser.role == 1

// 5. Funzioni Utente (Usate prevalentemente in client.c)
void addDevice();
void modifyDevice();
void deleteDevice();
void showDashboard();                             // Interfaccia con Live Refresh per monitorare lo stato
void showConsumptionStats();
void toggleDeviceStatus();                        // Accende/Spegne
void setDeviceSchedule();                         // Imposta orario di avvio
void runScenarioExit();                           // Spegne tutto
void runScenarioEntry();                          // Accende i dispositivi programmati
void createTicket();                              // Apre una richiesta di supporto
void showUserTickets();                           // Controlla lo stato dei ticket con Live Refresh
void leaveFeedback();

// 6. Funzioni Tecnico (Usate prevalentemente in admin.c)
void adminPanel();                                // Gestione Ticket con Live Refresh
void showSystemStats();                           // Monitoraggio rete globale con Live Refresh

#endif // Fine del blocco di inclusione sicura