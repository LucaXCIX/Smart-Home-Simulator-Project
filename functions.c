#include "functions.h"

// --- VARIABILI GLOBALI ---
// Queste variabili mantengono lo stato del programma in RAM durante l'esecuzione.
Device devices[MAX_DEVICES];   // Array che contiene tutti i dispositivi caricati
int device_count = 0;          // Contatore dei dispositivi attuali
Ticket tickets[MAX_TICKETS];   // Array per i ticket di assistenza
int ticket_count = 0;          // Contatore dei ticket
User currentUser;              // Memorizza l'utente attualmente loggato (nome e ruolo)

// ==========================================
// --- UTILITY GRAFICHE E DI INPUT ---
// ==========================================

void clearScreen() {
    system("cls"); // Pulisce console Windows. (Nota: non portabile su Linux/Mac)
}

void printHeader(char* title) {
    clearScreen();
    // Header standard con colori coerente per tutti i menu dell'app
    printf(BG_BLUE COLOR_CYAN "======================================================\n");
    printf("   %s   \n", title);
    printf("======================================================" COLOR_RESET "\n\n");
}

void printDivider() {
    printf(COLOR_BLUE "------------------------------------------------------\n" COLOR_RESET);
}

void waitForInput() {
    printf("\nPremi INVIO per continuare...");
    char temp[10]; 
    fgets(temp, 10, stdin); // Consuma l'invio residuo nel buffer
}

// Funzione Cruciale: Input Non-Bloccante
// Permette ai menu di aggiornarsi da soli se l'utente non fa nulla per 'seconds' secondi.
int getMenuInputWithTimeout(int seconds) {
    time_t start = time(NULL); // Registra il momento esatto in cui inizia l'attesa
    char buffer[10] = {0};     // Array temporaneo per accumulare i numeri digitati
    int idx = 0;

    printf("> "); 

    while (1) {
        // 1. Controllo Timeout: se è passato il tempo limite e l'utente non ha digitato nulla
        if (difftime(time(NULL), start) >= seconds) {
            if (idx == 0) return -1; // -1 è il segnale che innesca il "Refresh" nei menu
        }

        // 2. Controllo Tasti: verifica se è stato premuto un tasto senza fermare il ciclo
        if (_kbhit()) {
            char ch = _getch(); // Legge il carattere
            
            if (ch == '\r' || ch == '\n') { // Se l'utente preme INVIO
                printf("\n");
                if (idx > 0) return atoi(buffer); // Converte la stringa digitata in numero
                return 0; // Se preme invio a vuoto, di solito equivale a Indietro/Esci
            }
            else if (ch == 8 && idx > 0) { // Se preme Backspace (codice ASCII 8)
                printf("\b \b"); // Cancella visivamente il carattere dallo schermo
                buffer[--idx] = 0; // Lo rimuove dal buffer
            }
            else if (ch >= '0' && ch <= '9' && idx < 9) { // Se è un numero valido
                buffer[idx++] = ch; 
                buffer[idx] = 0; // Termina la stringa
                printf("%c", ch); // Mostra il numero a schermo
                start = time(NULL); // IMPORTANTE: Resetta il timer. Se l'utente sta scrivendo, non aggiornare la pagina!
            }
        }
    }
}

// ==========================================
// --- FUNZIONI HELPER ---
// ==========================================

// Ordina l'array dei dispositivi alfabeticamente per nome del proprietario (usata dall'Admin)
void sortDevicesByOwner() {
    // Semplice algoritmo Bubble Sort
    for (int i = 0; i < device_count - 1; i++) {
        for (int j = 0; j < device_count - i - 1; j++) {
            if (strcmp(devices[j].owner, devices[j+1].owner) > 0) {
                Device temp = devices[j]; 
                devices[j] = devices[j+1]; 
                devices[j+1] = temp;
            }
        }
    }
}

// Mappatura degli ID: Converte il numero visibile a schermo (1, 2, 3...) nell'ID reale del database.
// Esempio: L'utente vede i SUOI dispositivi numerati da 1 a 3. Ma nel database generale potrebbero essere gli ID 45, 89 e 102.
int getGlobalIDFromLocalIndex(char* owner, int localIndex) {
    int counter = 0;
    for (int i = 0; i < device_count; i++) {
        if (strcmp(devices[i].owner, owner) == 0) {
            counter++; // Conta solo i dispositivi di questo specifico utente
            if (counter == localIndex) return devices[i].id; // Trovato il match
        }
    }
    return -1; // Errore: Indice non trovato
}

// ==========================================
// --- GESTIONE DATI (PERSISTENZA) ---
// ==========================================

void saveData() {
    FILE *fp = fopen(FILE_DEVICES, "w"); // Apre in modalità "write" (sovrascrive)
    if (!fp) return;
    
    fprintf(fp, "ID,Tipo,Marca,Stanza,Stato,Consumo,Owner,SchedH,SchedM\n");
    for (int i = 0; i < device_count; i++) {
        fprintf(fp, "%d,%s,%s,%s,%d,%.2f,%s,%d,%d\n", 
                devices[i].id, devices[i].tipo, devices[i].marca, 
                devices[i].stanza, devices[i].stato, devices[i].consumo_kwh, 
                devices[i].owner, devices[i].sched_h, devices[i].sched_m);
    }
    fclose(fp);
}

void loadData() {
    FILE *fp = fopen(FILE_DEVICES, "r");
    if (!fp) return;
    
    char buffer[1024]; 
    fgets(buffer, 1024, fp); // Salta l'intestazione CSV
    device_count = 0;
    
    // Legge finché c'è spazio nell'array e ci sono righe nel file
    while (fgets(buffer, 1024, fp) && device_count < MAX_DEVICES) {
        int st;
        // sscanf restituisce il numero di campi letti con successo
        int items = sscanf(buffer, "%d,%[^,],%[^,],%[^,],%d,%f,%[^,],%d,%d", 
               &devices[device_count].id, devices[device_count].tipo, 
               devices[device_count].marca, devices[device_count].stanza, 
               &st, &devices[device_count].consumo_kwh, 
               devices[device_count].owner, &devices[device_count].sched_h, &devices[device_count].sched_m);
        
        // Verifica di sicurezza: aggiunge il dispositivo solo se la riga CSV era ben formattata (almeno 7 campi letti)
        if(items >= 7) { 
            devices[device_count].stato = (bool)st; 
            device_count++;
        }
    }
    fclose(fp);
}

// Stessa logica di saveData, ma per i Ticket
void saveTickets() {
    FILE *fp = fopen(FILE_TICKETS, "w");
    if (!fp) return;
    fprintf(fp, "ID,DeviceID,Descrizione,Stato\n");
    for (int i = 0; i < ticket_count; i++) {
        fprintf(fp, "%d,%d,%s,%s\n", tickets[i].id, tickets[i].device_id, tickets[i].descrizione, tickets[i].stato);
    }
    fclose(fp);
}

void loadTickets() {
    FILE *fp = fopen(FILE_TICKETS, "r");
    if (!fp) return;
    char buffer[1024]; fgets(buffer, 1024, fp); 
    ticket_count = 0;
    while (fgets(buffer, 1024, fp) && ticket_count < MAX_TICKETS) {
        // %[^\n] legge tutto fino alla fine della riga, permettendo spazi nella descrizione o nello stato
        sscanf(buffer, "%d,%d,%[^,],%[^\n]", 
               &tickets[ticket_count].id, &tickets[ticket_count].device_id, 
               tickets[ticket_count].descrizione, tickets[ticket_count].stato);
        
        // Rimuove eventuali ritorni a capo "sporchi" letti da sscanf
        tickets[ticket_count].stato[strcspn(tickets[ticket_count].stato, "\r\n")] = 0;
        ticket_count++;
    }
    fclose(fp);
}

// Usata dal client.c per far comparire il banner rosso in alto
bool checkUserAnomalies() {
    loadData(); // Si assicura di avere i dati più recenti dal simulatore
    for(int i=0; i<device_count; i++) {
        if(strcmp(devices[i].owner, currentUser.username) == 0) {
            // Se anche solo un dispositivo ha il flag offline (-1.0) o overload (>10), scatta l'allarme
            if (devices[i].consumo_kwh == -1.0 || devices[i].consumo_kwh > 10.0) return true;
        }
    }
    return false;
}

// ==========================================
// --- AUTENTICAZIONE ---
// ==========================================

// Mostra il menu iniziale pre-login
int showAuthMenu() {
    printHeader("BENVENUTO - SMART HOME");
    printf("1. Accedi (Login)\n2. Registrati\n0. Esci\n");
    printDivider(); printf("> "); 
    int s; scanf("%d", &s); return s;
}

void registerUser() {
    printHeader("REGISTRAZIONE");
    User u; 
    u.role = 0; // Ruolo 0 = Utente Standard
    printf("Username: "); scanf("%s", u.username);
    
    // Controllo se l'username esiste già (Apre il file in sola lettura)
    FILE *fpC = fopen(FILE_USERS, "r");
    if(fpC) {
        char line[100], ex[30];
        while(fgets(line, 100, fpC)) {
            sscanf(line, "%[^,]", ex); // Estrae solo il primo campo (l'username)
            if(strcmp(ex, u.username)==0) { // Se trova un match
                printf(COLOR_RED "\n[!] Username occupato.\n" COLOR_RESET); 
                fclose(fpC); 
                system("pause"); 
                return; // Esce dalla funzione senza registrare
            }
        }
        fclose(fpC);
    }
    
    printf("Password: "); scanf("%s", u.password);
    
    // Registra l'utente aprendo il file in "append" (aggiunge alla fine)
    FILE *fp = fopen(FILE_USERS, "a");
    if(fp) { 
        fprintf(fp, "%s,%s,%d\n", u.username, u.password, u.role); 
        fclose(fp); 
    }
    printf(COLOR_GREEN "\n[OK] Registrato.\n" COLOR_RESET); system("pause");
}

void registerAdmin() {
    printHeader("REGISTRAZIONE");
    User u; 
    char code[20]; 
    
    printf("Username: "); scanf("%s", u.username);
    
    // Stesso controllo username di registerUser...
    FILE *fpC = fopen(FILE_USERS, "r");
    if(fpC) {
        char line[100], ex[30];
        while(fgets(line, 100, fpC)) {
            sscanf(line, "%[^,]", ex);
            if(strcmp(ex, u.username)==0) {
                printf(COLOR_RED "\n[!] Username occupato.\n" COLOR_RESET); 
                fclose(fpC); system("pause"); return;
            }
        }
        fclose(fpC);
    }

    printf("Password: "); scanf("%s", u.password);

    // TRUCCO IMPORTANTE: scanf() lascia l'invio ('\n') nel buffer.
    // Dobbiamo usare getchar() per "mangiarlo", altrimenti fgets() scatterà a vuoto saltando l'input.
    getchar(); 

    // Ciclo di sicurezza per inserire il PIN tecnico
    while(1) {
        printf("\nInserisci Codice Tecnico: ");
        fgets(code, 20, stdin);
        code[strcspn(code, "\n")] = 0; // Pulisce il \n catturato da fgets

        if (strcmp(code, "ADMIN2025") == 0) {
            u.role = 1; // Codice corretto: Ruolo 1 = Amministratore/Tecnico
            printf(COLOR_GREEN "Codice accettato!\n" COLOR_RESET);
            break; 
        } else {
            printf(COLOR_RED "[!] Codice errato. Riprova.\n" COLOR_RESET);
        }
    }

    FILE *fp = fopen(FILE_USERS, "a");
    if(fp) { fprintf(fp, "%s,%s,%d\n", u.username, u.password, u.role); fclose(fp); }
    printf(COLOR_GREEN "\n[OK] Registrato come Tecnico.\n" COLOR_RESET); system("pause");
}

bool loginUser() {
    printHeader("LOGIN");
    char iu[30], ip[30]; 
    printf("Username: "); scanf("%s", iu); 
    printf("Password: "); scanf("%s", ip);
    
    FILE *fp = fopen(FILE_USERS, "r"); 
    if(!fp) { printf(COLOR_RED "Nessun utente.\n" COLOR_RESET); system("pause"); return false; }
    
    char l[100], fu[30], fpw[30]; 
    int fr; 
    bool ok = false;
    
    // Cerca una corrispondenza esatta nel CSV
    while(fgets(l, 100, fp)) {
        sscanf(l, "%[^,],%[^,],%d", fu, fpw, &fr);
        if(strcmp(iu, fu)==0 && strcmp(ip, fpw)==0) {
            // Se trova un match, popola la variabile globale currentUser
            strcpy(currentUser.username, fu); 
            currentUser.role = fr; 
            ok=true; 
            break;
        }
    }
    fclose(fp);
    
    if(ok) return true;
    
    printf(COLOR_RED "\n[!] Credenziali errate.\n" COLOR_RESET); system("pause"); return false;
}

bool isUserAdmin() { return currentUser.role == 1; }

// ==========================================
// --- FUNZIONI UTENTE STANDARD ---
// ==========================================

void addDevice() {
    loadData(); // Sincronizza per non sovrascrivere dati modificati da altri
    printHeader("AGGIUNGI DISPOSITIVO");
    Device d; 
    
    // Auto-incremento dell'ID: Se è vuoto parte da 1, altrimenti prende l'ultimo + 1
    d.id = (device_count==0) ? 1 : devices[device_count-1].id+1;
    
    printf("Tipo: "); scanf("%s", d.tipo);
    printf("Marca: "); scanf("%s", d.marca);
    printf("Stanza: "); scanf("%s", d.stanza);
    printf("Consumo (kWh): "); scanf("%f", &d.consumo_kwh);
    
    d.stato = false; // Spento di default
    d.sched_h = -1;  // -1 significa nessun timer impostato
    d.sched_m = 0;
    strcpy(d.owner, currentUser.username); // Assegna la proprietà
    
    devices[device_count++] = d; // Inserisce in coda all'array
    saveData(); 
    printf(COLOR_GREEN "\n[OK] Aggiunto.\n" COLOR_RESET); system("pause");
}

void modifyDevice() {
    loadData(); 
    printHeader("MODIFICA DISPOSITIVO");
    int visIdx=1;
    printf("%-4s %-15s %s\n", "NUM", "TIPO", "INFO");
    printDivider();
    
    // Mostra solo i dispositivi dell'utente
    for(int i=0; i<device_count; i++) {
        if(strcmp(devices[i].owner, currentUser.username)==0) 
            printf("#%-4d %-15s %.2f kWh\n", visIdx++, devices[i].tipo, devices[i].consumo_kwh);
    }
    
    int sel; printf("\nInserisci NUMERO (0 indietro): "); scanf("%d", &sel); 
    if(sel==0) return;
    
    // Usa l'helper per trovare l'ID reale
    int id = getGlobalIDFromLocalIndex(currentUser.username, sel);
    
    // Trova la posizione (indice) nell'array in base all'ID reale
    int idx = -1; 
    for(int i=0; i<device_count; i++) if(devices[i].id==id) idx=i;
    
    if(idx!=-1) {
        printf("\n1. Tipo\n2. Stanza\n3. Consumo\n> "); int f; scanf("%d", &f);
        if(f==1) scanf("%s", devices[idx].tipo);
        else if(f==2) scanf("%s", devices[idx].stanza);
        else if(f==3) scanf("%f", &devices[idx].consumo_kwh);
        saveData();
        printf(COLOR_GREEN "\n[OK] Modificato.\n" COLOR_RESET);
    }
    system("pause");
}

void deleteDevice() {
    loadData(); 
    printHeader("RIMUOVI DISPOSITIVO");
    int visIdx=1;
    for(int i=0; i<device_count; i++) {
        if(strcmp(devices[i].owner, currentUser.username)==0) 
            printf("#%-4d %-15s (%s)\n", visIdx++, devices[i].tipo, devices[i].stanza);
    }
    int sel; printf("\nInserisci NUMERO (0 indietro): "); scanf("%d", &sel); if(sel==0) return;
    
    int id = getGlobalIDFromLocalIndex(currentUser.username, sel);
    int idx = -1; for(int i=0; i<device_count; i++) if(devices[i].id==id) idx=i;
    
    if(idx!=-1) {
        // Shift dell'array a sinistra per coprire il buco lasciato dal dispositivo rimosso
        for(int j=idx; j<device_count-1; j++) devices[j]=devices[j+1];
        device_count--; 
        saveData();
        printf(COLOR_GREEN "\n[OK] Eliminato.\n" COLOR_RESET);
    }
    system("pause");
}

void showDashboard() {
    // LOOP LIVE REFRESH: Questa funzione rimane aperta finché non si preme invio
    while(1) {
        loadData(); // Ricarica costantemente per vedere le anomalie del simulatore esterno
        printHeader("CRUSCOTTO (LIVE)");
        
        // Se chi guarda è un Admin, ordina la visualizzazione per raggruppare gli utenti
        if(isUserAdmin()) sortDevicesByOwner();
        
        // Controllo preventivo per l'intestazione di allarme
        bool anomaly = false;
        for(int i=0; i<device_count; i++) {
            // L'utente salta i dispositivi degli altri, l'admin li guarda tutti
            if(!isUserAdmin() && strcmp(devices[i].owner, currentUser.username)!=0) continue;
            if(devices[i].consumo_kwh==-1.0 || devices[i].consumo_kwh>10.0) anomaly=true;
        }
        if(anomaly) printf(BG_BLUE COLOR_RED " [!] ATTENZIONE: ANOMALIE RILEVATE! " COLOR_RESET "\n\n");

        printf("%-4s %-12s %-12s %-6s %-8s %s\n", "NUM", "TIPO", "STANZA", "STATO", "ORARIO", "CONSUMO");
        printDivider();
        
        int visIdx=1; 
        char currOwn[30]="";
        bool found = false;
        
        for(int i=0; i<device_count; i++) {
            if(!isUserAdmin() && strcmp(devices[i].owner, currentUser.username)!=0) continue;
            found = true;
            
            // Stampa un divisore con il nome dell'utente se sta guardando l'Admin
            if(isUserAdmin() && strcmp(devices[i].owner, currOwn)!=0) {
                strcpy(currOwn, devices[i].owner); 
                printf(BG_BLUE " UTENTE: %-45s " COLOR_RESET "\n", currOwn);
            }
            
            char sch[20];
            if(devices[i].sched_h!=-1) sprintf(sch, "%02d:%02d", devices[i].sched_h, devices[i].sched_m); 
            else strcpy(sch, "--:--");

            char stT[10], cnT[20], *c;
            
            // Formattazione colori e messaggi di stato
            if(devices[i].consumo_kwh==-1.0) { 
                strcpy(stT,"ERR"); c=COLOR_RED; strcpy(cnT,"---"); 
            } else {
                strcpy(stT, devices[i].stato?"ON":"OFF"); 
                c = devices[i].stato ? COLOR_GREEN : COLOR_RED;
                if(devices[i].consumo_kwh>10.0) c=COLOR_YELLOW; // Sovraccarico
                sprintf(cnT, "%.2f", devices[i].consumo_kwh);
            }
            
            // L'admin vede gli ID assoluti (i+1), l'utente vede quelli relativi (visIdx++)
            int num = isUserAdmin() ? i+1 : visIdx++;
            printf("%-4d %-12s %-12s %s%-6s" COLOR_RESET " %-8s %s\n", num, devices[i].tipo, devices[i].stanza, c, stT, sch, cnT);
        }
        if(!found) printf("Nessun dispositivo.\n");
        printDivider(); 
        
        // Attesa input manuale in logica Live. Controlla la tastiera per 5 secondi:
        // Se non premo nulla, ricomincia il ciclo (Refresh). Se premo Invio, esce.
        printf("\nPremi INVIO per tornare...");
        time_t start = time(NULL); 
        bool exitLoop = false;
        while(difftime(time(NULL), start) < 5) {
            if(_kbhit()) { 
                if(_getch() == '\r') { exitLoop=true; break; } 
            }
        }
        if(exitLoop) break;
    }
}

void showConsumptionStats() {
    loadData(); 
    printHeader("STATISTICHE");
    float sum=0;
    
    // Somma solo i dispositivi accesi e con consumi validi (>0, escludendo il flag -1.0)
    for(int i=0; i<device_count; i++) {
        if(strcmp(devices[i].owner, currentUser.username)==0 && devices[i].stato && devices[i].consumo_kwh>0) {
            sum += devices[i].consumo_kwh;
        }
    }
    
    printf("Consumo Attivo: " COLOR_YELLOW "%.2f kW" COLOR_RESET "\n", sum);
    printDivider();
    printf("Costo Giornaliero St.: %.2f kWh\n", sum*24);
    printf("Costo Mensile St.:     %.2f kWh\n", sum*24*30);
    printDivider(); system("pause");
}

void toggleDeviceStatus() {
    loadData(); // Sync: FONDAMENTALE. Se non si fa, accendere un dev sovrascrive un guasto appena generato!
    printHeader("ON / OFF");
    
    if(isUserAdmin()) sortDevicesByOwner();
    int visIdx=1; char currOwn[30]="";
    
    for(int i=0; i<device_count; i++) {
        if(!isUserAdmin() && strcmp(devices[i].owner, currentUser.username)!=0) continue;
        if(isUserAdmin() && strcmp(devices[i].owner, currOwn)!=0) { 
            strcpy(currOwn, devices[i].owner); 
            printf(COLOR_YELLOW "-- %s --" COLOR_RESET "\n", currOwn); 
        }
        printf("#%-4d %-15s [%s%s" COLOR_RESET "]\n", isUserAdmin()?i+1:visIdx++, devices[i].tipo, devices[i].stato?COLOR_GREEN:COLOR_RED, devices[i].stato?"ON":"OFF");
    }
    int sel; printf("\nNumero (0 indietro): "); scanf("%d", &sel); if(sel==0) return;
    
    int idx = -1;
    // L'Admin seleziona tramite l'indice globale direttamente, l'utente tramite quello locale
    if(isUserAdmin()) idx = sel-1;
    else { 
        int id = getGlobalIDFromLocalIndex(currentUser.username, sel); 
        for(int i=0; i<device_count; i++) if(devices[i].id==id) idx=i; 
    }

    if(idx!=-1 && idx<device_count) {
        // Controllo di sicurezza: impedisce all'utente di manomettere dispositivi altrui usando bug di indice
        if(!isUserAdmin() && strcmp(devices[idx].owner, currentUser.username)!=0) return;
        
        // Logica guasto: Se è offline, impedisce l'accensione
        if(devices[idx].consumo_kwh == -1.0) {
            printf(BG_BLUE COLOR_RED " [ERRORE] GUASTO RILEVATO! Impossibile commutare. " COLOR_RESET "\n");
        } else {
            devices[idx].stato = !devices[idx].stato; // Inverte lo stato logico booleano
            saveData(); 
            printf(COLOR_GREEN "Fatto.\n" COLOR_RESET);
        }
    }
    system("pause");
}

void setDeviceSchedule() {
    loadData(); 
    printHeader("TIMER");
    int visIdx=1;
    for(int i=0; i<device_count; i++) {
        if(strcmp(devices[i].owner, currentUser.username)==0) {
            char t[10]; 
            if(devices[i].sched_h!=-1) sprintf(t,"%02d:%02d",devices[i].sched_h,devices[i].sched_m); 
            else strcpy(t,"NO");
            printf("#%-4d %-15s [%s]\n", visIdx++, devices[i].tipo, t);
        }
    }
    int sel; printf("\nNumero (0 indietro): "); scanf("%d", &sel); if(sel==0) return;
    int id = getGlobalIDFromLocalIndex(currentUser.username, sel);
    
    int idx=-1; for(int i=0; i<device_count; i++) if(devices[i].id==id) idx=i;
    if(idx!=-1) {
        printf("Ora Minuto (es 18 30) o -1 -1: "); 
        scanf("%d %d", &devices[idx].sched_h, &devices[idx].sched_m);
        saveData();
        printf(COLOR_GREEN "Salvato.\n" COLOR_RESET);
    }
    system("pause");
}

// Scenari Multipli:
void runScenarioExit() {
    loadData(); 
    printHeader("SCENARIO USCITA");
    // Cicla tutti i MIEI dispositivi e li spegne (senza toccare i timer o i dati)
    for(int i=0; i<device_count; i++) {
        if(strcmp(devices[i].owner, currentUser.username)==0) devices[i].stato=false;
    }
    saveData(); 
    printf(COLOR_GREEN "Tutto spento.\n" COLOR_RESET); system("pause");
}

void runScenarioEntry() {
    loadData(); 
    printHeader("SCENARIO RIENTRO");
    int c=0;
    for(int i=0; i<device_count; i++) {
        // Accende solo i propri dispositivi CHE HANNO UN TIMER IMPOSTATO e CHE NON SONO GUASTI
        if(strcmp(devices[i].owner, currentUser.username)==0 && devices[i].sched_h!=-1 && devices[i].consumo_kwh != -1.0) {
            devices[i].stato=true; 
            c++;
        }
    }
    saveData(); 
    printf(COLOR_GREEN "Accesi %d dispositivi pianificati.\n" COLOR_RESET, c); system("pause");
}

void createTicket() {
    printHeader("SEGNALA GUASTO");
    loadData(); 
    int visIdx=1;
    for(int i=0; i<device_count; i++) {
        if(strcmp(devices[i].owner, currentUser.username)==0) printf("#%-4d %s\n", visIdx++, devices[i].tipo);
    }
    int sel; printf("\nNumero (0 indietro): "); scanf("%d", &sel); if(sel==0) return;
    
    Ticket t; 
    t.id = ticket_count+1; // ID Progressivo per i ticket
    t.device_id = getGlobalIDFromLocalIndex(currentUser.username, sel);
    
    getchar(); // Pulisce il buffer dal \n di scanf
    printf("Problema: "); 
    fgets(t.descrizione, 100, stdin); 
    t.descrizione[strcspn(t.descrizione,"\n")] = 0; // Rimuove il "a capo" catturato
    
    strcpy(t.stato, "APERTO"); // Stato iniziale
    tickets[ticket_count++] = t; 
    saveTickets();
    
    printf(COLOR_GREEN "Inviato.\n" COLOR_RESET); system("pause");
}

void showUserTickets() {
    // Altro Menu in Live Refresh
    while(1) {
        loadTickets(); 
        loadData();
        printHeader("I MIEI TICKET (LIVE)");
        bool found = false;
        
        for(int i=0; i<ticket_count; i++) {
            // Associa l'ID del dispositivo indicato nel ticket al dispositivo reale nell'array
            int dIdx=-1; 
            for(int j=0; j<device_count; j++) {
                if(devices[j].id==tickets[i].device_id) dIdx=j;
            }
            
            // Stampa il ticket solo se il dispositivo associato è del currentUser
            if(dIdx!=-1 && strcmp(devices[dIdx].owner, currentUser.username)==0) {
                found=true;
                char *c = COLOR_RED; 
                if(strcmp(tickets[i].stato,"RISOLTO")==0) c=COLOR_GREEN; 
                else if(strcmp(tickets[i].stato,"IN LAVORAZIONE")==0) c=COLOR_YELLOW;
                
                printf("#%d %-10s %s%s" COLOR_RESET " - %s\n", tickets[i].id, devices[dIdx].tipo, c, tickets[i].stato, tickets[i].descrizione);
            }
        }
        if(!found) printf("Nessuna segnalazione.\n");
        printDivider(); 
        
        printf("\nPremi INVIO per uscire...");
        time_t s = time(NULL); int x=0;
        while(difftime(time(NULL), s) < 5) { 
            if(_kbhit()) { 
                if(_getch()=='\r') { x=1; break; } 
            } 
        }
        if(x) break;
    }
}

void leaveFeedback() {
    printHeader("FEEDBACK");
    Feedback f; 
    strcpy(f.username, currentUser.username);
    
    printf("Voto (1-5): "); scanf("%d", &f.rating);
    getchar(); 
    
    printf("Commento: "); 
    fgets(f.comment, 100, stdin); 
    f.comment[strcspn(f.comment,"\n")]=0;
    
    // Salva il feedback in un file separato (in modalità append)
    FILE *fp=fopen(FILE_FEEDBACK, "a"); 
    if(fp) { 
        fprintf(fp,"%s,%d,%s\n", f.username, f.rating, f.comment); 
        fclose(fp); 
    }
    printf(COLOR_GREEN "Grazie.\n" COLOR_RESET); system("pause");
}

// ==========================================
// --- FUNZIONI AMMINISTRATORE (TECNICO) ---
// ==========================================

void showSystemStats() {
    // Loop Live per il tecnico
    while(1) {
        loadData();
        printHeader("STATISTICHE ADMIN (LIVE)");
        int ad = 0; 
        float tc = 0;
        
        // Calcola in tempo reale il carico generale di TUTTA la rete domotica
        for(int i=0; i<device_count; i++) {
            if(devices[i].stato && devices[i].consumo_kwh>0) { 
                ad++; 
                tc += devices[i].consumo_kwh; 
            }
        }
        printf("Dispositivi Attivi: %d\nCarico Rete: %.2f kW\n", ad, tc);
        printDivider();
        
        printf("Feedback:\n");
        FILE *fp=fopen(FILE_FEEDBACK,"r");
        if(fp) {
            char l[200], u[30], c[100]; int r;
            // Legge i feedback inviati dagli utenti
            while(fgets(l,200,fp)) { 
                sscanf(l,"%[^,],%d,%[^\n]",u,&r,c); 
                printf("%s: %d/5 %s\n",u,r,c); 
            }
            fclose(fp);
        }
        
        printf("\nPremi INVIO per uscire...");
        time_t s = time(NULL); int x=0;
        while(difftime(time(NULL), s) < 5) { if(_kbhit()) { if(_getch()=='\r') { x=1; break; } } }
        if(x) break;
    }
}

void adminPanel() {
    int s = -1;
    // Loop Live del pannello di assistenza tecnica
    while(1) {
        loadTickets(); 
        loadData();
        printHeader("TICKET ADMIN (LIVE)");
        
        // Elenca tutti i ticket aperti nel sistema
        for(int i=0; i<ticket_count; i++) {
            char own[30]="?"; 
            // Risale al proprietario tramite l'ID del dispositivo segnato nel ticket
            for(int j=0; j<device_count; j++) {
                if(devices[j].id==tickets[i].device_id) strcpy(own, devices[j].owner);
            }
            
            char *c=COLOR_RED; 
            if(strcmp(tickets[i].stato,"RISOLTO")==0) c=COLOR_GREEN; 
            else if(strcmp(tickets[i].stato,"IN LAVORAZIONE")==0) c=COLOR_YELLOW;
            
            printf("#%d (%s) %s%s" COLOR_RESET ": %s\n", tickets[i].id, own, c, tickets[i].stato, tickets[i].descrizione);
        }
        printDivider(); 
        
        printf("1. Modifica Stato\n0. Indietro\n> "); 
        
        // Custom Input con Timeout all'interno della funzione per permettere il Live Refresh
        time_t start = time(NULL); 
        int input = -1;
        while(difftime(time(NULL), start) < 5) {
            if(_kbhit()) {
                char ch = _getch();
                if(ch >= '0' && ch <= '9') { 
                    input = ch - '0'; 
                    printf("%d\n", input); 
                    break; 
                }
            }
        }

        if (input == 0) break;
        if (input == 1) {
            int tid; printf("ID Ticket: "); scanf("%d", &tid);
            
            // Cerca l'indice nell'array corrispondente all'ID digitato
            int idx=-1; 
            for(int i=0; i<ticket_count; i++) {
                if(tickets[i].id==tid) idx=i;
            }
            
            if(idx!=-1) {
                printf("1. LAVORAZIONE 2. RISOLTO > "); 
                int x; scanf("%d", &x);
                if(x==1) strcpy(tickets[idx].stato, "IN LAVORAZIONE"); 
                else if(x==2) strcpy(tickets[idx].stato, "RISOLTO");
                saveTickets(); // Salva lo stato modificato sul file
            }
        }
    }
}