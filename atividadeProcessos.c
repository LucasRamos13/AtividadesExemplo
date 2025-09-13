#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <math.h>
#include <time.h>
#include <netinet/in.h>

//Variaveis globais planta
typedef struct No {
    char* msg;
    struct No* proximo;
    struct timespec execucao;
} No;
struct No* cabeca;

double inAngle = 50.0;
double level   = 0.4;
double MAX     = 80;
bool   ligado  = FALSE;

//Para comunicacao
#define BUFFSIZE 255
void Die(char *mess) { perror(mess); exit(1); }
void *plant();
void *removerAntigos();
void *grafico();

//Buffer (lista encadeada) de comandos recebidos________________________________________________

void inserir(const char* comando) {
    No* novo = malloc(sizeof(No));
    novo->valor = malloc(strlen(comando) + 1);
    strcpy(novo->valor, comando);
    clock_gettime(CLOCK_MONOTONIC_RAW, &novo->execucao)
    novo->proximo = NULL;

    if (*cabeca == NULL) {
        *cabeca = novo;
        return;
    }

    No* atual = *cabeca;
    while (atual->proximo != NULL) {
        atual = atual->proximo;
    }
    atual->proximo = novo;
}

No* contemDuplicata(const char *texto) {
    for (No *atual = cabeca; atual != NULL; atual = atual->proximo) {
        if (strcmp(atual->valor, texto) == 0) {
            return atual;
        }
    }
    return NULL;
}

void removerAntigos() {
    No* atual = *cabeca;
    No* anterior = NULL;
    struct timespec agora;
    clock_gettime(CLOCK_MONOTONIC_RAW, &agora);

    while (atual != NULL && (agora.tv_sec - atual->execucao.tv_sec) < 30) {
        anterior = atual;
        atual = atual->proximo;
    }

    if (atual == NULL) return;

    if (anterior == NULL) {
        *cabeca = atual->proximo;
    } else {
        anterior->proximo = atual->proximo;
    }

    free(atual->valor);
    free(atual);
}

void zerarBuffer() {
    No* atual;
    while (cabeca != NULL) {
        atual = cabeca;
        cabeca = cabeca->proximo;
        free(atual->valor);
        free(atual);
    }
}
//_________________________________________________________________________________________________

//Simulacao da planta//____________________________________________________________________________

int outAngle(long int T){
  if (T <= 0) {
  return 50;
  }
  if (T < 20000) {
  return (50+T/400);
  }
  if (T < 30000) {
  return 100;
  }
  if (T < 50000) {
  return (100 - (T-30000)/250);
  }
  if (T < 70000) {
  return (20 + (T-50000)/1000);
  }
  if (T < 100000) {
  return(40+20*cos((T-70000)*2*M_PI/10000));
  }
  return 100;
}

void iniciar(){
  inAngle = 50.0;
  level   = 0.4;
  MAX     = 80;
  delta   = 0;
  zerarBuffer();
  ligado  = TRUE;
}

void plant(){
  if(ligado){
    if (delta > 0) {
      if (delta < 0.01*dT) {
        inAngle = inAngle+delta;
        delta = 0;
      }else{
        inAngle = inAngle +0.01*dT;
        delta -= 0.01*dT;
      }
    }else{
      if (delta > -0.01*dT) {
        inAngle = inAngle+delta;
        delta = 0;
      }else{
        inAngle := inAngle - 0.01*dT;
        delta += 0.01*dT;
      }
    }
    double influx = 1*sin(M_PI/2*inAngle/100);
    double outflux = (MAX/100)*(level/1.25+0.2)*sin(M_PI/2*outAngle/100);
    level = level+0.00002*dT*(influx - outflux);
  }
}

//_________________________________________________________________________________________________

int main(int argc, char *argv[]) {
  int sock;
  struct sockaddr_in echoserver;
  struct sockaddr_in echoclient;
  char buffer[BUFFSIZE];
  unsigned int echolen, clientlen, serverlen;
  int received = 0;

  pthread_t threadPlanta, threadLimpar, threadGrafico;

  /* Create the UDP socket */
  if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
    Die("Failed to create socket");
  }
  /* Construct the server sockaddr_in structure */
  memset(&echoserver, 0, sizeof(echoserver));       /* Clear struct */
  echoserver.sin_family = AF_INET;                  /* Internet/IP */
  echoserver.sin_addr.s_addr = htonl(INADDR_ANY);   /* Any IP address */
  echoserver.sin_port = htons(8600);                /* server port */

  /* Bind the socket */
  serverlen = sizeof(echoserver);
  if (bind(sock, (struct sockaddr *) &echoserver, serverlen) < 0) {
    Die("Failed to bind server socket");
  }

   iret1 = pthread_create( &threadPlanta, NULL, plant, NULL);
	     if(iret1)
	     {
	         fprintf(stderr,"Error - pthread_create() return code: %d\n",iret1);
	         exit(EXIT_FAILURE);
	     }
    iret2 = pthread_create( &threadPlanta, NULL, removerAntigos, NULL);
	     if(iret2)
	     {
	         fprintf(stderr,"Error - pthread_create() return code: %d\n",iret2);
	         exit(EXIT_FAILURE);
	     }
    iret3 = pthread_create( &threadPlanta, NULL, grafico, NULL);
	     if(iret3)
	     {
	         fprintf(stderr,"Error - pthread_create() return code: %d\n",iret3);
	         exit(EXIT_FAILURE);
	     }

  /* Run until cancelled */
  while (1) {
    /* Receive a message from the client */
    clientlen = sizeof(echoclient);
    if ((received = recvfrom(sock, buffer, BUFFSIZE, 0,
			     (struct sockaddr *) &echoclient,
			     &clientlen)) < 0) {
      Die("Failed to receive message");
    }
    buffer[received] = '\0';
    //Verifica se comando nao e duplicado (30 segundos)
    bool novoComando = TRUE;
    int idComando = 0;
    if (contemDuplicata(buffer) != NULL){ //Apenas reenviar confirmacao para o cliente
      novoComando = FALSE;
    }else{ //Novo comando (pode ser processado)
            if(strncmp(buffer, "OpenValve#", 10) == 0){
        //Abrir valvula
        idComando = 1;
      }else if(strncmp(buffer, "CloseValve#", 11) == 0){
        //Fechar valvula
        idComando = 2;
      }else if(strncmp(buffer, "SetMax!", 7) == 0){
        //set maximo
        idComando = 3;
      }else if(strncmp(buffer, "GetLevel!", 9) == 0){
        //Pegar nivel
        idComando = 4;
      }else if(strncmp(buffer, "CommTest!", 9) == 0){
        //Teste de comunicacao
        idComando = 5;
      }else if(strncmp(buffer, "Start!", 6) == 0){
        //Start
        idComando = 6;
      }
    }
    char resposta[BUFFSIZE];
    int tamRes = 1;
    char *seq_str;
    char *value_str;
    int seq, value;
    switch(idComando){
      case 0:
        strcpy(resposta, "Err!");
        tamRes = 5;
      break;
      case 6:
        strcpy(resposta, "Start#OK!");
        iniciar();
        tamRes = 10;
      break;
      case 5:
        strcpy(resposta, "Comm#OK!");
        tamRes = 9;
      break;
      case 4:
        char num_str[4]
        sprintf(num_srt, "%d", (int)round(level*100));
        strcpy(resposta, strcat("Level#", numero_str));
        tamRes = 7 + strlen(numero_str);
      break;
      case 3:
        value_str = strtok(buffer, "#");
        value_str = strtok(NULL, "!");
        value = atoi(value_str);
        if(value => 0 && value <= 100){
          MAX = value;
          strcpy(resposta, strcat("Max#", value_str));
          tamRes = 5 + strlen(value_str);
        }
      break;
      case 2:
        seq_str = strtok(buffer, "#");
        seq_str = strtok(NULL, "#");
        value_str = strtok(NULL, "!");
        seq = atoi(seq_str);
        value = atoi(value_str);
        if (novoComando){
          delta -= value;
        }
        strcpy(resposta, strcat("Close#", seq_str));
        tamRes = 7 + strlen(seq_str);
      break;
      case 1:
        seq_str = strtok(buffer, "#");
        seq_str = strtok(NULL, "#");
        value_str = strtok(NULL, "!");
        seq = atoi(seq_str);
        value = atoi(value_str);
        if (novoComando){
          delta += value;
        }
        strcpy(resposta, strcat("Close#", seq_str));
        tamRes = 7 + strlen(seq_str);
      break;
    }

    /* Send the message back to client */
    if (sendto(sock, resposta, tamRes, 0,
	       (struct sockaddr *) &echoclient,
	       sizeof(echoclient)) != tamRes) {
      Die("Mismatch in number of echo'd bytes");
    }
  }
}


