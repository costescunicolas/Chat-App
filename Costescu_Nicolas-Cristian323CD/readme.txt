	Pentru implementarea acestei teme, a trebuit sa creez 3 fisiere c++ ce server.cpp, subscriber.cpp
si common.cpp, 2 fisiere header common.h si helpers.h. In helpers.h, am definit macro-ul DIE ce verifica 
daca o anumita conditie de eroare este adevarata si, in caz ca este, afiseaza un mesaj de eroare si opreste
executia programului. In common.h se afla toate define-urile, structurile si functiile auxiliare folosite 
pentru crearea aplicatiei. Structura udp_message reprezinta mesajul pe care server-ul il primeste de la
clientii udp, iar sutructura to_subscriber reprezinta mesajul pe care server-ul il trimite subscriber-ilor, 
adica clientilor tcp.

	Fisierul common.cpp contine implementarile functiilor auxiliare pe care le folosim in implementarea
aplicatiei. Avem 2 functii: split si topic_matches. Functia split primeste un string si un caracter ce
reprezinta delimitatorul si imparte string-ul in mai multe subsiruri folosind caracterul dat ca parametru 
si le adauga intr-un vector pe care la final il returneaza. In functie se creeaza un stringstream ce permite
citirea secventiala din sir ca si cum ar fi un flux, si se foloseste si functia getline pentru a extrage 
subsiruri din flux, oprindu-se de fiecare data cand gaseste caracterul delimitator.

	Functia topic_match este folosita cand se lucreaza cu wildcard-uri si se foloseste pentru a verifica 
daca 2 topic-uri sunt compatibile. Daca cele 2 topic-uri sunt egale, returnam adevarat. Daca primul sir nu 
contine + sau *, atunci sirurile nu au cum sa fie compatibile deoarece ele pot fi doar diferite, deci returnam
fals. Impartim sirurile in subsiruri folosind functia split si delimitatorul /, unde fiecare subsir va reprezenta 
cate un nivel din topic. Parcurgem cele 2 liste si verificam daca acestea se potrivesc. Daca in prima lista gasim
+, avansam in ambele liste, deoarece + potriveste un singur nivel. Daca gasim *, vedem unde se afla exact acesta.
Daca este ultimul nivel, returnam adevarat. Altfel, inaintam in cel de-al doilea sir pana gasim o potrivire cu 
urmatorul nivel din primul vector. Daca nu s-a gasit potrivire (am parcurs toata lista) returnam fals. Daca 
nu este wildcard, acestea trebuie sa se potriveasca exact. La final, verificam daca ambele liste au fost parcurse.

	Pentru realizarea aplicatiei, a trebuit sa implementam si functionalitatile unui server si a unui client TCP, 
adica al unui subscriber. 

	Pentru server:
	
	- Initializam structurile de date necesare: folosim unordered_map si unordered_set deoarece operatiile
de accesare, cautare si inserare sunt O(1). In plus, nu avem nevoie de duplicate. Structurile de date clients si
socket_to_id fac grupeaza clientul de se asociaza la topicuri si socket-ul sau TCP. topic_subs retine clientii 
ce sunt abonati la topic-urile ce nu contin wildcard-uri. wildcard_subs retinr clientii abonati la topic-urile
ce contin wildcard-uri. from_clients_to_topic retine la ce topic-uri s-a abonat un anumit client. Aceasta 
structura ne ajuta sa tinem evidenta chiar daca clientul s-a deconectat. 

	- Cream socket-ul TCP ce are rol de a realiza conexiunea intre subscriberi si server si socket-ul UDP
ce se foloseste de a realiza conexiunea intre server si clientii UDP ce vor publica mesaje. Socket-ul TCP 
doar asculta cereri noi cereri de conexiune de la subscriberi.

	- Dezactivam algoritmul lui Nagle pentru socket-ul TCP.

	- Folosim poll pentru controlarea mai multor descriptori de socketi in acelasi timp, acestia fiind
adaugati in vectorul poll_fds, ce reprezinta multimea de descriptori monitorizati.

	- Daca citim de la tastatura, verificam daca sirul introdus este exit. Daca este exit, server-ul inchide
toate conexiunile si se inchide. Altfel, se afiseaza la stderr ca sirul introdus nu este bun.
	- Daca server-ul primeste mesaje de la clientii UDP, le transformam in format-ul pe care il vom trimite
la clientii TCP, folosind regulile de transformare din enuntul temei. Pentru topic am adaugat la final '\0'
pentru a nu avea overflow. Initializam un set already_sent in care adaugam clientii catre care am trimis 
deja mesajul. Trimitem mesajul convertit la toti clientii conectati la topic-ul respectiv, pe care ii adaugam. 
in set. La final, parcurgem toate topic-urile wildcard si verificam daca clientii abonati au primit deja mesaje.
Daca nu au primit, trimitem mesajul catre acestia si ii adaugam in set.
	
	- Daca primim o cerere conexiune TCP, verificam daca clientul este deja conectat. Daca nu este, il adaugam 
in cele 2 map-uri clients si socket_to_id deoarece acesta s-a conectat la server. Daca clientul a mai fost
conectat inainte, adaugam pentru fiecare topic pe care il are clientul noul descriptor cu care acesta s-a
conectat la server. Adaugam la final noul descriptor in poll_fds si afisam ca noul client s-a conectat.

	- Daca clientul se inchide, afisam acest rezultat si il deconectam de la server, eliminand din cele
2 map-uri id-ul si descriptorul acestuia. In plus, eliminam descriptorul din toate topicurile la care acesta
era abonat si il stergem si din vectorul de descriptori.

	- Daca primim cerere de abonare de la client, verificam daca mesajul primit este de forma
subscribe <topic> sau unsubscribe <topic>. Daca nu este, afisam o eroare. Daca primim subscribe,
adaugam descriptorul in map-ul corespunzator (verificam daca contine wildcard-uri sau nu) si adaugam
topic-ul in from_client_to_topics la id-ul corespunzator descriptorului. Daca primim mesaj de unsubscribe, 
eliminam descriptorul din map-ul corespunzator si stergem topicul din map-ul ce face legatura intre clienti 
si topic-urile la care a fost abonat.


	Pentru subscriber: 
	
	- Cream un socket TCP pentru primirea de mesaje de la server.
	
	- Dezactivam algoritmul lui Nagle.
	
	- Trimitem ID-ul clientului creat catre server.
	
	- Facem multiplexare intre citirea de la tastatura si primirea de mesaje de la server.
	
	- Daca citim de la tastatura, verificam mesajul pe care l-am scris. Daca mesajul este
exit, inchidem clientul. Altfel, introducem intr-un vector de siruri de caractere subsirurile
separate de spatiu. Daca nu avem 2 cuvinte, afisam eroare. Dupa care verificam primul cuvant. 
Daca primul cuvant este diferit de subscribe sau unsubscribe, afisam eroare. Altfel, trimitem
mesajul catre server si afisam daca acesta s-a abonat sau nu la topic. 

	- Daca serverul se inchide, inchidem si subscriber-ul.

	- Daca primim mesaj de la server, il afisam.
