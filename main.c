/*
controllo memoria, aggiungere a CFLAGS:
-fsanitize=address


controllo su heap:
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./Progetto <./archivio_materiali/test_cases_pubblici/example.txt


per evitari problemi di OS se serve tanto stack:
ulimit -s unlimited 

per vedere tempo impegato dal programma:
    time ./Progetto
con un filo di info in più su page fault(cache) e massimo di byte residenti
    /usr/bin/time ./Progetto
con precisione ancora superiore:
    valgrind --tool=callgrind ./programma
    sputa fuori un file del tipo calgrind.out.PID 
    da leggere con kcachegrind callgrind.out.PID  (pid omissibile sse c'è un unico file)


per vedere memoria:
    valgrind --tool=massif ./programma
    sputa fuori un file del tipo massif.out.PID 
    da leggere con massif-visualizer massif.out.PID


per viusalizzare le differenze tra output reale e output desiderato
    diff ./pubblic_output ./program_output
    ritorna solo le righe diverse

un tool grafico per viusalizzare le differenze è meld
    meld ./pubblic_output ./program_output

*/
#include <stdio.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#define REC_LEN 100001    
#define MAG_LEN 100001    
#define NAME_LEN 32
#define ING_LEN 16
//numeri primi distanti da potenze di 2
//23, 47, 97 ,193, 383

//(*pPtr).x  // Equivalente a pPtr->x

//nodo ingrediente appartenente a una lista di ingredienti di una ricetta


typedef struct t_nodo_ingrediente{

    char nome[NAME_LEN];
    int qta;
    struct t_nodo_ingrediente *next;

}t_nodo_ingrediente;



//nodo ricetta che apparterrà a una hash table concatenata
typedef struct t_ricetta{

    char nome[NAME_LEN];
    t_nodo_ingrediente *lista_ingredienti;
    long long int peso;
    struct t_ricetta *next;

}t_ricetta;

//nodo lotto apparterrà a una lista di liste dove la prima lista rappresenta l'ingrediente (chiamato ripiano per comodità), la seconda più interna i lotti
typedef struct t_lotto{
    //char nome[NAME_LEN];
    int scadenza;
    int qta;
    struct t_lotto *next;
    //struct t_lotto *prev; //è realmente necessario? secondo me no tanto non ho la stretta necessità di scorrerla al contrario
}t_lotto;

typedef struct t_ripiano{
    char nome[NAME_LEN];
    long long int qta_tot;
    struct t_ripiano *next;
    t_lotto *lotti;
    //struct t_ripiano *prev; //è realmente necessario?

}t_ripiano;

//rappresenta un ordine 
typedef struct t_ordine{
    t_ricetta *ricetta;
    //char nome[NAME_LEN];
    //char *nome;
    int qta;
    int data;
    struct t_ordine *next;
    //struct t_ordine *prev; //è realmente neccessario?
}t_ordine;

typedef struct t_queue{
    t_ordine *head;
    t_ordine *tail;
}t_queue;

//funzioni di supporto

int hash(char *stringa, int m){
    //printf("Funzione hash\n"); //printf da eliminare

    
    int indice=0;
    int i=0;

    /*
    ['0', ...,'9']->[0,...,9]
    ['A', ...,'Z']->[10,...,35]
    '_'->36
    ['a', ...,'z']->[37,...,62]
    in totale 63 caratteri
    */
    while(stringa[i]!='\0'){
        char c=stringa[i];
        
        if(c>='0'&&c<=9){
            c-='0';
        }else if(c>='A'&&c<='Z'){
            c=c-'A'+ 10;
        }else if(c=='c'){
            c=36;
        }else if(c>='a'&&c<='z'){
            c=c-'a'+37;
        }
        
        indice+=(int)c;
        i++;
    }

    indice=indice%m;
    return indice;
}

void elimina_scaduti(t_ripiano *ripiano, int t){
    //printf("Funzione elimna_scaduti\n"); //printf da eliminare
    t_lotto *next_lotto;

    //finche (il ripiano ha lotti) && (il primo lotto in lista(il più vecchio)è scaduto (la scadenza è l'istante di tempo a partire dal quale il lotot è scaduto))
    while((ripiano->lotti!=NULL) && (ripiano->lotti->scadenza<=t)){

                ripiano->qta_tot-=(long long int)ripiano->lotti->qta; //toglie dalla quantità totale del ripiano la quantià del lotto scaduto
                //elimina il lott
                next_lotto=ripiano->lotti->next;
                free(ripiano->lotti);
                ripiano->lotti=next_lotto;
    }

}

int trova_ricetta(t_ricetta *ricettario[REC_LEN], char *nome_ricetta, t_ricetta **prec_rec, t_ricetta **cur_rec, int *indice){


        //printf("Funzione trova_ricetta\n"); //printf da eliminare
        /*
        ritorna zero se non trova la ricetta, cur sarà NULL e a quel punto prec_rec, se diverso da NULL rappresenta l'ultimo nodo valido 
        ritorna uno se la trova, cur sarà il nodo prec il suo precedente

        */
        *indice=hash(nome_ricetta, REC_LEN);  //da quello estraiamo con una funzione di hash un indice sulla tabella
        //printf("La funzione di hash ha generato l'indice %d\n", *indice); //printf da eliminare

        *cur_rec=ricettario[*indice];
        *prec_rec=NULL;


        while((*cur_rec!=NULL)&&(strcmp(nome_ricetta, (*cur_rec)->nome)!=0)){
            *prec_rec=*cur_rec;
            *cur_rec=(*cur_rec)->next;
        }
        if(*cur_rec==NULL){
            return 0;
        }else{
            return 1;
        }


        /*
        if(ricettario[indice]==NULL){
            //se la lista è vuota direttamente inserisco in testa
            cur_rec=ricettario[indice]=calloc(1, sizeof(t_ricetta));
        }else{
            //altrimenti arrivo alla fine della cdoa
            cur_rec=ricettario[indice];
            if((strcmp(cur_rec->nome, nome_ricetta))==0){
                char buffer[256];
                do{
                    fgets(buffer, sizeof(buffer), stdin);
                }while(buffer[strlen(buffer)-1]!='\n');
                return 1;   //se esiste già una ricetta con lo stesso nome il comando viene ignorato
            }

            while(cur_rec->next!=NULL){
                cur_rec=cur_rec->next;
                if((strcmp(cur_rec->nome, nome_ricetta))==0){
                    char buffer[256];
                    do{
                        fgets(buffer, sizeof(buffer), stdin);
                    }while(buffer[strlen(buffer)-1]!='\n');

                    return 1;
                }

            }
            
        }
        */

}

int trova_ingrediente(t_ripiano *magazzino[MAG_LEN], char *nome_ingrediente, t_ripiano **prec_ripiano, t_ripiano **cur_ripiano, int *indice){
    //printf("Funzione trova_ingrediente\n"); //printf da eliminare

    *indice=hash(nome_ingrediente, MAG_LEN);    //calcola l'hash per il magazzino basandoti sul nome (dare MAG_LEN come parametro)
    *cur_ripiano = magazzino[*indice];
    *prec_ripiano=NULL;

    //int flag_primo_ripiano=1; 


    //individua se è gia presente il ripiano per quei lotti
    while( (*cur_ripiano!=NULL) && (strcmp((*cur_ripiano)->nome, nome_ingrediente)!=0) ){
        *prec_ripiano=(*cur_ripiano);
        *cur_ripiano=(*cur_ripiano)->next;
    }

    //alla fine cur ripiano o è arrivato alla fine della lista dei ripiani (N.B.: la lista dei ripiani può essere simpy empty), e prec_ripiano è l'ultimo nodo valido
    //oppure cur punta al ripiano corrispondente a quel tipo di lotto       
    //se il puntatore è nullo{
    if((*cur_ripiano)!=NULL){
        return 1; //se l'ingrediente è stato trovato
    }else{
        return 0; //se l'ingrediente non è stato trovato
    }


}

int prepara_ordine(t_ordine *ordine, t_ripiano *magazzino[23], int t){

    //printf("Funzione prepara_ordine\n"); //printf da eliminare

    /*
    la funzione come suggerisce il nome prepara gli ordini, o meglio nello specifico
    controlla se ci sono tutti gli ingredienti necessari in maggazino, e se ci sono gli elimina ritornando 1, 
    ritorna 0 se invece non ci sono ingredienti a sufficienza 

    N.B: la gestione delle liste pronto-attesa non è gestita poichè dipende da cosa bisgona fare
    
    l'idea di base è quella di prendere l'ordine, scorrere la lista di ingredienti necessaria e controllare per ognuno se qta_tot(nel ripiano)>=qta_ingrediente*qta_ordine

    c'è una scelta da fare ovvero se salvarsi o meno i ripiani corrispondenti agli ingredienti in qualche sorta di struttura dati. 
    scelta che secondo me ha senso poichè un array di puntatori lungo 128 occupa un 1KiB ed è locale nella funzione
    
    a questo punto se ottengo solo match in tutti gli ingredienti, vado effettivamente ad eliminare gli ingredienti.
    */

    //factor serve per aumentare la dimensione del vettore degli ingredienti, fill_level per sapere quanto ho riempito tale vettore, indice per capire in che punto della hash table è salvato il ripiano
    int fill_level=0, indice;     

    //necessità ingrediente idndica quanto ingrediente mi serve ancora per preparare la ricetta, ovviamente viene inizializzato a qta_ingrediente*qta_ordine e viene decrementato ogni volta che prendo elementi da un lotto in magazzino, salvo subito quanti dolci devo preparare perché mi servirà più volte
    long long int necessita_ingrediente[ING_LEN], numero_dolci=ordine->qta;  
    

    //array di puntatori a t_ripiano, conterranno i ripiani degli ingredienti e i rispettivi predecessori(NULL se il ripiano è il primo della lista)
    t_ripiano *array_ingredienti[ING_LEN], *array_prec[ING_LEN]; 
    
    //salvo anche un puntatore per controllare i vari ingredienti della ricetta da preparare
    t_nodo_ingrediente *cur_ing=ordine->ricetta->lista_ingredienti; //facciamo puntare a cur_ing il primo ingrediente della ricetta (al più NULL)
    


    //controllo presenza di tutti gli ingredienti e costruzione puntori ricette e necessita 
    while(cur_ing!=NULL){
        

        if(trova_ingrediente(magazzino, cur_ing->nome, &(array_prec[fill_level]), &(array_ingredienti[fill_level]), &indice)==0){
            return 0;
        }else{

            //se ho trovato l'ingrediente non è detto ce ne sia abbastanza di non scaduto
            elimina_scaduti(array_ingredienti[fill_level], t);  //elimino eventuali lotti scaduti
            long long int qta_ripiano=(array_ingredienti[fill_level])->qta_tot; //salvo quanto ingrediente c'è nel ripiano
            
            if(qta_ripiano==0){
                //se una volta eliminati gli scaduti non ci sono lotti validi
                //elimina il ripiano
                t_ripiano *next_ripiano=array_ingredienti[fill_level]->next;
                if(array_prec[fill_level]!=NULL)
                    array_prec[fill_level]->next=next_ripiano; 
                else{
                    magazzino[indice]=next_ripiano;
                }


                free(array_ingredienti[fill_level]);

                //libero l'area puntata dalle tre stutture di supporto
                
                return 0;    //la ricetta non può essere preparata

            }

            necessita_ingrediente[fill_level]=numero_dolci*cur_ing->qta;

            if(necessita_ingrediente[fill_level]>qta_ripiano){
                //se non ho ingrediente a sufficienza la ricetta non può essere preparata
                //libero l'area puntata dalle tre stutture di supporto
                return 0;
            }

            fill_level++;
            assert(fill_level<ING_LEN);
            cur_ing=cur_ing->next;
        }
    }


    //se esce dal ciclo vuol dire che ho tutti gli ingredienti necessari
    for(int i=0; i<fill_level;i++){
        //itero sui vari ripiani/scaffali
        array_ingredienti[i]->qta_tot -= necessita_ingrediente[i]; //segno nel ripiano che sto togliendo la quantita che mi serve
        //printf("Sto cercando l'ingrediente: %s\n", array_ingredienti[i]->nome); //printf da eliminare
        t_lotto *cur_lotto=array_ingredienti[i]->lotti; //creo un puntatore al primo lotto dell'ingrediente
        //cur lotto->qta fa un bel segfault
        //printf("\n\nindirizzo necesità ingrediente: %p\n", &(necessita_ingrediente[i]));  //printf da eliminare
        //printf("\nindirizzo cur_lotto: %p\n", cur_lotto);  //printf da eliminare

        while(cur_lotto->qta<necessita_ingrediente[i]){
            necessita_ingrediente[i]-=cur_lotto->qta;
            
            //eliminazione nodo in testa
            array_ingredienti[i]->lotti=cur_lotto->next;
            free(cur_lotto);
            cur_lotto=array_ingredienti[i]->lotti; 

            //se ho eliminato tutti i lotti dello scaffale cur_lotto=NULL, al prossimo ciclo va in crush, in oltre va eliminato lo scaffale

            //printf("\nindirizzo cur_lotto: %p\n", cur_lotto);  //printf da eliminare
            
        }
        //mi resta un ultimo lotto per soddifare la necessita di ingrediente
        //il lottosara  di dimensione pari alla richiesta (e potrei dover eliminare il ripiano), oppure di dimensione superiore
        if(cur_lotto->qta>necessita_ingrediente[i]){
            //se il lotto ha quantita superiore a quella necessaria prelevo dal lotto (e passo al prossimo ingrediente da prelevare in magazzino)
            cur_lotto->qta -= necessita_ingrediente[i];
        }else{
            //se l'ultimo lotto ha esattamente la quantità che mi manca elimino anche quello
            array_ingredienti[i]->lotti=cur_lotto->next; 
            free(cur_lotto);
            cur_lotto=array_ingredienti[i]->lotti; 
            if(cur_lotto==NULL){

            //se cur_lotto è arrivato alla fine della lista dei lotti elimina il ripiano(ingrediente) dal magazzino
                t_ripiano *next_ingrediente=array_ingredienti[i]->next;
                if(array_prec[i]!=NULL)
                    array_prec[i]->next=next_ingrediente;
                else{
                    //sto magazzino di indice puzza altamente di cazzo, e ho ragione
                    magazzino[hash(array_ingredienti[i]->nome, MAG_LEN)]=next_ingrediente;
                }

                free(array_ingredienti[i]);
            }
        }


    }

    
    

    
    return 1;

}



//funzioni di distruzione

void distuggi_ricettario(t_ricetta *ricettario[REC_LEN]){
    
    for(int i=0; i<REC_LEN; i++){
        //itera sulle varie liste della hash
        while(ricettario[i]!=NULL){

            while((ricettario[i]->lista_ingredienti)!=NULL){
                t_nodo_ingrediente *next_ing=ricettario[i]->lista_ingredienti->next; //salvo il prossimo nodo ingrediente
                free(ricettario[i]->lista_ingredienti); //elimino il primo nodo in lista
                ricettario[i]->lista_ingredienti=next_ing;
            }


            t_ricetta *next_rec=ricettario[i]->next; //salva il prossimo nodo ricetta
            free(ricettario[i]);
            ricettario[i]=next_rec;
        }
    }
}

void distuggi_magazzino(t_ripiano *magazzino[MAG_LEN]){

    for(int i=0; i<MAG_LEN; i++){
        //itera sulle varie liste della hash
        while(magazzino[i]!=NULL){

            while((magazzino[i]->lotti)!=NULL){
                t_lotto *next_lotto=magazzino[i]->lotti->next; //salvo il prossimo nodo lotto
                free(magazzino[i]->lotti); //elimino il primo nodo in lista
                magazzino[i]->lotti=next_lotto;
            }


            t_ripiano *next_ripiano=magazzino[i]->next; //salva il prossimo nodo ricetta
            free(magazzino[i]);
            magazzino[i]=next_ripiano;
        }
    }
}

void distuggi_liste(t_queue ready_list, t_queue wait_list){
    //distruzione lista wait
    t_ordine *next_order;
    while (wait_list.head!=NULL)
    {
        next_order=wait_list.head->next;
        free(wait_list.head);
        wait_list.head=next_order;
    }
    wait_list.tail=NULL;

    //distruzione lista ready
    while (ready_list.head!=NULL)
    {
        next_order=ready_list.head->next;
        free(ready_list.head);
        ready_list.head=next_order;
    }
    ready_list.tail=NULL;

}


//funzioni di visualizzazione

void visualize_ricettario(t_ricetta *ricettario[REC_LEN]){
    printf("Ecco il ricettario:\n");
    for(int i=0; i<REC_LEN; i++){
        printf("\n\nRiga: %d (indirizzo hash: %p)\n", i, ricettario[i]);
        //itera sulle varie liste della hash
        t_ricetta *cur_rec=ricettario[i];

        while(cur_rec!=NULL){          
            printf("\nRicetta: %s (posizione in mem: %p)\n", cur_rec->nome, cur_rec);

            t_nodo_ingrediente *cur_ing=cur_rec->lista_ingredienti;
            if(cur_rec->lista_ingredienti!=NULL){
                printf("Posizione in memoria primo ingrediente: %p\n", cur_rec->lista_ingredienti);
                printf("Ingredienti:\n");
            }else{
                printf("Ricetta senza ingredienti\n");
            }

            while(cur_ing!=NULL){
                printf("%s %d \t\t(posizione: %p, next: %p)\n", cur_ing->nome, cur_ing->qta, cur_ing, cur_ing->next);
                //printf("Prossimo ingrediente in posizione: %p\n", cur_ing->next);

                cur_ing=cur_ing->next;
            }

            printf("Peso totale: %lld\n", cur_rec->peso);
            if(cur_rec->next!=NULL){
                printf("Prossimo nodo ricetta in posizione: %p\n\t\t|\n\t\tV", cur_rec->next);
            }else{
                printf("Ultimo nodo in lista\n");
            }

            cur_rec=cur_rec->next;
        }
    }

    /*
    char nome_ricetta[256];
    int flag=1;

    utile per controllare trova_ricetta
    while(flag){
        printf("\nInserire il nome della ricetta da cercare (quit per uscire): ");
        scanf("%s", nome_ricetta);
        if(strcmp(nome_ricetta, "quit")==0){
            printf("Fine ricerca ricette\n");
            flag=0;
        }else{
                t_ricetta *prec_rec=NULL, *cur_rec=NULL;
                int indice=-1;

                if(trova_ricetta(ricettario, nome_ricetta, &prec_rec, &cur_rec, &indice)==0){
                    printf("\nricetta non trovata");
                }else{
                    printf("\n La ricetta si trova alla riga %d della tabella di hash\n", indice);
                    if(prec_rec==NULL){
                        printf("si trova in testa, all'indirizzo: %p\n", cur_rec);
                    }else{
                        printf("si trova all'indirizzo: %p e il suo predecessore è %s (%p)\n", cur_rec, prec_rec->nome, prec_rec);

                    }
                }


        }
    }
    */
}

void visualize_magazzino(t_ripiano *magazzino[MAG_LEN], int t){

    printf("Ecco il magazzino:\n");
    for(int i=0; i<MAG_LEN; i++){
        printf("\n\nRiga: %d (indirizzo hash: %p)\n", i, magazzino[i]);
        //itera sulle varie liste della hash
        t_ripiano *cur_ripiano=magazzino[i];

        while(cur_ripiano!=NULL){          
            printf("\nRipiano: %s (posizione in mem: %p)\n", cur_ripiano->nome, cur_ripiano);
            printf("\nQuantità totale ingrediente: %lld\n", cur_ripiano->qta_tot);
            int totale=cur_ripiano->qta_tot;


            t_lotto *cur_lotto=cur_ripiano->lotti;
            if(cur_ripiano->lotti!=NULL){
                printf("Posizione in memoria primo Lotto: %p\n", cur_ripiano->lotti);
                printf("Lotti:\n");
            }else{
                printf("\n\n!!!ERRORE!!! Ripiano senza lotti\n\n\n");
            }

            while(cur_lotto!=NULL){
                printf("qta: %d; scadenza: %d \t\t(posizione: %p, next: %p)", cur_lotto->qta, cur_lotto->scadenza, cur_lotto, cur_lotto->next);
                //printf("Prossimo ingrediente in posizione: %p\n", cur_lotto->next);
                totale-=cur_lotto->qta;
                if(cur_lotto->scadenza<t){
                    printf("\t(scaduto)\n");
                }else{
                    printf("\n");
                }
                cur_lotto=cur_lotto->next;
            }

            if(totale!=0){
                printf("\n\n\n!!!ERRORE NELLA SOMMA TOTALE DEL RIPIANO!!!\n\n\n");
            }

            if(cur_ripiano->next!=NULL){
                printf("Prossimo nodo ripiano in posizione: %p\n\t\t|\n\t\tV\n", cur_ripiano->next);
            }else{
                printf("Ultimo nodo in lista\n");
            }

            cur_ripiano=cur_ripiano->next;
        }
    }

    /*

    //utile per verificare il corretto funzionamento di trova_ingrediente
    char nome_ingrediente[256];
    int flag=1;

    while(flag){
        printf("\nInserire il nome dell'ingrediente(ripiano) da cercare (quit per uscire): ");
        scanf("%s", nome_ingrediente);
        if(strcmp(nome_ingrediente, "quit")==0){
            printf("Fine ricerca ingredienti\n");
            flag=0;
        }else{
                t_ripiano *prec_ripiano=NULL, *cur_ripiano=NULL;
                int indice=-1;
                printf("\n");
                if(trova_ingrediente(magazzino, nome_ingrediente, &prec_ripiano, &cur_ripiano, &indice)==0){
                    printf("\nIngrediente(ripiano) non trovato");
                }else{
                    printf("\n L'ingrediente si trova alla riga %d della tabella di hash\n", indice);
                    if(prec_ripiano==NULL){
                        printf("si trova in testa, all'indirizzo: %p\n", cur_ripiano);
                    }else{
                        printf("si trova all'indirizzo: %p e il suo predecessore è %s (%p)\n", cur_ripiano, prec_ripiano->nome, prec_ripiano);

                    }
                }


        }
    }
    */
}

void visualize_liste(t_queue ready_list, t_queue wait_list){

    t_ordine *cur_ordine=ready_list.head;
    printf("\nOrdini pronti (head=%p, tail=%p):\n\n", ready_list.head, ready_list.tail);
    while (cur_ordine!=NULL)
    {
        printf("%d %s, data=%d (Posizione memoria: %p, Prossimo ordine:%p)\n", cur_ordine->qta, cur_ordine->ricetta->nome, cur_ordine->data, cur_ordine, cur_ordine->next);
        cur_ordine=cur_ordine->next;
        if(cur_ordine!=NULL){
            printf("\t\t|\n\t\tV\n");
        }
    }
    

    //viusalizzazione lista ready
    printf("\n\nOrdini in attesa (head=%p, tail=%p):\n", wait_list.head, wait_list.tail);
    cur_ordine= wait_list.head;
    while (cur_ordine!=NULL)
    {
        printf("%d %s, data=%d (Posizione memoria: %p, Prossimo ordine:%p)\n", cur_ordine->qta, cur_ordine->ricetta->nome, cur_ordine->data, cur_ordine, cur_ordine->next);
        cur_ordine=cur_ordine->next;
        if(cur_ordine!=NULL){
            printf("\t\t|\n\t\tV\n");
        }
    }

}

//funzioni associate a comandi 

int add_rec(t_ricetta *ricettario[REC_LEN]){

        

        char nome_ricetta[256];
        int indice;

        if((scanf("%s", nome_ricetta))!=1){
            //leggiamo come primo argomento del comando aggiung_ricetta il nome della nuova ricetta
            printf("Errore nella lettura del nome della ricetta in add_rec\n");
            return -2;            
        } 

        assert(strlen(nome_ricetta)<=NAME_LEN);  //assert da eliminare

        //printf("%zu\n", strlen(nome_ricetta)); //printf da eliminare

        /*
        indice=hash(nome_ricetta, REC_LEN);  //da quello estraiamo con una funzione di hash un indice sulla tabella
        printf("La funzione di hash ha generato l'indice %d\n", indice); //printf da eliminare
        t_ricetta *cur_rec; //cur_recsore che servirà a trovare il primo elemento libero della lista concatenata

        if(ricettario[indice]==NULL){
            //se la lista è vuota direttamente inserisco in testa
            cur_rec=ricettario[indice]=calloc(1, sizeof(t_ricetta));
        }else{
            //altrimenti arrivo alla fine della cdoa
            cur_rec=ricettario[indice];
            if((strcmp(cur_rec->nome, nome_ricetta))==0){
                char buffer[256];
                do{
                    fgets(buffer, sizeof(buffer), stdin);
                }while(buffer[strlen(buffer)-1]!='\n');
                return 1;   //se esiste già una ricetta con lo stesso nome il comando viene ignorato
            }

            while(cur_rec->next!=NULL){
                cur_rec=cur_rec->next;
                if((strcmp(cur_rec->nome, nome_ricetta))==0){
                    char buffer[256];
                    do{
                        fgets(buffer, sizeof(buffer), stdin);
                    }while(buffer[strlen(buffer)-1]!='\n');

                    return 1;
                }

            }
            
            cur_rec->next=calloc(1,sizeof(t_ricetta)); //collego il nuovo nodo creato alla lista
            cur_rec=cur_rec->next; //e faccio puntare al cur_recsore il nodo appena creato
        }

        //cur_rec->next=NULL;                   //sottointeso in calloc
        //cur_rec->peso=0;                      //sottointeso in calloc
        //cur_rec->lista_ingredienti=NULL;      //sottointeso in calloc
        
        strcpy(cur_rec->nome, nome_ricetta);    
        */

        //inizio codice modificato
        t_ricetta *cur_rec, *prec_rec;
        if(trova_ricetta(ricettario, nome_ricetta, &prec_rec, &cur_rec, &indice)==1){
            char buffer[256];
                do{
                    if(fgets(buffer, sizeof(buffer), stdin)==0){
                        assert(1==1);
                    }
                }while(buffer[strlen(buffer)-1]!='\n');
                return 1;   //se esiste già una ricetta con lo stesso nome il comando viene ignorato
        }else{
            if(prec_rec!=NULL){
                prec_rec->next=cur_rec=calloc(1,sizeof(t_ricetta));
            }else{
                ricettario[indice]=cur_rec=calloc(1,sizeof(t_ricetta));
            }
            strcpy(cur_rec->nome, nome_ricetta);
        }

        //fine codice modificato



        //se si vuole ottimizzare lo spazio nei nodi con nome va modificato calcolando la lunghezza effettiva di nome ricetta, eseguire una malloc e fare puntare al puntatore nome (usato al posto dell'array nome)

        //ora vanno aggiunti gli ingredienti con il relativo peso e calcolato il peso totale della ricetta, per non doverlo ricalcolare ogni volta che arriva il corriere
        char ch;
        char nome_ingrediente[256];
        int quantita;
        t_nodo_ingrediente *ptr_ing;
        int check_scanf=2;
        
        if(((ch = getchar())!=EOF)&&(ch!='\n')&&((check_scanf=scanf("%s %d", nome_ingrediente, &quantita))==2)){

            assert(strlen(nome_ingrediente)<=NAME_LEN);
            cur_rec->lista_ingredienti=ptr_ing=malloc(sizeof(t_nodo_ingrediente)); //associo alla lista degli ingredienti della ricetta il primo nodo e faccio puntare tale nodo a un nuovo cur_recsore ptr_ing
            ptr_ing->qta=quantita;
            cur_rec->peso += (long long int)quantita;
            strcpy(ptr_ing->nome, nome_ingrediente);

            //faccio un importante assunzione per non rallentare troppo la lettura ossia che i comandi terminino con l'ultimo argomento sefuito da un '\n' senza eventuali zeri in mezzo
            while(((ch = getchar())!=EOF)&&(ch!='\n')&&((check_scanf=scanf("%s %d", nome_ingrediente, &quantita))==2)){
                ptr_ing->next=malloc(sizeof(t_nodo_ingrediente));
                ptr_ing=ptr_ing->next;
                ptr_ing->qta=quantita;
                cur_rec->peso += (long long int)quantita;
                strcpy(ptr_ing->nome, nome_ingrediente);
            }

            ptr_ing->next=NULL;
        }


        //breve controllo dell'assunzione fatta sugli spazi a fine riga
        if(check_scanf!=2){
            printf("\n\n!!!Assunzioni su formattazione input aggiungi ricetta errate!!!\n\n");
            return -1;
        }


        return 0;
}

int rem_rec(t_ricetta *ricettario[REC_LEN],t_queue ready_list,t_queue wait_list){

    /*
    la funzione ritorna: 
        0 se la ricetta è stata eliminta
        1 se ci sono ordini in sospeso
        2 se non presente
        qualunque altro valore negativo rappresenta un errore


    ci sono due modi di operare

    OPZIONE 1: si guarda prima nel ricettario se la ricetta sia presente, se no si ritorna 2 (ricetta non presente)
    se è presente a quel punto bisogna salvarsi il puntatore all'oggetto ricetta e il suo predecessore(poiché sllist),
    controllare tra gli ordini se ci sia qualche ordine presente e a quel punto eventualmente eliminare(return 0) o no (return 1)

    PRO: (se le code sono lunghe e le hash meno si velocizza)
    CONTRO: (devo tenermi dietro due puntatori, e l'assunzione pasticceria reale potrebbe essere errato)

    OPZIONE 2: controllare se la ricetta sia presente in qualche ordine(ret 1), e a quel punto se non ci sono ordini in attesa controllare se è presente
    nel ricettario.

    PRO: facile da implementare
    CONTRO: se ho molti elementi in coda rallenta tutto

    
    scelgo OPZIONE1
    */
    
    t_ricetta *del_prec;    //puntatore all'elemento precedente a quello da eliminare
    t_ricetta *del;         //puntatore all'elemento da eliminare
    //int flag_first=0;         //indica se l'oggetto da puntare è il primo della lista
    int indice;
    t_ordine *cur;          //serve a scorrere le liste con gli ordini
    char nome[256];

    if(scanf("%s", nome)!=1){
        printf("Errore nella lettura nome ricetta da eliminare\n");//legge da input il nome della ricetta da eliminare
    }

    assert(strlen(nome)<=NAME_LEN);

    /*
    indice=hash(nome, REC_LEN);// indice=hash()
    if(ricettario[indice]!=NULL){
    // se non vuoto 
        del=ricettario[indice];
        if((strcmp(del->nome, nome))==0){
            //accede al primo elemento della lista concatenata se il nome della ricetta combacia    
            flag_first=1;
        }else{
            del_prec=ricettario[indice];
            del=del->next;
            while((del!=NULL)&&((strcmp(del->nome, nome))!=0)){
                //finche del è non nulla e il nome non combacia avanza nella lista di ricette
                del_prec=del_prec->next;
                del=del->next;
            }

            if(del==NULL)
                return 2; //se del è nullo vuol dire che sono arrivato alla fine della lista e la ricetta non presente
        }
    }else
        return 2;
    */

    //inizio del codice modificato(ce ne sarà altro con //)
    if(trova_ricetta(ricettario, nome, &del_prec, &del, &indice)==0){
        return 2; //se non ho trovato la ricetta
    }else
    //fine del codice modificato
    
    //printf("Ricetta %s trovata alla riga %d della tabella di hash con indirizzo: %p\n", nome, indice, del); //printf da eliminare

    //a questo punto la ricetta è presente nel ricettario, è puntata da del e il suo predecessore da del_prec a meno che non sia il primo della lista e in tal cao c'è un flag

    //ora bisogna scorrere le due liste
    //si suppone che le code implementate in questo modo particolare puntino a NULL se sono l'ultimo elemento in coda
    cur=ready_list.head;
    while(cur!=NULL){
        if(strcmp(cur->ricetta->nome, nome)==0)
            return 1;
        else
            cur=cur->next;
    }


    cur=wait_list.head;
    while(cur!=NULL){
        if(strcmp(cur->ricetta->nome, nome)==0)
            return 1;
        else
            cur=cur->next;
    }
    
    //se la funzione non ha ancora restituito niente, signigica che la ricetta è nel ricettario e non ci sono ordini associati in attesa
    t_nodo_ingrediente *next_ingr;

    //libero la memoria associata alla  lista degli ingredienti (di fatto la svuoto)
    while((del->lista_ingredienti)!=NULL){
        //finchè di fatto ci sono ingredienti nella lista 
        next_ingr=del->lista_ingredienti->next; //salvo in next_ingr l'area di memoria associata al nodo successivo
        free(del->lista_ingredienti);  //libero l'area di memoria associata al primo nodo
        del->lista_ingredienti=next_ingr; //faccio puntare alla lista degli ingredienti il nodo successivo
        
    }


    t_ricetta *next_rec=del->next; //salvo del->next
    free(del); //una volta svuotata la lista di ingredienti libero la memoria della ricetta individuata

    if(del_prec==NULL){
        //sono nel caso ricetta a inizio lista
        ricettario[indice]=next_rec;
    }else{
        del_prec->next=next_rec; //metto come parametro next del nodo precedente il nodo successivo a quello da eliminare
    }
    return 0;
}

int rifornimento(t_ripiano *magazzino[MAG_LEN], t_queue *ready_list, t_queue *wait_list, int t){

    /*
    il comando prevede una serie di triplette <nome_ing> <qta> <scadenza>
    */
    char ch;
    char nome_ingrediente[256];
    int quantita, scadenza;
    int check_scanf=3;

    //finche non è finito l'input{
    while(((ch = getchar())!=EOF)&&(ch!='\n')&&((check_scanf=scanf("%s %d %d", nome_ingrediente, &quantita, &scadenza))==3)){
        //leggi nome qta e scadenza
        assert(strlen(nome_ingrediente)<=NAME_LEN);
        //se(scadenza>=t){
        if(scadenza>=t){

            //int indice=hash(nome_ingrediente, MAG_LEN);    //calcola l'hash per il magazzino basandoti sul nome (dare MAG_LEN come parametro)
            //t_ripiano *cur_ripiano = magazzino[indice], *prec_ripiano;
            int indice;
            t_ripiano *cur_ripiano, *prec_ripiano;

            //int flag_primo_ripiano=1; //vecchio flag

            /*
            delegato a funzione trova ingrediente
            //individua se è gia presente il ripiano per quei lotti
            while( (cur_ripiano!=NULL) && (strcmp(cur_ripiano->nome, nome_ingrediente)!=0) ){

                if(flag_primo_ripiano){
                    prec_ripiano=magazzino[indice];
                    flag_primo_ripiano=0;
                }else{
                    prec_ripiano=prec_ripiano->next;
                }

                cur_ripiano=cur_ripiano->next;
            }
            */
            

            //alla fine cur ripiano o è arrivato alla fine della lista dei ripiani (N.B.: la lista dei ripiani può essere simpy empty), e prec_ripiano è l'ultimo nodo valido
            //oppure cur punta al ripiano corrispondente a quel tipo di lotto       
            //se il puntatore è nullo{
            //if(cur_ripiano==NULL){    //vecchio if senza la funzione
            if(trova_ingrediente(magazzino, nome_ingrediente, &prec_ripiano, &cur_ripiano, &indice)==0){
                //crea un nuovo ripiano puntato da prec_ripiano, con il nome dell'ingrediente, puntatore next e ingredienti a null
                //printf("Ingrediente %s NON trovato\n", nome_ingrediente); //printf da eliminare
                //se la lista ripiani era vuota crea il nodo, lo linka alla hash e lo fa puntare da cur_ripiano
                if(prec_ripiano==NULL){
                    cur_ripiano=magazzino[indice]=malloc(sizeof(t_ripiano));
                }else{
                //se la lista non è vuota lo accoda all'ultimo nodo e lo fa puntare da cur
                    cur_ripiano=prec_ripiano->next=malloc(sizeof(t_ripiano));
                }
                strcpy(cur_ripiano->nome, nome_ingrediente);
                
                cur_ripiano->next=NULL;     //tanto in ogni caso siamo a fine lista
                cur_ripiano->lotti=NULL;
                cur_ripiano->qta_tot=quantita;  //se ho appena creato lo scaffale la qta del lotto è la qta totale
            }else{
                //printf("Ingrediente %s trovato\n", nome_ingrediente);   //printf da eliminare
                elimina_scaduti(cur_ripiano, t);  //se il ripiano non è stato appena creato elimino eventuali lotti scaduti
                cur_ripiano->qta_tot+=quantita;
            }

            //a questo punto io ho in cur_ripano ho il ripiano corrispondente al nome del lotto senza lotti scaduti, ora devo fare un inserimento in ordine di scadenza


           
            
            

            //inserimento del nuovo lotto in lista ordinata
            t_lotto *cur_lotto=cur_ripiano->lotti, *prec_lotto=NULL;
            //int flag_primo_lotto=1;

            //finche (la lista non è finita) && (il lotto che sto guradando scade prima di quello da inserire){
            while ((cur_lotto!=NULL) && (cur_lotto->scadenza<scadenza)){
                //avanzo nella lista
                prec_lotto=cur_lotto;
                cur_lotto=cur_lotto->next;
                //cur lotto avanza
            }



            //a questo punto o cur lotto è nil e siamo arrivati a fine lista(lista finita e flag_primo_lotto=1 è perchè la lista è vuota) o punta al primo lotto che scade dopo quello da inserire
            //prec e il nodo che punterà al nuovo nodo (a meno di lista finita e flag_primo_lotto=1, in tal caso è undefined) e cur il nodo a cui dovrà puntare quello appena creato (al più nil ma non cambia nulla)

            if(prec_lotto==NULL){
                /*
                ci sono due opzioni o la lista è vuota (cur_lotto==NULL), o già il primo lotto ha scadenza succesiva 
                posso gestirle insieme perchè tanto cur_lotto è il campo next del nuovo nodo e non va dereferenziato
                */
                cur_ripiano->lotti=malloc(sizeof(t_lotto));
                cur_ripiano->lotti->qta=quantita;
                cur_ripiano->lotti->scadenza=scadenza;
                cur_ripiano->lotti->next=cur_lotto;
            }else{
                prec_lotto->next=malloc(sizeof(t_lotto));
                //inserire tutti i metadati(qta e scadenza)
                prec_lotto->next->qta=quantita;
                prec_lotto->next->scadenza=scadenza;
                //fare puntare al nuovo nodo cur_lotto
                prec_lotto->next->next=cur_lotto;
            }
        }

    }
         
    if(check_scanf!=3){
            printf("\n\n!!!Assunzioni su formattazione input rifornimento errate!!!\n\n");
            return -1;
    }


    //gestione wait_list

    //int flag_primo_ordine=1;
    t_ordine *cur_ordine=wait_list->head, *prec_ordine=NULL, *sposta_ordine;

    //scorre la lista di wait
    t_ordine *cur_ready=ready_list->head, *prec_ready=NULL;

    while (cur_ordine!=NULL)
    {
        //per ogni elemento richiama una funzione prepara_ordine che se l'ordine non è preparabile ritorna 0, altrimenti prepara l'ordine(ret 1)
        if(prepara_ordine(cur_ordine, magazzino,t)==1){
        //se l'ordine è stato preparato va rimosso da wait (serve un puntatore a next), l'avanzamento in lista è implicto nell'eliminazione
            sposta_ordine=cur_ordine;

            //se l'ordine che stiamo spostando era in coda alla lista modifichiamo il puntatore alla cosa
            if(cur_ordine==wait_list->tail){
                wait_list->tail=prec_ordine;
            }

            if(prec_ordine==NULL){
                //se l'ordine è in testa alla lista va aggiornato il puntatore a head, ma il flag rimane attivo poichè siamo ancora in testa alla lista, non c'è più il flag ma prec_ordine rimane NULL
                //devo anche modificare cur in modo che alla prossima iterazione punti alla testa della lista, lo faccio con assegnamento 2 in 1
                wait_list->head=cur_ordine=cur_ordine->next;
            }else{
                //altrimenti va ripristinato il collegamento a prec e aggiornato cur_ordine
                prec_ordine->next=cur_ordine =cur_ordine->next;
            }
            
            //a questo punto sposta_ordine contiene l'ordine da inserire in ready
            
            //finchè (la lista non è finita) && (l'ordine a cui sto puntando è più vecchio di quello da inserire)
            while((cur_ready!=NULL)&&(cur_ready->data<sposta_ordine->data)){
                //avanzo con i puntatori
                prec_ready=cur_ready;
                cur_ready=cur_ready->next;             
            }

            /*
            a questo punto cur ready punta al primo ordine più vecchio di quello da reinserire (o NULL se non ce ne sono), e sarà il campo next dell'ordine da reinserire
            se prec_ready è NULL siamo in testa alla lista ready, altrimenti è l'elemento precedente 
            */
           sposta_ordine->next=cur_ready;

            //se cur ready è nullo stiamo inserendo in coda alla lista di ready quindi sposta ordine va messo come coda della lista di ready
           if(cur_ready==NULL){
                ready_list->tail=sposta_ordine;
           }

           if(prec_ready==NULL){
            ready_list->head=sposta_ordine;
           }else{
            prec_ready->next=sposta_ordine;
           }
           prec_ready=sposta_ordine;

            //quindi l'ordine va inserito in ordine in ready (serve un puntatore a prec)
        }else{
            //se l'ordine non è preparabile al momento si avanza nella lista di attesa
            
            prec_ordine=cur_ordine;
            cur_ordine=cur_ordine->next;
        }
    }
    
    


    return 0;
}

int add_order(t_ricetta *ricettario[REC_LEN], t_ripiano *magazzino[MAG_LEN], t_queue *ready_ptr, t_queue *wait_ptr, int t){
    /*
    si aspetta di leggere un comando del tipo ordine <nome_ricetta> <numero_elementi_ordinati>
    ritorna 1 se trova la ricetta
    ritorna 0 se la ricetta non è presente nel ricettario
    */
   int quantita, indice;
   char nome[256];
   t_ricetta *prec_rec, *cur_rec;
   t_ordine *new_order;

    if(scanf("%s %d", nome, &quantita)!=2){
        printf("Errore nella lettura ordine da aggiungere\n");//legge da input nome e qta mettendole nelle solite due variabili

    }
    assert(strlen(nome)<=NAME_LEN);
    //richiama trova ricetta buttando via eventuali puntatori inutili
    //se la ricetta è stata trovata
    if(trova_ricetta(ricettario, nome, &prec_rec, &cur_rec, &indice)==1){
        
        new_order=malloc(sizeof(t_ordine));//crea un nodo ordine con la malloc:
        new_order->ricetta=cur_rec;//assegna il campo ricetta con quella appena trovata
        new_order->qta=quantita; //assegna il campo qta con quello letto da input
        new_order->data=t;//assegna la data con il tempo attuale
        new_order->next=NULL;

        //ora l'ordine va preparato:

        //richiama la funzione prepara_ordine
        //se la funzione ordine non ha trovato ingredienti a sufficienza (aka ritorna 0)
        if(prepara_ordine(new_order, magazzino, t)==0){

            //accoda a wait
            
            //se coda e testa di wait sono nulle
            if((wait_ptr->head==NULL)&&(wait_ptr->tail==NULL)){

                wait_ptr->tail=wait_ptr->head=new_order;
            }else{

                wait_ptr->tail->next = new_order;   //faccio puntare alla vechia coda il nuovo nodo
                wait_ptr->tail=new_order;           //il nuovo nodo è la nuova coda
            }

        }else{

            //accoda a ready

            //se coda e testa di ready sono nulle
            if((ready_ptr->head==NULL)&&(ready_ptr->tail==NULL)){
                ready_ptr->tail=ready_ptr->head=new_order;
            }else{

                ready_ptr->tail->next =new_order;
                ready_ptr->tail=new_order;
            }
        }
        
        return 1;        //in ogni caso alla fine della fiera ritorna 1, la ricetta è stata accettata
    }else{

        return 0;
    }
        


}



int corriere(t_queue *ready_list,int capienza){

    /*
    ritorna 0 se non ci sono ordini caricabili (cosa succede se ho un ordine che pesa più della capienza del camion?)
    ritorna 1 se ha caricato degli ordini
    */

   //se t_queue è vuota_ritorna zero
   if((ready_list->head==NULL)&&(ready_list->tail==NULL)){
    printf("camioncino vuoto\n");
    return 0;    
   }

   //altrimenti suppongo di non avere ordini "bloccanti" con peso>capienza camion //ritorna -1 se considerazione errata


   t_ordine *truck_head=ready_list->head, *truck_tail=ready_list->head, *prec_max, *cur_max, *cur, *prec, *next; 
   int capienza_residua=capienza-truck_tail->ricetta->peso*truck_tail->qta, peso_ordine, max, new_max;
   if(capienza_residua<0){
        //printf("\n\n!!!ERRORE NEL FUNZIONAMENTO CAMION!!!\n\n");    //riattivare printf se vuole non bloccare
        return -1;
   }
   
   //finche (posso avanzare in lista) && (peso prossimo ordine<capienza residua)
   while((truck_tail!=ready_list->tail)&&((peso_ordine=truck_tail->next->ricetta->peso*truck_tail->next->qta)<=capienza_residua)){


        truck_tail=truck_tail->next;//truck tail avanza tanto non è l'ultimo nodo della lista
        capienza_residua-=peso_ordine;//riduco la capienza residua del peso del nuovo ordine
   }
    


    //una volta "prelevati gli ordini", devo aggiornare la ready list

    //se sono arrivato in coda
    if(truck_tail==ready_list->tail){
        ready_list->head=ready_list->tail=NULL;
        //testa e coda di ready vengono resi null
    }else{
        ready_list->head=truck_tail->next;  //nuova testa della lista è il primo ordine non caricato
        truck_tail->next=NULL;  //stacco la porzione di ordini da caricare dal resto degli ordini 

    }

    //ora devo effettivamente caricarli sul camion, dal più pesante al meno pesante

    //finche (testa e coda del camion sono diverse)
    while(truck_head!=truck_tail){
        //definisco 5 puntatori a ordine di supporto,  prec_max inizialmente nullo, prec e cur_max che puntno alla testa della lista, cur che punta al secondo nodo della lista(garantita esistenza dalla condizione del while) e next che sarà di supporto per l'eliminazione del nodo
        prec_max=NULL;
        prec=cur_max=truck_head;
        cur=truck_head->next;
        max=cur_max->qta*cur_max->ricetta->peso;
        //finche cur non è arrivato an  NULL(fine lista)
        while(cur!=NULL){

            //se il cursore è su un ordine che pesa più dell'attuale massimo
            if(max<(new_max=cur->qta*cur->ricetta->peso)){
                //aggiorna prec_max e cur_max
                prec_max=prec;
                cur_max=cur;
                max=new_max;
            }
            //in ogni caso fai avanzare cursore e il suo predocessore
            prec=cur;
            cur=cur->next;
        }

        //cur è ora arrivato a fine lista, e ho individuato il massimo, stampo i dati
        printf("%d %s %d\n", cur_max->data, cur_max->ricetta->nome, cur_max->qta); //faccio la print di rispettivamente eta nome_ricetta e quantita_dolce del massimo
        
        //ora va eliminato il nodo con le giuste accortezze

        //se il massimo è uguale a truck_tail
        if(cur_max==truck_tail){

            //nota bene questo mi assicura l'esistenza di prec_max, poichè nel while ho una lista di almeno due elementi
            truck_tail=prec_max;
        }

        //elimino il massimo
        next=cur_max->next; //salvo in next il campo next del massimo 
        //libero l'area di mem associata al massimo
        free(cur_max);
        //se il predecessore è non nullo
        if(prec_max!=NULL){
            //metto nel suo campo next, l'elemento successivo al vecchio massimo
            prec_max->next=next;
        }else{
            truck_head=next;
            //metto in truck head, l'elemento successivo al vecchio massimo
        }
    }
    

    //a questo punto head e tail puntano allo stesso nodo (nullo nel caso appunto dell'ordine bloccate)
    //se non nulli
    if(truck_head!=NULL){

        printf("%d %s %d\n", truck_head->data, truck_head->ricetta->nome, truck_head->qta);//faccio la print di rispettivamente eta nome_ricetta e quantita_dolce del massimo
        free(truck_head);//libero l'area associata a uno dei due tra truck_head e tail
        return 1;
    }else{
        printf("\n\n!!!ERRORE NEL FUNZIONAMENTO CAMION!!!\n\n");    //stampa errore furgone bloccato
        return -1;
    }
        

}



int main(){


    int t = 0; // setta il tempo
    int frequenza_corriere;
    int capienza_corriere;
    int flag=1; //setto a 1 un flag che tenga conto di se ho letto(1) o meno(0)

    //setta un po' di strutture dati
    t_ripiano *magazzino[MAG_LEN]={0}; //magazzino lista di ripiani, ciascuno corrispondente a una lista ordinata(in base a data di scadenza) di lotti
    t_queue  ready_list; //t_queue serve ad accedere a testa e coda di una lista singolarmente concatenata    
    t_queue  wait_list;     
    ready_list.head=ready_list.tail=wait_list.head=wait_list.tail=NULL;  
    t_ricetta *ricettario[REC_LEN]={0}; //array di puntatori a ricetta funge da hash table, dim array da valutare ho 53 caratteri

    /*
    printf("Dimensione nodo ingrediente: %zu\n",sizeof(t_nodo_ingrediente));
    printf("Dimensione nodo ricetta: %zu\n",sizeof(t_ricetta));
    printf("Dimensione nodo lotto: %zu\n",sizeof(t_lotto));
    printf("Dimensione nodo ripiano: %zu\n",sizeof(t_ripiano));
    printf("Dimensione nodo ordine: %zu\n",sizeof(t_ordine));
    printf("Dimensione hash magazzino: %zu\n",sizeof(magazzino));
    printf("Dimensione hash ricettario: %zu\n",sizeof(ricettario));
    */


    //leggo i primi due numeri da stdin leggendo una riga e mettendo i due valori interi in variabili rispettivamente frequenza corriere e capienza corriere
    //se non legge niente ritorna errore (-1)  uscendo dal programma

    if(scanf("%d %d", &frequenza_corriere, &capienza_corriere)!=2){
        printf("Frequenza e capienza corriere impostati in modo errato\n"); //non dovrebbe uscire
        return -1;
    } 


    
    
    



    while(flag){
        
        

        //printf("t:\t%d\n", t);    //printf da eliminare 


        if (t!=0&&((t%frequenza_corriere)==0)){
            //printf("Liste prima del passaggio del corriere: \n");//printf da eliminare
            //visualize_liste(ready_list, wait_list);     //printf da eliminare
            //se il tempo è multiplo della frequenza di passaggio del corriere gestisci il corriere
            //printf("Funzione corriere\n"); //printf da eliminare
            corriere(&ready_list, capienza_corriere);    
            //printf("Liste dopo il passaggio del corriere: \n"); //printf da eliminare
            //visualize_liste(ready_list, wait_list);     //printf da eliminare
        }

        //comando=leggo (la prima parola della prima riga) e se leggo qualcosa
        char comando[32];
        if(scanf("%s", comando)==1){
            
            //confronto con i 4 tipi di comando che avrò messo come costanti del tipo #define COMANDO1 "aggiungi_ricetta" magari con una label funzionale 
                //richiamo la funzione che gestisce quello specifico comando

            //è ottimizzabile(di un fattore costante e nulla più) asumendo che non ci siano comandi diversi da quelli specificati, sfruttando strcmp e il metodo di bisezione

            int check;

            if(strcmp(comando, "aggiungi_ricetta")==0){

                //printf("Funzione aggiungi ricetta\n");
                check=add_rec(ricettario);
                if(check==0)
                    printf("aggiunta\n");
                else if(check==1)
                    printf("ignorato\n");
                
                //visualize_ricettario(ricettario); //printf da eliminare
            
            }else if(strcmp(comando, "rimuovi_ricetta")==0){

                //printf("Funzione rimuovi ricetta\n"); //printf da eliminare
                check= rem_rec(ricettario, ready_list, wait_list);
                if(check==0)
                    printf("rimossa\n");
                else if(check==1)
                    printf("ordini in sospeso\n");
                else if(check==2)
                    printf("non presente\n");

                //visualize_ricettario(ricettario); //printf da eliminare

            }else if(strcmp(comando, "rifornimento")==0){
                
                //printf("Funzione rifornimento\n");  //printf da eliminare

                //printf("Magazzino prima del rifornimento: \n"); //printf da eliminare
                //visualize_magazzino(magazzino, t);   //printf da eliminare
                //printf("Lista ordini prima del rifornimeno:\n");   //printf da eliminare
                //visualize_liste(ready_list, wait_list); //printf da eliminare

                check= rifornimento(magazzino, &ready_list, &wait_list, t);

                if(check==0)
                    printf("rifornito\n");
                else
                    printf("Errore nel rifornimento\n");    //non dovrebbe uscire
                //printf("Magazzino dopo il rifornimento: \n"); //printf da eliminare
                //visualize_magazzino(magazzino, t);   //printf da eliminare
                //printf("Lista ordini dopo il rifornimeno:\n");   //printf da eliminare
                //visualize_liste(ready_list, wait_list); //printf da eliminare
                
            }else if(strcmp(comando, "ordine")==0){
            
                //printf("Funzione aggiungi ordine\n");   //printf da eliminare

                //printf("Lista ordini prima dell'aggiunta:\n");   //printf da eliminare
                //visualize_liste(ready_list, wait_list); //printf da eliminare

                //printf("Magazzino prima dell'ordine: \n"); //printf da eliminare
                //visualize_magazzino(magazzino, t);   //printf da eliminare

                check=add_order(ricettario, magazzino, &ready_list, &wait_list, t);

                //printf("Lista ordini dopo l'aggiunta:\n");   //printf da eliminare
                //visualize_liste(ready_list, wait_list); //printf da eliminare

                if(check==1){
                    printf("accettato\n");

                }else if(check==0){
                    printf("rifiutato\n");
                    
                }

                //printf("Magazzino dopo l'ordine: \n"); //printf da eliminare
                //visualize_magazzino(magazzino, t);   //printf da eliminare

            }else{
                printf("comando non valido\n"); //printf da eliminare (in realtà no perchè non dovrebbe mai uscire)
                distuggi_ricettario(ricettario);
                distuggi_magazzino(magazzino);
                distuggi_liste(wait_list, ready_list);

                return -1;
            }


        }else{
            //se non leggo niente blocco successive iterazioni
            //(N.B. valutare cosa ritorna la scanf se legge '\0' perchè se è qualcosa che rompe le palle con i confronti meglio fare il check comando non valido prima e balzare ulteriori confronti)
            //metterlo alla fine velocizzerebbe leggermente in quanto è un confronto che ha esito positivo solo alla fine, dunque 1! volta
            
            //printf("\n\nA fine programma rimangono i seguenti ordini: ")//printf da eliminare
            //visualize_liste(ready_list, wait_list);//printf da elimiare
            flag=0;
            distuggi_ricettario(ricettario);
            distuggi_magazzino(magazzino);
            distuggi_liste(ready_list, wait_list); 
            

        }

        t++;
    }



    return 0;

}


