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

#define PORT_NUMBER 9000

void error(const char *msg)
{
	perror(msg);
	exit(0);
}

int main(int argc, char *argv[])
{
	printf("Starting measurement UDP server...\n");
	int sock, n;
	socklen_t fromlen;
	struct sockaddr_in server;
	struct sockaddr_in from;
	char buf[256];

	if (argc > 1)
		error("ERROR, No arguments allowed\n");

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
		n = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&from, &fromlen);
		if (n < 0)
			error("ERROR, recvfrom");
		buf[n] = 0; // handle null termination
		printf("Received a command: %s \n", buf);

		if (buf[0] == 'u' || buf[0] == 'U')
		{
			FILE *fd = fopen("/proc/uptime", "rb");

			if (fd == NULL)
			{
				error("Kunne ikke åbne filen\n");
			}

			size_t bytesRead;
			bzero(buf, sizeof(buf));

			bytesRead = fread(buf, 1, 256, fd);

			n = sendto(sock, buf, strlen(buf), 0, (struct sockaddr *)&from, fromlen);
			if (n < 0)
			{
				error("ERROR, sendto ved u eller U");
			}
		}
		else if (buf[0] == 'l' || buf[0] == 'L')
		{
			FILE *fd = fopen("/proc/loadavg", "rb");

			if (fd == NULL)
			{
				error("Kunne ikke åbne filen\n");
			}

			size_t bytesRead;
			bzero(buf, sizeof(buf));

			bytesRead = fread(buf, 1, 256, fd);

			n = sendto(sock, buf, strlen(buf), 0, (struct sockaddr *)&from, fromlen);
			if (n < 0)
			{
				error("ERROR, sendto ved l eller L");
			}
		}
		else
		{
			bzero(buf, sizeof(buf));
			snprintf(buf, sizeof buf, "%s", "Kommando findes ikke");
			n = sendto(sock, buf, strlen(buf), 0, (struct sockaddr *)&from, fromlen);
		}
	}

	return 0;
}
