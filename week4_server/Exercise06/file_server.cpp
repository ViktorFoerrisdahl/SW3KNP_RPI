#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h> 
#include <sys/socket.h>
#include <netinet/in.h>
#include "iknlib.h"


#define PORT_NO 9000
#define CHUNK_SIZE 1000

void error(const char* message)
{
    perror(message);
    exit(1);
}

void sendFile(int clientSocket, const char* fileName, long fileSize)
{
	printf("Sending: %s, size: %li\n", fileName, fileSize);

	FILE* fd = fopen(fileName, "rb");

	if (fd == NULL) {
		printf("Kunne ikke åbne filen\n");
		return;
	}
    
	char buffer[CHUNK_SIZE];
    size_t bytesRead;
    long totalSent = 0;

	bzero(buffer, sizeof(buffer));

    while ((bytesRead = fread(buffer, 1, CHUNK_SIZE, fd)) > 0) {
		ssize_t bytesSent = send(clientSocket, buffer, bytesRead, 0);

		if (bytesSent < 1000){
			printf("Jeg skriver %zu bytes\n", bytesSent);
		}
		if (bytesSent < 0) {
			error("ERROR sending file data");
		}
        totalSent += bytesSent;

        printf("Overført: %ld / %ld bytes \n", totalSent, fileSize);

        fflush(stdout);
	}

	if (totalSent != fileSize){
		printf("\nDer blev ikke sendt samme antal bytes, som filen består af\n\n");
	}

	printf("\nFærdig! Lukker fil.\n\n");
	fclose(fd);
	
}



int main()
{
	printf("Starting server...\n");

	int sockfd, newsockfd, portno;

	socklen_t clilen;
	uint8_t bufferRx[BUFSIZE];
	struct sockaddr_in serv_addr, cli_addr;
	int n;
	
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0) 
		error("ERROR opening socket");

	printf("Binding...\n");
	bzero((char *) &serv_addr, sizeof(serv_addr));
	portno = PORT_NO;
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_addr.s_addr = INADDR_ANY;
	serv_addr.sin_port = htons(portno);
	if (bind(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) 
		error("ERROR on binding");

	printf("Listen...\n");
	listen(sockfd,5);
	
	clilen = sizeof(cli_addr);

	while(true)
	{
		printf("Waiting for accept...\n");
		newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, &clilen);

		if (newsockfd < 0) error("ERROR on accept");
		else printf("Accepted\n");

		bzero(bufferRx,sizeof(bufferRx));

		readTextTCP(newsockfd, (char*)bufferRx, sizeof(bufferRx));

		printf("Fil ønsket fra klienten er: %s \n", bufferRx);

		long fileSize = getFilesize((char*)bufferRx);

		printf("Filens størrelse er %ld bytes \n", fileSize);

		uint8_t buffer_temp[1000];

		if (0 > (snprintf((char*)buffer_temp, sizeof(buffer_temp), "%ld", fileSize)))
		{
			error("Error ved omdannelse fra long til string");
		}

		if (fileSize == 0)
		{
			writeTextTCP(newsockfd, "Fil eksisterer ikke");
		}
		else 
		{

		char sizeText[256];
		sprintf(sizeText, "%ld", fileSize);

		writeTextTCP(newsockfd, sizeText);
		sendFile(newsockfd, (char*)bufferRx, fileSize);
		
		close(newsockfd);
		}

	}
	close(sockfd);

	

	return 0; 
}
