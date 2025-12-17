#include "server.h"
#include "beatbox.h"
#include "audioMixer.h"

#define PORT 12345
#define MAXLINE 1000

extern bool isOn;

int listenfd = -1;
static struct sockaddr_in servaddr, cliaddr;
static socklen_t clientLen=0;
static char command[16] =  "";

pthread_t tidServer;

int is_blank(const char *s)
{
    while ((*s==' ')||(*s=='\t')||(*s=='\r')||(*s=='\n')) 
    {
        s++;
    }
    return *s=='\0';
}

void trim(char *s)
{
    size_t n =  strlen(s);
    if(n==0){
        return;
    }
    while (n > 0 && ((s[n-1] == '\r') ||( s[n-1] == '\n'))){
        --n;
        s[n] = '\0';
    }

}

int send_to_client(const void *buf, size_t len, const struct sockaddr *p, socklen_t pl)
{
    return sendto(listenfd, buf, len, 0, p, pl) == (ssize_t)len;
}

void server_init(void){
    
    bzero(&servaddr, sizeof(servaddr));


    // Create a UDP Socket
    listenfd = socket(AF_INET, SOCK_DGRAM, 0);        
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(PORT);
    servaddr.sin_family = AF_INET; 
 
    // bind server address to socket descriptor
    bind(listenfd, (struct sockaddr*)&servaddr, sizeof(servaddr));

    pthread_create(&tidServer, NULL,runServer,0);

    return;
}

void* runServer(void *arg){

    (void) arg;

    int retnum=0;
    clientLen = sizeof(cliaddr);


    while(true){

        char buffer[1024];

        int n = recvfrom(listenfd, buffer, sizeof(buffer), 0, (struct sockaddr*)&cliaddr,&clientLen); //receive message from server


        buffer[n] = '\0';
        trim(buffer);
        //printf("%s",buffer);

        const char *cmd = buffer;
        char retmsg[8];




        //printf(cmd);

        if (!strcmp(cmd, "mode null")){

            retnum=getBeatNum();
            snprintf(retmsg, sizeof(retmsg), "%d",retnum);
            send_to_client(retmsg, strlen(retmsg),(struct sockaddr *)&cliaddr, clientLen);

        }         
        else if (!strcmp(cmd, "volume null"))
        {
            retnum=AudioMixer_getVolume();
            snprintf(retmsg, sizeof(retmsg), "%d",retnum);
            send_to_client(retmsg, strlen(retmsg),(struct sockaddr *)&cliaddr, clientLen);
        }         
        else if (!strcmp(cmd, "tempo null"))
        {
            retnum=getBPM();
            snprintf(retmsg, sizeof(retmsg), "%d",retnum);
            send_to_client(retmsg, strlen(retmsg),(struct sockaddr *)&cliaddr, clientLen);
        }
        else if (!strcmp(cmd, "mode 0"))
        {
            setBeat(0);
            send_to_client("0", strlen("0"),(struct sockaddr *)&cliaddr, clientLen);
        }         
        else if (!strcmp(cmd, "mode 1"))
        {
            setBeat(1);
            send_to_client("1", strlen("1"),(struct sockaddr *)&cliaddr, clientLen);
        }         
        else if (!strcmp(cmd, "mode 2"))
        {
            setBeat(2);
            send_to_client("2", strlen("2"),(struct sockaddr *)&cliaddr, clientLen);
        }
        else if (!strcmp(cmd, "play 0"))
        {
            playHiHat();
            send_to_client("NULL", strlen("NULL"),(struct sockaddr *)&cliaddr, clientLen);
        }         
        else if (!strcmp(cmd, "play 1"))
        {
            playSnare();
            send_to_client("NULL", strlen("NULL"),(struct sockaddr *)&cliaddr, clientLen);
        }         
        else if (!strcmp(cmd, "play 2"))
        {
            playBase();
            send_to_client("NULL", strlen("NULL"),(struct sockaddr *)&cliaddr, clientLen);
        }
        
         else if (!strcmp(cmd, "stop"))
        {
            const char *msg = "Program terminating.\n";
            send_to_client(msg, strlen(msg), (struct sockaddr *)&cliaddr, clientLen);
            isOn=false;  
            break; 

        } else {
            if(cmd[0]=='v'){
                AudioMixer_setVolume(atoi(&cmd[7]));
                retnum=AudioMixer_getVolume();
                snprintf(retmsg, sizeof(retmsg), "%d",retnum);
                send_to_client(retmsg, strlen(retmsg),(struct sockaddr *)&cliaddr, clientLen);

            } else if(cmd[0]=='t'){
                setBPM(atoi(&cmd[6]));
                retnum=getBPM();
                snprintf(retmsg, sizeof(retmsg), "%d",retnum);
                send_to_client(retmsg, strlen(retmsg),(struct sockaddr *)&cliaddr, clientLen);

            } else{
            send_to_client("NULL", strlen("NULL"),(struct sockaddr *)&cliaddr, clientLen);
            }
        }
    }

    return NULL;
}

void server_cleanup(void)
{

    if (listenfd >= 0)
    {
        int s = listenfd;
        listenfd = -1;
        close(s);
    }

    if (tidServer)
    {
        (void)pthread_join(tidServer, NULL);
        tidServer = 0;
    }

    command[0] = '\0';
}