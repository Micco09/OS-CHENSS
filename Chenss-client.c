/* Filename:
 *      client.c
 *
 * Description:
 *      This program is used in tandem with server.c demonstrating the use of sockets to create a TCP client.
 *
 * Compile Instructions:
 *      `gcc -o client client.c'
 * 
 * Author:
 *      Raphael Garay
 *      rgaray@gbox.adnu.edu.ph
 *      Ateneo de Naga University
 *
 * Notes:
 *      This is a handout for CSMC312: Operating Systems
 *      First Sem S/Y 2024-2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>

void die_with_error(char *error_msg){
    printf("%s", error_msg);
    exit(-1);
}

int main(int argc,  char *argv[]){
    int client_sock,  port_no,  n;
    struct sockaddr_in server_addr;
    struct hostent *server;

    char buffer[256], zeroes[256] = {0};
    if (argc < 3) {
        printf("Usage: %s hostname port_no",  argv[0]);
        exit(1);
    }

    printf("Client starting ...\n");
    // Create a socket using TCP
    client_sock = socket(AF_INET,  SOCK_STREAM,  0);
    if (client_sock < 0) 
        die_with_error("Error: socket() Failed.");

    printf("Looking for host '%s'...\n", argv[1]);
    server = gethostbyname(argv[1]);
    if (server == NULL) {
        die_with_error("Error: No such host.");
    }
    printf("Host found!\n");

    // Establish a connection to server
    port_no = atoi(argv[2]);
    bzero((char *) &server_addr,  sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    bcopy((char *)server->h_addr,  
         (char *)&server_addr.sin_addr.s_addr, 
         server->h_length);
         
    server_addr.sin_port = htons(port_no);

    printf("Connecting to server at port %d...\n", port_no);
    if (connect(client_sock, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0) {
    printf("%d , %s", errno, strerror(errno));
        die_with_error("Error: connect() Failed.");
}
    printf("Connection successful!\n");
    int on = 0;
    while(1){
        // Communicate
        if(memcmp(buffer, zeroes, 256) != 0) {
            bzero(buffer, 256);
            n = recv(client_sock, buffer, 255, 0);
            if (n < 0) 
                 die_with_error("Error: recv() Failed.");
            char sub[256];
            for(int i = 0; i < n; i++) {
                if(buffer[i] == '`' && on == 0){ 
                    on = 1;
                    continue;
                }
                if(on > 0){ 
                    if(buffer[i] == '`'){
                        on = 0;
                        strncpy(sub, buffer + i, n - i + 1);
                        sub[n-i+1] = '\0';
                        printf("%s", sub);
                        break;
                    }
                    if(buffer[i] == 'p') printf("♙");
                    else if(buffer[i] == 'P') printf("♟");
                    else if(buffer[i] == 'r') printf("♖");
                    else if(buffer[i] == 'R') printf("♜");
                    else if(buffer[i] == 'n') printf("♘");
                    else if(buffer[i] == 'N') printf("♞");
                    else if(buffer[i] == 'b') printf("♗");
                    else if(buffer[i] == 'B') printf("♝");
                    else if(buffer[i] == 'q') printf("♕");
                    else if(buffer[i] == 'Q') printf("♛");
                    else if(buffer[i] == 'k') printf("♔");
                    else if(buffer[i] == 'K') printf("♚");
                    else if(buffer[i] == '.') printf("░");
                    else if(buffer[i] == ',') printf(" ");
                    else { printf("%c", buffer[i]); } 
                }
                else {
                    printf("%c", buffer[i]);
                }
            }
        }
        
        if(buffer[n-1] == '<'){
            printf(" ");
            bzero(buffer, 256);
            fgets(buffer, 255, stdin);

            n = send(client_sock, buffer, strlen(buffer), 0);
            if (n < 0) 
                 die_with_error("Error: send() Failed.");
         }
         if(buffer[n-2] == '~') break;
    }
    
    close(client_sock);
    
    return 0;
}
