// Winsock 2, as src/tcp uses it. See windows.h.
#ifndef TD_WINSOCK2_H
#define TD_WINSOCK2_H

#include "windows.h"

typedef uintptr_t SOCKET;
#define INVALID_SOCKET (~(SOCKET)0)
#define SOCKET_ERROR (-1)
#define AF_INET 2
#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define SOL_SOCKET 0xffff
#define SO_BROADCAST 0x0020
#define SOMAXCONN 0x7fffffff
#define MSG_PEEK 0x2
#define FIONBIO 0x8004667eu
#define FD_READ 0x01
#define FD_ACCEPT 0x08
#define INADDR_BROADCAST 0xffffffffu
#define INADDR_NONE 0xffffffffu
#define WSAEWOULDBLOCK 10035
struct in_addr {
    union {
        struct { BYTE s_b1, s_b2, s_b3, s_b4; } S_un_b;
        struct { WORD s_w1, s_w2; } S_un_w;
        ULONG S_addr;
    } S_un;
};
#define s_addr S_un.S_addr
struct sockaddr { WORD sa_family; char sa_data[14]; };
struct sockaddr_in { short sin_family; WORD sin_port; in_addr sin_addr; char sin_zero[8]; };
struct hostent { char *h_name, **h_aliases; short h_addrtype, h_length; char **h_addr_list; };
#define h_addr h_addr_list[0]
struct WSADATA { WORD wVersion, wHighVersion; char szDescription[257], szSystemStatus[129]; WORD iMaxSockets, iMaxUdpDg; char *lpVendorInfo; };

extern "C" {
//: network
int WSAStartup(WORD version, WSADATA *);
int WSACleanup();
int WSAGetLastError();
int WSAEventSelect(SOCKET, HANDLE event, LONG what);
SOCKET socket(int family, int kind, int protocol);
SOCKET accept(SOCKET, sockaddr *, int *size);
int bind(SOCKET, const sockaddr *, int size);
int listen(SOCKET, int waiting);
int connect(SOCKET, const sockaddr *, int size);
int closesocket(SOCKET);
int ioctlsocket(SOCKET, LONG command, ULONG *value);
int setsockopt(SOCKET, int level, int option, const char *value, int size);
int getsockname(SOCKET, sockaddr *, int *size);
int send(SOCKET, const char *data, int size, int how);
int sendto(SOCKET, const char *data, int size, int how, const sockaddr *, int addressSize);
int recv(SOCKET, char *data, int size, int how);
int recvfrom(SOCKET, char *data, int size, int how, sockaddr *, int *addressSize);
int gethostname(char *name, int size);
hostent *gethostbyname(const char *name);
hostent *gethostbyaddr(const char *address, int size, int family);
ULONG inet_addr(const char *text);
char *inet_ntoa(in_addr);
ULONG htonl(ULONG);
WORD htons(WORD);
WORD ntohs(WORD);
}

#endif
