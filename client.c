#include "functions.h" // Include tutte le dipendenze, le strutture dati e le funzioni condivise

int main() {
    // --- 1. FASE DI INIZIALIZZAZIONE ---
    loadData();    // Carica il database dei dispositivi (smart_home_db.csv) e gli account
    loadTickets(); // Carica lo storico dei ticket di assistenza
    
    // Variabile di controllo per l'esecuzione globale dell'applicazione client
    bool appRunning = true;

    // Ciclo principale del programma
    while (appRunning) {
        
        // Stato della sessione corrente
        bool loggedIn = false;
        
        // --- 2. FASE DI AUTENTICAZIONE ---
        // Continua a mostrare il menu di login finché l'utente non entra o chiude l'app
        while (!loggedIn && appRunning) {
            clearScreen();
            printHeader("APP SMART HOME (CLIENT)");
            
            // Menu iniziale
            printf("1. Accedi\n2. Registrati\n0. Esci\n");
            printDivider(); 
            printf("> ");
            
            int choice; 
            scanf("%d", &choice);

            if(choice == 1) {
                // Tenta il login
                if(loginUser()) {
                    // Controllo di sicurezza incrociato:
                    // Se l'utente è un Tecnico/Admin, gli viene impedito l'accesso da questa interfaccia
                    if (isUserAdmin()) {
                        printf(COLOR_RED "\n[!] Account Tecnico non valido qui.\n" COLOR_RESET);
                        system("pause"); 
                        loggedIn = false; // Forza il fallimento del login
                    } else {
                        // Utente standard verificato con successo
                        loggedIn = true;
                    }
                }
            }
            else if(choice == 2) {
                // Avvia la procedura di registrazione per un nuovo utente standard
                registerUser();
            }
            else if(choice == 0) {
                // Segnala al programma di terminare completamente
                appRunning = false;
            }
        }

        // Se l'utente ha premuto 0 (Esci), interrompe il loop principale
        if (!appRunning) break;

        // --- 3. PANNELLO DI CONTROLLO UTENTE (DASHBOARD) ---
        // MENU CON AUTO-REFRESH: Questo ciclo si aggiorna regolarmente per mostrare variazioni di stato
        int m;
        do {
            // Verifica in tempo reale se ci sono problemi sui dispositivi DELL'UTENTE (es. generati da anomalies.c)
            bool alarm = checkUserAnomalies();
            
            clearScreen();
            
            // Se checkUserAnomalies() restituisce true, mostra un banner di avviso ben visibile
            if(alarm) {
                printf(BG_BLUE COLOR_RED "\n [!] ATTENZIONE: GUASTO RILEVATO! CONTROLLA CRUSCOTTO " COLOR_RESET "\n\n");
            }

            // Intestazione personalizzata con il nome dell'utente
            printf(BG_BLUE COLOR_CYAN "======================================================\n");
            printf("   BENVENUTO %s   \n", currentUser.username);
            printf("======================================================" COLOR_RESET "\n\n");
            
            // Sezione Gestione Dispositivi
            printf(COLOR_CYAN "--- GESTIONE ---\n" COLOR_RESET);
            // Stampa condizionale: se c'è un allarme, aggiunge la scritta "(ALLARME!)" rossa accanto a Cruscotto
            printf("1. Aggiungi Disp.\n2. Cruscotto %s\n3. Modifica Disp.\n4. Rimuovi Disp.\n", 
                   alarm ? COLOR_RED "(ALLARME!)" COLOR_RESET : "");
            
            // Sezione Controllo Quotidiano
            printf(COLOR_CYAN "\n--- CONTROLLO ---\n" COLOR_RESET);
            printf("5. On/Off\n6. Timer\n7. Statistiche\n");
            
            // Sezione Funzionalità Avanzate e Assistenza
            printf(COLOR_CYAN "\n--- ALTRO ---\n" COLOR_RESET);
            printf("8. Scenario Uscita\n9. Scenario Rientro\n10. Segnala Guasto\n11. I Miei Ticket\n12. Feedback\n");
            
            // Uscita
            printf("\n0. Logout\n"); 
            printDivider(); 
            
            // Attende l'input dell'utente per 5 secondi.
            // Questo è fondamentale: se l'utente non fa nulla, il menu si ricarica ogni 5 secondi,
            // permettendo di far comparire l'avviso di "GUASTO RILEVATO" quasi istantaneamente.
            m = getMenuInputWithTimeout(5);
            
            // Se scade il timeout (ritorna -1), salta il resto del ciclo e ricarica l'interfaccia (Refresh)
            if (m == -1) continue; 

            // Esegue l'azione corrispondente alla scelta dell'utente
            switch(m) {
                case 1: addDevice(); break;            // Registra un nuovo dispositivo
                case 2: showDashboard(); break;        // Mostra la lista dispositivi (e i dettagli del guasto)
                case 3: modifyDevice(); break;         // Modifica nome/stanza di un dispositivo
                case 4: deleteDevice(); break;         // Elimina un dispositivo dal DB
                case 5: toggleDeviceStatus(); break;   // Accende/Spegne manualmente
                case 6: setDeviceSchedule(); break;    // Imposta il timer di accensione
                case 7: showConsumptionStats(); break; // Calcola i consumi KWh
                case 8: runScenarioExit(); break;      // Esempio: Spegne tutto
                case 9: runScenarioEntry(); break;     // Esempio: Accende luci principali
                case 10: createTicket(); break;        // Apre una richiesta di assistenza per il Tecnico
                case 11: showUserTickets(); break;     // Controlla lo stato (Risolto/In attesa) dei propri ticket
                case 12: leaveFeedback(); break;       // Lascia un commento sul servizio
                case 0: loggedIn = false; break;       // Chiude la sessione e torna al login
            }
            
            // NOTA ARCHITETTURALE: 
            // NO saveData() QUI! Il salvataggio su file è delegato e gestito internamente 
            // dalle singole funzioni (es. addDevice() chiama saveData() alla fine).
            // Questo evita scritture inutili sul disco se l'utente non modifica nulla.

        } while (loggedIn); // Continua a mostrare il menu finché l'utente è loggato
    }
    
    return 0;
}