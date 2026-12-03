#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

int		ids[65536]; //id de chat de cada cliente
char	*msgs[65536]; //el buffer de mensajes pendientes de cada cliente (lo que ha enviado pero no termina en \n)
int		maxfd = 0, next_id = 0, sockfd; //sockfd es el socket de escucha del serv (puerta)
fd_set	afds, rfds, wfds; //active(registro maestro fds vivos, sockfd y clientes), read, write
char	buf_read[1001], buf_write[64]; //donde recv deja lo que llega, donde sprintf monta los mensajes del servidor

void	fatal(void)
{
	write(2, "Fatal error\n", 12);
	exit(1);
}

/* envía str a todos los clientes menos al autor */
void	notify(int author, char *str)
{
	for (int fd = 0; fd <= maxfd; fd++)
		if (FD_ISSET(fd, &wfds) && fd != author && fd != sockfd)
			send(fd, str, strlen(str), 0);
}

/* --- funciones del main.c del enunciado --- */
//* OK
int	extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int		i;

	*msg = 0;
	if (*buf == 0)
		return (0);
	i = 0;
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0)
				return (-1);
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

//* OK
char	*str_join(char *buf, char *add)
{
	char	*newbuf;
	int		len;

	if (buf == 0)
		len = 0;
	else
		len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (newbuf == 0)
		return (0);
	newbuf[0] = 0;
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}
/* ------------------------------------------ */

int	main(int ac, char **av)
{
	//! Quitamos primera linea
	//* OK pero quitamos cli
	struct sockaddr_in	servaddr;

	//! Hacer comprobacion que dice el subject
	if (ac != 2)
	{
		write(2, "Wrong number of arguments\n", 26);
		exit(1);
	}

	//! OK pero si falla (inferior a 0), fatal()
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0)
		fatal();
	
	//* OK (port con atoi)
	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = htonl(2130706433); // 127.0.0.1
	servaddr.sin_port = htons(atoi(av[1]));
	
	//! OK pero si falla, fatal()
	if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) != 0)
		fatal();
	
	//! OK pero si falla, fatal() y 128 en vez de 10
	if (listen(sockfd, 128) != 0)
		fatal();
	
	FD_ZERO(&afds);
	FD_SET(sockfd, &afds);
	maxfd = sockfd;

	//! Rehacer entero
	while (1)
	{
		rfds = wfds = afds;
		if (select(maxfd + 1, &rfds, &wfds, NULL, NULL) < 0)
			continue;
		for (int fd = 0; fd <= maxfd; fd++)
		{
			if (!FD_ISSET(fd, &rfds))
				continue;
			if (fd == sockfd) // nueva conexión
			{
				int cfd = accept(sockfd, NULL, NULL);
				if (cfd < 0)
					continue;
				if (cfd > maxfd)
					maxfd = cfd;
				ids[cfd] = next_id++;
				msgs[cfd] = NULL;
				FD_SET(cfd, &afds);
				sprintf(buf_write, "server: client %d just arrived\n", ids[cfd]);
				notify(cfd, buf_write);
				break;
			}
			int r = recv(fd, buf_read, 1000, 0);
			if (r <= 0) // desconexión
			{
				sprintf(buf_write, "server: client %d just left\n", ids[fd]);
				notify(fd, buf_write);
				free(msgs[fd]);
				msgs[fd] = NULL;
				FD_CLR(fd, &afds);
				close(fd);
				break;
			}
			// mensaje
			buf_read[r] = 0;
			msgs[fd] = str_join(msgs[fd], buf_read);
			if (!msgs[fd])
				fatal();
			char	*msg;
			int		ret;
			while ((ret = extract_message(&msgs[fd], &msg)) == 1)
			{
				sprintf(buf_write, "client %d: ", ids[fd]);
				notify(fd, buf_write);
				notify(fd, msg);
				free(msg);
			}
			if (ret == -1)
				fatal();
		}
	}
	return (0);
}
