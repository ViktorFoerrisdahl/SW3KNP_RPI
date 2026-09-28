/* Creates a datagram server.  The port
number is passed as an argument.  This
server runs forever
Based on example: https://www.linuxhowtos.org/C_C++/socket.htm

Modified: Michael Alrøe
*/

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define PORT_NUMBER 9000 //bruger defines for at gøre læseligheden bedre

void error(const char *msg) //bruger vedlagt error funktion
{
	perror(msg);
	exit(0);
}

int main(int argc, char *argv[])
{
	printf("Starting measurement UDP server...\n");

	//starter server med socket osv.
	int sock, n;
	socklen_t fromlen;
	struct sockaddr_in server;
	struct sockaddr_in from;
	char buf[256];

	//tjekker om der er argumenter, da det ikke er tilladt.
	if (argc > 1)
		error("ERROR, No arguments allowed\n");

	//danner socket
	sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0)
		error("ERROR, socket");
	bzero(&server, sizeof(server));
	server.sin_family = AF_INET;
	server.sin_addr.s_addr = INADDR_ANY;
	server.sin_port = PORT_NUMBER;

	printf("Binding...\n");
	if (bind(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
		error("ERROR, binding");

	fromlen = sizeof(from);
	while (1)
	{
		printf("Ready for receive...\n");
		//Modtager fra socket
		n = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&from, &fromlen);
		if (n < 0)
			error("ERROR, recvfrom");
		buf[n] = 0; // handle null termination
		//udprinter modtaget char, som skal angive vores kommando:
		printf("Received a command: %s \n", buf);
		//tjekker om buffer indeholder en af de fire bogstaver, som udløser en kommando
		if (buf[0] == 'u' || buf[0] == 'U') //bruger OR, da både stort og lille bogstav er tiladt
		{
			FILE *fd = fopen("/proc/uptime", "rb"); //åbner ønsker fil i read binary, da vi ikke skal modificere den

			if (fd == NULL) //error handling
			{
				error("Kunne ikke åbne filen\n");
			}
			// tømmer buffer for at få plads til data fra uptime
			bzero(buf, sizeof(buf));
			//læser 256 bytes fra filen og sætter dem ind i bufferen
			fread(buf, 1, 256, fd);
			//sender bufferen retur til clienten med info fra filen.
			n = sendto(sock, buf, strlen(buf), 0, (struct sockaddr *)&from, fromlen);
			if (n < 0)
			{
				error("ERROR, sendto ved u eller U");
			}
		}
		else if (buf[0] == 'l' || buf[0] == 'L') //Samme logik som ved 'u' og 'U'
		{
			FILE *fd = fopen("/proc/loadavg", "rb");

			if (fd == NULL)
			{
				error("Kunne ikke åbne filen\n");
			}

			bzero(buf, sizeof(buf));

			fread(buf, 1, 256, fd);

			n = sendto(sock, buf, strlen(buf), 0, (struct sockaddr *)&from, fromlen);
			if (n < 0)
			{
				error("ERROR, sendto ved l eller L");
			}
		}
		else
		{
			//hvis kommandoen ikke findes.
			bzero(buf, sizeof(buf)); //tømmer buffer
			//Laver string "kommando findes ikke" om til char og indsætter i bufferen og sender retur til clienten
			snprintf(buf, sizeof buf, "%s", "Kommando findes ikke");
			n = sendto(sock, buf, strlen(buf), 0, (struct sockaddr *)&from, fromlen);
		}
	}

	return 0;
}
