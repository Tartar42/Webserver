#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

#include <sys/types.h> //für listen und socket, bind, recv
#include <sys/socket.h> //für listen und socket, bind, recv
#include <netdb.h>  //for getaddrinfo(), struct addrinfo, gai_strerror

#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#include <errno.h>
#include <netinet/in.h>

#include <sys/wait.h> //für waitpid


#define BACKLOG 10

//Task 1: Programm auf einen TCP-Socket horchen

// get sockaddr, IPv4 or IPv6:
void *get_in_addr(struct sockaddr *sa)
{
    if (sa->sa_family == AF_INET) {
        return &(((struct sockaddr_in*)sa)->sin_addr);
    }

    return &(((struct sockaddr_in6*)sa)->sin6_addr);
}

void sigchld_handler(int s)
{
    (void)s; // quiet unused variable warning

    // waitpid() might overwrite errno, so we save and restore it:
    int saved_errno = errno;

    while(waitpid(-1, NULL, WNOHANG) > 0);

    errno = saved_errno;


}


//Parsen = Text nach festen Regeln zu lesen, zu zerlegen und zu prüfen

int headerTeilKorrektheit(char *method1, int resultScan1, char *line_end1, char *httpVersion1, char *reason1) { 

    if(resultScan1 < 3 || line_end1 == NULL || (strcmp(httpVersion1, "HTTP/1.1") != 0 && strcmp(httpVersion1, "HTTP/1.0") != 0)){
        strcpy(reason1, "inkorrekte Anfragen");
        return 400;
        }

    if(strcmp(method1, "GET") == 0){ //strcmp() um strings zu vergleichen
        strcpy(reason1, "GET-Anfragen");
        return 404;
        }
    else {
        strcpy(reason1, "alle anderen Anfragen");
        return 501;
        }  

}


int createResponse(char *package1,char *header1, char *response1, char *reason1, int status1, char *httpVersion1, char *body1, char *path1){

    snprintf(response1, 4095,
             "%s %d %s\r\n"
             "Content-Length: %zu\r\n"
             "\r\n"
             "%s",
             (httpVersion1 != NULL &&
              (strcmp(httpVersion1, "HTTP/1.0") == 0 ||
               strcmp(httpVersion1, "HTTP/1.1") == 0))
                 ? httpVersion1 : "HTTP/1.1", status1, reason1, strlen(body1), body1);
    
    return 0;

}


    int parsen(char *package1, char *method1, char *path1, char *httpVersion1, int resultScan1, char *line_end1, char *reason1, int status1, char* response1, char* body1, int bodylencap1) {
        status1 = headerTeilKorrektheit(method1, resultScan1, line_end1, httpVersion1, reason1);
        char *header = line_end1 + 2; //+ 2 weil \r\n

        FILE *file;
        body1[0] = '\0';

        if (status1 == 404){
            if(strcmp(path1, "/static/bar") == 0){

                file = fopen("webserver/static/bar", "r");

                if (file == NULL){
                    status1 = 404;
                    strcpy(reason1, "Not Found");
                }

                else{
                    size_t bytesRead = fread(body1, 1, bodylencap1 - 1, file);
                    body1[bytesRead] = '\0';

                    int zuGross = (fgetc(file) != EOF);   // noch Daten übrig?
                    fclose(file);

                    if (zuGross) {
                        status1 = 500;
                        strcpy(reason1, "Internal Server Error");
                        body1[0] = '\0';
                    } else {
                        status1 = 200;
                        strcpy(reason1, "OK");
                    }
                }
            }
        

        
            else if(strcmp(path1, "/static/baz") == 0){

                file = fopen("webserver/static/baz", "r");


                if (file == NULL){
                    status1 = 404;
                    strcpy(reason1, "Not Found");
                }

                else{
                    size_t bytesRead = fread(body1, 1, bodylencap1 - 1, file);
                    body1[bytesRead] = '\0';

                    int zuGross = (fgetc(file) != EOF);   // noch Daten übrig?
                    fclose(file);

                    if (zuGross) {
                        status1 = 500;
                        strcpy(reason1, "Internal Server Error");
                        body1[0] = '\0';
                    } else {
                        status1 = 200;
                        strcpy(reason1, "OK");
                    }
                }
        }
                
            else if(strcmp(path1, "/static/foo") == 0){

                file = fopen("webserver/static/foo", "r");

                if (file == NULL){
                        status1 = 404;
                        strcpy(reason1, "Not Found");
                    }

                else{
                    size_t bytesRead = fread(body1, 1, bodylencap1 - 1, file);
                    body1[bytesRead] = '\0';

                    int zuGross = (fgetc(file) != EOF);   // noch Daten übrig?
                    fclose(file);

                    if (zuGross) {
                        status1 = 500;
                        strcpy(reason1, "Internal Server Error");
                        body1[0] = '\0';
                    } else {
                        status1 = 200;
                        strcpy(reason1, "OK");
                    }
                }
            }
        }    



    printf("Status: %d\n", status1);
    printf("Reason: %s\n", reason1);
    printf("Body: %s\n", body1);
    printf("Body length: %zu\n", strlen(body1));

    if(createResponse(package1, header, response1, reason1, status1, httpVersion1, body1, path1) != 0){
        printf("problem bei createResponse in parsen");
        return status1;
    }

    return status1;

}




int main(int argc, char *argv[]) {

    if (argc != 3) {
        fprintf(stderr, "Aufruf: %s <adresse> <port>\n", argv[0]);
        return 1;
        } //terminates your entire program
    
    const char* ipAddress = argv[1];   // "0.0.0.0" char pointer 
    int port = atoi(argv[2]);           // 1234 als Zahl, atoi() wandelt einen Text in eine ganze Zahl
    if (port < 1 || port > 65535) {
        fprintf(stderr, "invalid port\n");
        return 1;
        }
    const char* portStr = argv[2];

    printf("IP: %s, Port: %d\n", ipAddress, port);


    struct addrinfo hints, *servinfo, *p; // will point to the results, wird von der funktion getaddrinfo ausgefüllt
    //Information about the address my server wants to use

    struct sockaddr_storage their_addr; //Stores the address of a client that connects to my server

    struct sigaction sa; //
    

	int status;
	char ipstr[INET6_ADDRSTRLEN];

    int connectionSocket_fd;
    socklen_t sin_size; //datentyp: verwendet, um die Länge von Socket-Adressen in Bytes anzugeben
    char s[INET6_ADDRSTRLEN];
    int rv;

  

    memset(&hints, 0, sizeof hints); // make sure the struct is empty
    hints.ai_family = AF_UNSPEC;     // don't care IPv4 or IPv6, 
    hints.ai_socktype = SOCK_STREAM; // TCP stream sockets, da wir vollst. Daten haben wollen und speed egal ist
    hints.ai_flags = AI_PASSIVE;     //  tells getaddrinfo() to assign the address of my local host to the socket structures

    if ((status = getaddrinfo(ipAddress, portStr, &hints, &servinfo)) != 0) {
        fprintf(stderr, "gai error: %s\n", gai_strerror(status));
        return 1;
    } 

    // servinfo now points to a linked list of 1 or more
    // struct addrinfos

    // ... do everything until you don't need servinfo anymore ....

    

    // printf("%d\n", status);

    for(p = servinfo;p != NULL; p = p->ai_next) {
		void *addr;
		char *ipver;
        struct sockaddr_in *ipv4;
        struct sockaddr_in6 *ipv6;

		// get the pointer to the address itself,
		// different fields in IPv4 and IPv6:
		if (p->ai_family == AF_INET) { // IPv4
			ipv4 = (struct sockaddr_in *)p->ai_addr;
			addr = &(ipv4->sin_addr);
			ipver = "IPv4";
		} else { // IPv6
			ipv6 = (struct sockaddr_in6 *)p->ai_addr;
			addr = &(ipv6->sin6_addr);
			ipver = "IPv6";
		}

		// convert the IP to a string and print it:
		inet_ntop(p->ai_family, addr, ipstr, sizeof ipstr);
		printf("  %s: %s\n", ipver, ipstr);
	}

    


    

    //int socket(int domain, int type, int protocol); 
    //to do feed freeaddrinfo()-output into socket() directly like this:
    //returns to you a socket descriptor that you can use in later system calls, or -1 on error
    // listener is sockfd == socket file descriptor 

    //int listenerfd = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);


    int listenerfd = -1;

    for (p = servinfo; p != NULL; p = p->ai_next) { //um mehrere mögliche Adressen auszuprobieren, bis eine funktioniert

        listenerfd = socket(p->ai_family,
                            p->ai_socktype,
                            p->ai_protocol);
        if (listenerfd == -1) {
            perror("socket hat probleme");
            continue;
        }


        //problem: “Address already in use.” for bind(), solution:
        int yes=1;
        

        if (setsockopt(listenerfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1) {
            perror("setsockopt");
            continue;
        }
        //um gleichen port wieder zu verwenden:  kann es sein, dass das Betriebssystem diesen noch nicht freigegeben hat, lsg: SO_REUSEADDR

        if (bind(listenerfd, p->ai_addr, p->ai_addrlen) == -1) {
            close(listenerfd);
            perror("server: bind");
            continue;
        }

        

        printf("Socket erfolgreich erstellt!\n");

        break;
    }
    freeaddrinfo(servinfo);
    if (p == NULL)  {
        fprintf(stderr, "server: failed to bind\n");
        exit(1);
    }

    if (listen(listenerfd, BACKLOG) == -1) {
        perror("listen");
        exit(1);
    }

    sa.sa_handler = sigchld_handler; // reap all dead processes, used when: fork()
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGCHLD, &sa, NULL) == -1) { //sigaction() tells the operating system: “when this signal arrives, run this function of mine instead of the default behavior.”
        perror("sigaction");
        exit(1);
    }

    printf("server: waiting for connections...\n");

    while(1) {  // main accept() loop -> we want to keep getting stuff from webserver
        sin_size = sizeof their_addr;
        connectionSocket_fd = accept(listenerfd, (struct sockaddr *)&their_addr,
            &sin_size);
        if (connectionSocket_fd == -1) {
            perror("accept");
            continue;
        }

        inet_ntop(their_addr.ss_family,
            get_in_addr((struct sockaddr *)&their_addr),
            s, sizeof s);
        printf("server: got connection from %s\n", s);

        if (!fork()) { // this is the child process
            close(listenerfd); // child doesn't need the listener

            

            //HTTP protokoll läuft: recv dann send

            char bufForAllPackagessOfClient[4096]; // Anfrage des Clients (von recv() gefüllt) //ein puffer für alle pakete
            int used = 0; // wie viele Bytes schon in buf stehen int oder size_t
            bufForAllPackagessOfClient[0] = '\0';
            //Die abschließende Leerzeile ist \r\n: zwei Bytes, ein Zeilenende ohne Text davor.

            char myRespToMessage[256];
            char *hdr_end;          // Ende des Pakets noch nicht gefunden (ähnlich wie boolean -Ich)
            int byte_count;
            // const char *reply;
            // "HTTP/1.1 400 Bad Request\r\n"
            // "Content-Length: 0\r\n"
            // "\r\n"; // feste Antwort laut Aufgabe
            

            /*
            ssize_t recv(int s, void *buf, size_t len, int flags);
            https://beej.us/guide/bgnet/html/#recvman
            */

            //das hier passiert vor der schleife: Test: send "GET / HTTP/1.1\r\n\r\n"
            //Server: recv() liefert 19 Bytes (in während Schleife)

            while(1){ //Schleife für alle packages des clients

                while ((hdr_end = strstr(bufForAllPackagessOfClient, "\r\n\r\n")) != NULL) {
                    //schleife pro paket
                    //pro paket: ein reply " jedes empfangene HTTP-Paket mit dem String Reply\r\n\r\n antwortet"
                    //Solange ein komplettes Paket im Puffer liegt, beantworte und entferne es.
                    //schleife wird beendet wenn: recv liefert 0 (client hat geschlossen, in schleifenbed.), send failt, puffer ist voll
                    /*
                      Die innere Schleife bearbeitet alle kompletten Pakete, die gerade im Puffer liegen, nicht nur eins.
                      Jeder Durchlauf der Schleife bearbeitet genau ein Paket: das vorderste, dessen \r\n\r\n strstr findet.
                      Danach wird es entfernt, und die Schleife schaut erneut in den Puffer
                    */

                    //strstr sucht einen Text (Teilstring) in einem anderen Text und sagt, wo er steht. NULL == kommt nicht vor


                    /*
                    was in der Schleife passiert:

                    - Reply\r\n\r\n senden
                    - Paket mit memmove abschneiden
                    - used verkleinern und neu mit '\0' abschließen
                    */

                    int package_len = (hdr_end - bufForAllPackagessOfClient) + 4; //Die 4 Bytes sind nur die Länge des Trenners \r\n\r\n am Ende

                    char package[4096];
                    char body[4001];
                    int bodylencap = 4001;
                    

                    char method[16] = "";
                    char path[256] = "";
                    char httpVersion[16] = "";

                    char response[4096];
                    int statusClient;
                    char reason[256];
                    strcpy(reason, "OK");
                    int payloadLength;
                    int payload;

                    
                    if(package_len >= 4095){ //4095 da \0
                        printf("paket zu groß oder wort zu lang");
                        goto done; 
                    }

                    memcpy(package, bufForAllPackagessOfClient, package_len);
                    package[package_len] = '\0';

                    char *line_end = strstr(package, "\r\n"); //pointer zum Ende und gibt NULL zurück wenn "" nicht gefunden wurde
                    int resultScan = sscanf(package, "%15s %255s %15s", method, path, httpVersion); //result gibt an, wie viele Variablen erfolgreich befüllt wurden
                        //                        array.    methode, path und version werden separat gespeichert


                    
                    //int parsen(char *package1, char *method1, char *path1, char *httpVersion1, int resultScan1, char *line_end1, char *reason1, int status1, char* response1, char* body1, int bodylencap1)




                    statusClient = parsen(package, method, path, httpVersion, resultScan, line_end, reason, status, response, body, bodylencap);

                    
  

                    // printf("Status: %d\n", statusClient);
                    // printf("Response: \n%s\n", response);
                    // printf("Response length: %zu\n", strlen(response));


                    



                    // if (parsen == -1) { //hier wird reply gesendet
                    //     perror("parsen() error");
                    //     goto done;
                    // }



                    if (send(connectionSocket_fd, response, strlen(response), 0) == -1) { 
                        perror("send");
                        goto done;
                    }


                    memmove(bufForAllPackagessOfClient, bufForAllPackagessOfClient + package_len, used - package_len);
                    //      ZIEL                        QUELLE                                    ANZAHL
                    //Du hast Paket 1 schon beantwortet. Jetzt soll es weg, und Paket 2 soll vorne stehen.
                    //memmove: kopiert Bytes von einer Stelle im Speicher an eine andere
                    //memmove rückt die Schlange auf. Das erste Paket wird entfernt,
                    //memmove kopiert alles hinter dem Paket an den Anfang des Puffers. Dabei werden die Bytes des Pakets überschrieben
                    used -= package_len;
                    bufForAllPackagessOfClient[used] = '\0';


                    

                    //memmem sucht eine Bytefolge in einer anderen Bytefolge und liefert einen Zeiger auf die Fundstelle.
                    //Es ist wie strstr, aber für rohe Bytes mit fester Länge, nicht für '\0'-terminierte Strings
                }

                

            if (used == sizeof bufForAllPackagessOfClient - 1) goto done;   // Packages zu groß
            byte_count = recv(connectionSocket_fd, bufForAllPackagessOfClient + used, sizeof bufForAllPackagessOfClient - 1 - used, 0); 
            //why bufOfMessageOfClient + used: An array name in C is a pointer to its first byte. Adding used moves that pointer forward by used bytes


            if (byte_count <= 0) goto done; // 0: Client weg, -1: Fehler, //goto für Aufräumen und Ausstieg aus verschachtelten Schleifen üblich, weil break immer nur eine Schleife verlässt.

            used += byte_count;
            bufForAllPackagessOfClient[used] = '\0';


            }


            done:
            close(connectionSocket_fd);
            exit(0); //fork / child process wird geschlossen

        }
        close(connectionSocket_fd);  // parent doesn't need this
    }

    freeaddrinfo(servinfo); // free the linked-list



    

    return 0;
}

