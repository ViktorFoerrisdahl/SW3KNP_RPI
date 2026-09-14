/* A simple server in the internet domain using TCP
The port number is passed as an argument
Based on example: https://www.linuxhowtos.org/C_C++/socket.htm

Modified: Michael Alrøe
Extended to support file server!
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "iknlib.h"

#define BUFFERSIZE_READ 200

#define PORT_NUMBER 9001
#define WRITE_SPEED 1000

float percentageSent(long sent, long fileSize)
{
	return fileSize / sent * 100;
}

void error(const char *msg)
{
	perror(msg);
	exit(1);
}

/**
 * @brief Sends a file to a client socket
 * @param clientSocket Socket stream to client
 * @param fileName Name of file to be sent to client
 * @param fileSize Size of file
 */
void sendFile(int clientSocket, const char *fileName, long fileSize)
{
	printf("Sending: %s, size: %li\n", fileName, fileSize);

	long bytes_sent = 0;
	uint8_t Buffer[WRITE_SPEED];
	size_t numBytes;
	FILE *fp;

	fp = fopen(fileName, "rb");
	if (fp == NULL)
	{
		error("ERROR Could not open file");
	}

	numBytes = fread(Buffer, 1, sizeof(Buffer), fp); // læser 1000 bytes

	while (numBytes)
	{
		writeTextTCP(clientSocket, (char *)Buffer);
		bytes_sent += numBytes;
		printf("%li, procent af filen er blevet sendt\n", percentageSent(bytes_sent, fileSize));
	}
}

int main()
{
	printf("Starter tandhjulene i serveren\n");

	int sockfd, newsockfd, portno;

	socklen_t clilen;
	uint8_t bufferRx[BUFFERSIZE_READ];
	struct sockaddr_in serv_addr, cli_addr;
	int n;

	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0)
		error("ERROR opening socket");

	printf("Binding...\n");
	bzero((char *)&serv_addr, sizeof(serv_addr));
	portno = PORT_NUMBER;
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_addr.s_addr = INADDR_ANY;
	serv_addr.sin_port = htons(portno);
	if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
		error("ERROR on binding");

	printf("Listen...\n");
	listen(sockfd, 5);

	clilen = sizeof(cli_addr);

	for (;;)
	{

		printf("Venter i accept tilstand\n");

		newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &clilen);

		if (newsockfd < 0)
		{
			error("ERROR on accept");
		}
		else
		{
			printf("Accepted\n");
		}

		bzero(bufferRx, sizeof(bufferRx)); // sætter read buffer til 0 overalt

		n = read(newsockfd, bufferRx, sizeof(bufferRx));

		if (n < 0)
		{
			error("ERROR reading from socket");
		}
		else
		{
			printf("n: %i \n", n);
			printf("filesize: %l", getFilesize((char *)bufferRx));
		}

		if (getFilesize((char *)bufferRx) == 0)
		{
			char empty[0];
			sendFile(newsockfd, empty, 0);
			error("ERROR There is no file with that name");
		}
		else
		{
			sendFile(newsockfd,(char *)bufferRx, getFilesize((char *)bufferRx));
		}

		close(newsockfd);
	}
	close(sockfd);

	return 0;
}