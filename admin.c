#include "functions.h" // Include le dichiarazioni delle funzioni, le costanti (es. colori) e le variabili globali

int main() {
    // --- 1. FASE DI INIZIALIZZAZIONE ---
    // Carica i dati salvati su file prima di avviare l'interfaccia utente
    loadData();    // Carica utenti, dispositivi o altre configurazioni generali
    loadTickets(); // Carica lo storico o i ticket di assistenza aperti
    
    // Variabile principale per mantenere in esecuzione l'intero programma
    bool appRunning = true;

    // Ciclo di vita dell'applicazione: continua finché non si sceglie "0. Esci" dal menu iniziale
    while (appRunning) {
        
        // Stato di autenticazione per la sessione corrente
        bool loggedIn = false;

        // --- 2. FASE DI AUTENTICAZIONE (LOGIN/REGISTRAZIONE) ---
        // Mostra la schermata iniziale finché l'utente non si autentica con successo
        while (!loggedIn && appRunning) {
            clearScreen(); // Pulisce il terminale per evitare confusione visiva
            printHeader("PANNELLO CONTROLLO (ADMIN)");
            
            // Menu pre-login
            printf("1. Accedi\n2. Registra Tecnico\n0. Esci\n");
            printDivider(); 
            printf("> ");
            
            int choice; 
            scanf("%d", &choice); // Legge l'input dell'utente

            if(choice == 1) {
                // Tenta l'accesso chiedendo username e password
                if(loginUser()) {
                    // Se le credenziali sono valide, verifica i permessi
                    if (!isUserAdmin()) {
                        // Blocca l'accesso se l'utente è standard (non tecnico/admin)
                        printf(COLOR_RED "\n[!] Utente non autorizzato.\n" COLOR_RESET);
                        system("pause"); // Attende che l'utente legga il messaggio di errore
                        loggedIn = false;
                    } else {
                        // Permessi validati: entra nel pannello
                        loggedIn = true;
                    }
                }
            }
            else if(choice == 2) {
                // Permette la registrazione di un nuovo utente con privilegi elevati
                registerAdmin();
            }
            else if(choice == 0) {
                // Ferma sia il ciclo di login che quello dell'intera app
                appRunning = false;
            }
        }

        // Se l'utente ha scelto di uscire durante il menu precedente, esce dal loop principale
        if (!appRunning) break;

        // --- 3. PANNELLO DI CONTROLLO AMMINISTRATORE ---
        int m; // Variabile per la scelta del menu admin
        do {
            clearScreen();
            
            // Intestazione personalizzata con il nome dell'utente attualmente loggato
            printf(BG_BLUE COLOR_CYAN "======================================================\n");
            printf("   TECNICO: %s   \n", currentUser.username); 
            printf("======================================================" COLOR_RESET "\n\n");
            
            // Categoria 1: Controllo hardware/dispositivi
            printf(COLOR_YELLOW "--- MONITORAGGIO ---\n" COLOR_RESET);
            printf("1. Cruscotto Globale\n2. Intervento On/Off\n");
            
            // Categoria 2: Gestione richieste e dati
            printf(COLOR_YELLOW "\n--- ASSISTENZA ---\n" COLOR_RESET);
            printf("3. Gestione Ticket\n4. Statistiche Sistema\n");
            
            // Chiusura sessione
            printf("\n0. Logout\n"); 
            printDivider(); 
            
            // Attende l'input per un massimo di 5 secondi. 
            // È utile per aggiornare automaticamente la dashboard (es. se arrivano nuovi ticket)
            m = getMenuInputWithTimeout(5);
            
            // Se il tempo scade senza input (ritorna -1), il loop "continue" ricarica e ristampa la schermata
            if (m == -1) continue;

            // Esegue l'azione in base al comando inserito
            switch(m) {
                case 1: showDashboard(); break;       // Mostra panoramica generale
                case 2: toggleDeviceStatus(); break;  // Forza accensione/spegnimento di un apparato
                case 3: adminPanel(); break;          // Apre l'interfaccia di risoluzione/assegnazione ticket
                case 4: showSystemStats(); break;     // Visualizza i log o i dati di utilizzo
                case 0: loggedIn = false; break;      // Torna al menu di login iniziale chiudendo la sessione
            }

        } while (loggedIn); // Ritorna al menu admin a meno che l'utente non faccia logout
    }
    
    return 0; // Termina il programma senza errori
}