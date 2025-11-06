/*Escucha todos los paquetes ethernet que llegan, pero se*/
/*desea el que le corresponde*/
#include "eth.h"
#include <sys/utsname.h>
int main(int argc, char *argv[])
{
  int sockfd, i, j, iTramaLen;
  ssize_t numbytes;
  byte sbBufferEther[BUF_SIZ], envioMac[BUF_SIZ];
  int iLen, iLenHeader, iLenTotal, iIndex;
  /*La cabecera Ethernet (eh) y sbBufferEther apuntan a lo mismo*/
  // struct ether_header *eh = (struct ether_header *)sbBufferEther;
  struct ether_header *eh = (struct ether_header *)envioMac;
  int saddr_size;
  struct sockaddr saddr;
  struct ifreq sirDatos;
  struct sockaddr_ll socket_address;
  int iEtherType;
  struct utsname uts;
  uname(&uts);

  char rpsMsj[] = "Te envio mi MAC para que me envies el mensaje ";
  if (argc != 2)
  {
    printf("Error en argumentos.\n\n");
    printf("ethdump INTERFACE\n");
    printf("Ejemplo: recv_eth eth0\n\n");
    exit(1);
  }
  /*Apartir de este este punto, argv[1] = Nombre de la interfaz.          */

  /*Podriamos recibir tramas de nuestro "protocolo" o de cualquier protocolo*/
  /*sin embargo, evitaremos esto y recibiremos de todo. Hay que tener cuidado*/
  /*if ((sockfd = socket(PF_PACKET, SOCK_RAW, htons(ETHER_TYPE))) == -1)*/
  /*Se abre el socket para "escuchar" todo sin pasar por al CAR*/
  if ((sockfd = socket(PF_PACKET, SOCK_RAW, htons(ETH_P_ALL))) == -1)
  {
    perror("Listener: socket");
    return -1;
  }

  /*Ahora obtenemos la MAC de la interface del host*/
  memset(&sirDatos, 0, sizeof(struct ifreq)); // inicializa sirDatos en 0
  for (i = 0; argv[1][i]; i++)
    sirDatos.ifr_name[i] = argv[1][i]; // la direccion mac que se manda se guarda en sirDatos
  if (ioctl(sockfd, SIOCGIFHWADDR, &sirDatos) < 0)
    perror("SIOCGIFHWADDR"); // Devuélveme la dirección MAC de la interfaz cuyo nombre está en sirDatos.ifr_name
  iIndex = sirDatos.ifr_ifindex;
  /*Se imprime la MAC del host*/
  printf("Direccion MAC de la interfaz de entrada aaa: %02x:%02x:%02x:%02x:%02x:%02x\n",
         (byte)(sirDatos.ifr_hwaddr.sa_data[0]), (byte)(sirDatos.ifr_hwaddr.sa_data[1]),
         (byte)(sirDatos.ifr_hwaddr.sa_data[2]), (byte)(sirDatos.ifr_hwaddr.sa_data[3]),
         (byte)(sirDatos.ifr_hwaddr.sa_data[4]), (byte)(sirDatos.ifr_hwaddr.sa_data[5]));

  /*Se mantiene en escucha*/
  do
  { /*Capturando todos los paquetes*/
    saddr_size = sizeof saddr;
    iTramaLen = recvfrom(sockfd, sbBufferEther, BUF_SIZ, 0, &saddr, (socklen_t *)(&saddr_size));
    /*Recibe todo lo que llegue. Llegara el paquete a otras capas dentro del host?*/
    char *nombreHost = uts.nodename;
    char *payload = (char *)(sbBufferEther + sizeof(struct ether_header));
    char nombreDestino[50]; // tamaño suficiente para pc1, pc2, etc.
    i = 0;

    // Copiamos sólo hasta que encontramos un espacio o fin
    while (i < ETHER_TYPE && payload[i] != ' ')
    {
      nombreDestino[i] = payload[i];
      i++;
    }
    nombreDestino[i] = '\0'; // terminamos string
    if (strcmp(nombreHost, nombreDestino) == 0)
    {
      unsigned char *macDestino = (unsigned char *)(sbBufferEther + 6);
      printf("Mensaje recibido de la MAC\n");
      imprimir_mac(macDestino);
      printf("Este mensaje es para mi (%s)\n", nombreHost);
      printf("\nContenido de la trama recibida:\n");

      printf("\n");
      vImprimeTrama(sbBufferEther);
      /*
        Codigo para crear la trama y enviarla a la MAC que llego
      */

      /*Se crea la trama para enviar la MAC*/
      memset(envioMac, 0, BUF_SIZ);
      /*MAC de origen*/
      eh->ether_shost[0] = ((uint8_t *)&sirDatos.ifr_hwaddr.sa_data)[0];
      eh->ether_shost[1] = ((uint8_t *)&sirDatos.ifr_hwaddr.sa_data)[1];
      eh->ether_shost[2] = ((uint8_t *)&sirDatos.ifr_hwaddr.sa_data)[2];
      eh->ether_shost[3] = ((uint8_t *)&sirDatos.ifr_hwaddr.sa_data)[3];
      eh->ether_shost[4] = ((uint8_t *)&sirDatos.ifr_hwaddr.sa_data)[4];
      eh->ether_shost[5] = ((uint8_t *)&sirDatos.ifr_hwaddr.sa_data)[5];
      /*MAC de destino*/

      memcpy(eh->ether_dhost, macDestino, 6);
      iLenHeader = sizeof(struct ether_header);
      if (strlen(rpsMsj) > ETHER_TYPE)
      {
        printf("El mensaje debe ser mas corto o incremente ETHER_TYPE\n");
        close(sockfd);
        exit(1);
      }
      // Copiar mensaje
      iLenHeader = sizeof(struct ether_header) + ETHER_TYPE;
      /* Falta arreglar la mac de salida
             Primero copiamos la MAC propia dentro del payload
      for (i = 0; i < 6; i++)
      {
        envioMac[iLenHeader + i] = ((uint8_t *)&sirDatos.ifr_hwaddr.sa_data)[i];
      }

       Luego copiamos el mensaje después de esos 6 bytes
      for (j = 0; rpsMsj[j] && (i + j < ETHER_TYPE); j++)
      {
        envioMac[iLenHeader + i + j] = rpsMsj[j];
      }

      int k = i + j;
      while (k < ETHER_TYPE)
      {
        envioMac[iLenHeader + k] = ' ';
        k++;
      }
      */
      /* Longitud total de la cabecera + payload */
      for (i = 0; ((rpsMsj[i]) && (i < ETHER_TYPE)); i++)
        envioMac[iLenHeader + i] = rpsMsj[i];
      if (i < ETHER_TYPE)
      { /*Rellenamos con espacios en blanco*/
        while (i < ETHER_TYPE)
        {
          envioMac[iLenHeader + i] = ' ';
          i++;
        }
      }
      iLenHeader = iLenHeader + i;

      /* Tipo de protocolo */
      eh->ether_type = htons(ETHER_TYPE);

      /* Agregar FCS (4 bytes en 0) */
      for (i = 0; i < 4; i++)
        envioMac[iLenHeader + i] = 0;

      iLenTotal = iLenHeader + 4;

      /*Procedemos al envio de la trama*/
      socket_address.sll_ifindex = iIndex;
      socket_address.sll_halen = ETH_ALEN;
      memcpy(socket_address.sll_addr, macDestino, 6);

      iLen = sendto(sockfd, envioMac, iLenTotal, 0, (struct sockaddr *)&socket_address, sizeof(struct sockaddr_ll));
      if (iLen < 0)
        printf("El enviodddd de la MAC falló \n");
      printf("\nContenido de la trama enviada:\n\n");
      vImprimeTrama(envioMac);
    }

    /*
    if (iLaTramaEsParaMi(sbBufferEther, &sirDatos))
    {
      printf("\nContenido de la trama recibida:\n");
      vImprimeTrama(sbBufferEther);
    }
      */
  } while (1);
  close(sockfd);
  return (0);
}
void imprimir_mac(unsigned char *mac)
{
  // Definimos el tamaño de la MAC como 6 bytes
  int i;
  for (i = 0; i < 6; i++)
  {
    // %02X :
    // %X  -> Imprime el byte actual en formato hexadecimal (mayúsculas)
    // 02  -> Asegura que siempre se usen 2 dígitos (rellenando con '0' si es necesario)
    printf("%02X", mac[i]);

    // Imprime los dos puntos (:) después de cada byte, excepto el último
    if (i < 5)
    {
      printf(":");
    }
  }
  printf("\n"); // Salto de línea al final
}
