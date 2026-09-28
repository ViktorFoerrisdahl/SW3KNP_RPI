#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h> 
#include "iknlib.h"

#define PORT_NUMBER 9000 // bruger define til portnumber, readspeed og buffersize for bedre læselighed
#define READ_SPEED 1000
#define BUFFER_SIZE 200

void error(const char *msg) //bruger vedlagt error funktion
{
	perror(msg);
	exit(1);
}

int main(int argc, char *argv[])
{
	printf("Starting client...\n");

    printf("Henter %s fra serveren \n", argv[2]); //udprinter navnet på den fil, som vi ønsker at hente fra serveren

	if (argc < 3){
	    error( "ERROR usage: ""hostname"",  ""filename""\n");
	}

	//Det næste kode følger blot eksemplerne fra demosocket, men med vores egne defines for læseligheden
	int sockfd{};
	int portnumber = PORT_NUMBER;
	int n{};
	long fileSize{};
	uint8_t buffer[BUFFER_SIZE];

	struct sockaddr_in serv_addr;
	struct hostent *server;

	if ((sockfd = socket(AF_INET, SOCK_STREAM,0)) < 0)
	{
		error("ERROR opening socket");
	}

	if ((server = gethostbyname(argv[1])) == NULL)
	{
		error("ERROR no such host");
	}

	printf("Server at: %s, port: %i\n", argv[1], portnumber); //Udprinter ip og portnumber på serveren til clienten

	printf("Connect...\n");

	bzero((char *) &serv_addr, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
	bcopy((char *)server->h_addr_list[0], (char *)&serv_addr.sin_addr.s_addr, server->h_length);
	serv_addr.sin_port = htons(portnumber);
	if (connect(sockfd,(struct sockaddr *) &serv_addr,sizeof(serv_addr)) < 0) 
	    error("ERROR connecting");

	//Spørger om filstørrelsen fra serveren over socket
	writeTextTCP(sockfd,argv[2]);

    bzero(buffer,sizeof(buffer));

	//Læser filesize fra socket
	fileSize = readFileSizeTCP(sockfd);

	//udprinter filesize til client
    printf("Størrelse på filen er %ld bytes \n", fileSize);

	if (fileSize == 0)
	{
		error("Filen findes ikke");

	}
	//Åbner en ny fil på client siden med samme navn som den ønskede fil, som vi gerne vil have fra serveren
	//Åbnes i "write binary", da vi ønsker at skrive det info vi får fra serveren og derved gendanne filen
	FILE* fd = fopen(argv[2], "wb");

	char buffer_laes[READ_SPEED];
    size_t bytesRead;
    long totalReceived = 0;
	bzero(buffer_laes, sizeof(buffer_laes));

	// Læser 1000 bytes ind i buffer og skriver dem ind i vores nye fil og giver status imens
    while ((bytesRead = recv(sockfd, buffer_laes, sizeof(buffer_laes), MSG_WAITALL)) > 0) {

		if (bytesRead != 1000){
			printf("Jeg læser %zu bytes\n", bytesRead);
			}

		size_t bytesWritten = fwrite(buffer_laes, 1, bytesRead, fd);

		if (bytesWritten != 1000){
			printf("Jeg skriver %zu bytes\n", bytesWritten);
			}

		if (bytesWritten < 0) {
			error("ERROR writing file data");
		}

        totalReceived += bytesWritten;

        printf("Overført: %ld / %ld bytes \n", totalReceived, fileSize);
        fflush(stdout);
	}

	printf("\nFilen er overført\n");


	return 0;
}
