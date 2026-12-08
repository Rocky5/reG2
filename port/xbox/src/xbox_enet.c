/*
 * ENet 1.3.18 platform layer for Original Xbox (OXDK + MS XDK xnet.lib / winsockx.h).
 * Enables standard LAN/Internet UDP sockets via XNET_STARTUP_BYPASS_SECURITY.
 */
#define ENET_BUILDING_LIB 1
#include "enet/enet.h"
#include <xtl.h>
#include <winsockx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static enet_uint32 timeBase = 0;
static int xnetStarted = 0;

int enet_initialize(void)
{
    WSADATA wsaData;

    if (!xnetStarted)
    {
        XNetStartupParams xnsp;
        memset(&xnsp, 0, sizeof(xnsp));
        xnsp.cfgSizeOfStruct = sizeof(xnsp);
        xnsp.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
        if (XNetStartup(&xnsp) != 0)
        {
            OutputDebugStringA("[reG2] XNetStartup failed\r\n");
            return -1;
        }
        xnetStarted = 1;
    }

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        OutputDebugStringA("[reG2] WSAStartup failed\r\n");
        return -1;
    }

    /* Wait briefly for DHCP/static IP to come ready on retail boots (instant on XBDM). */
    {
        XNADDR xnaddr;
        DWORD status = XNET_GET_XNADDR_PENDING;
        DWORD start = GetTickCount();
        while ((status = XNetGetTitleXnAddr(&xnaddr)) == XNET_GET_XNADDR_PENDING)
        {
            if (GetTickCount() - start > 3000)
            {
                break;
            }
            Sleep(50);
        }
        if (status != XNET_GET_XNADDR_PENDING && status != XNET_GET_XNADDR_NONE)
        {
            char msg[128];
            const unsigned char* ip = (const unsigned char*)&xnaddr.ina.s_addr;
            snprintf(msg, sizeof(msg), "[reG2] XNet ready: IP %u.%u.%u.%u (flags=0x%lx)\r\n",
                     ip[0], ip[1], ip[2], ip[3], (unsigned long)status);
            OutputDebugStringA(msg);
        }
        else
        {
            OutputDebugStringA("[reG2] XNet warning: no IP address acquired yet\r\n");
        }
    }

    return 0;
}

void enet_deinitialize(void)
{
    WSACleanup();
    if (xnetStarted)
    {
        XNetCleanup();
        xnetStarted = 0;
    }
}

enet_uint32 enet_host_random_seed(void)
{
    return (enet_uint32)GetTickCount();
}

enet_uint32 enet_time_get(void)
{
    return (enet_uint32)GetTickCount() - timeBase;
}

void enet_time_set(enet_uint32 newTimeBase)
{
    timeBase = (enet_uint32)GetTickCount() - newTimeBase;
}

int enet_address_set_host_ip(ENetAddress* address, const char* name)
{
    enet_uint8 vals[4] = {0, 0, 0, 0};
    int i;

    for (i = 0; i < 4; ++i)
    {
        const char* next = name + 1;
        if (*name != '0')
        {
            long val = strtol(name, (char**)&next, 10);
            if (val < 0 || val > 255 || next == name || next - name > 3)
            {
                return -1;
            }
            vals[i] = (enet_uint8)val;
        }

        if (*next != (i < 3 ? '.' : '\0'))
        {
            return -1;
        }
        name = next + 1;
    }

    memcpy(&address->host, vals, sizeof(enet_uint32));
    return 0;
}

int enet_address_set_host(ENetAddress* address, const char* name)
{
    if (!name || !*name)
    {
        return -1;
    }
    if (enet_address_set_host_ip(address, name) == 0)
    {
        return 0;
    }

    /* Fall back to Xbox XNet DNS lookup for hostnames. */
    WSAEVENT ev = WSACreateEvent();
    XNDNS* pDns = NULL;
    if (ev != WSA_INVALID_EVENT && XNetDnsLookup(name, ev, &pDns) == 0 && pDns != NULL)
    {
        WaitForSingleObject(ev, 3000);
        if (pDns->iStatus == 0 && pDns->cina > 0)
        {
            address->host = (enet_uint32)pDns->aina[0].s_addr;
            XNetDnsRelease(pDns);
            WSACloseEvent(ev);
            return 0;
        }
        XNetDnsRelease(pDns);
    }
    if (ev != WSA_INVALID_EVENT)
    {
        WSACloseEvent(ev);
    }
    return -1;
}

int enet_address_get_host_ip(const ENetAddress* address, char* name, size_t nameLength)
{
    const unsigned char* b = (const unsigned char*)&address->host;
    int n = snprintf(name, nameLength, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    return (n < 0 || (size_t)n >= nameLength) ? -1 : 0;
}

int enet_address_get_host(const ENetAddress* address, char* name, size_t nameLength)
{
    return enet_address_get_host_ip(address, name, nameLength);
}

int enet_socket_bind(ENetSocket sock, const ENetAddress* address)
{
    struct sockaddr_in sin;
    memset(&sin, 0, sizeof(sin));
    sin.sin_family = AF_INET;

    if (address != NULL)
    {
        sin.sin_port = ENET_HOST_TO_NET_16(address->port);
        sin.sin_addr.s_addr = address->host;
    }
    else
    {
        sin.sin_port = 0;
        sin.sin_addr.s_addr = INADDR_ANY;
    }

    return bind(sock, (struct sockaddr*)&sin, sizeof(sin)) == SOCKET_ERROR ? -1 : 0;
}

int enet_socket_get_address(ENetSocket sock, ENetAddress* address)
{
    struct sockaddr_in sin;
    int sinLength = sizeof(sin);

    if (getsockname(sock, (struct sockaddr*)&sin, &sinLength) == SOCKET_ERROR)
    {
        return -1;
    }

    address->host = (enet_uint32)sin.sin_addr.s_addr;
    address->port = ENET_NET_TO_HOST_16(sin.sin_port);
    return 0;
}

int enet_socket_listen(ENetSocket sock, int backlog)
{
    return listen(sock, backlog < 0 ? SOMAXCONN : backlog) == SOCKET_ERROR ? -1 : 0;
}

ENetSocket enet_socket_create(ENetSocketType type)
{
    return socket(AF_INET, type == ENET_SOCKET_TYPE_DATAGRAM ? SOCK_DGRAM : SOCK_STREAM,
                  type == ENET_SOCKET_TYPE_DATAGRAM ? IPPROTO_UDP : IPPROTO_TCP);
}

int enet_socket_set_option(ENetSocket sock, ENetSocketOption option, int value)
{
    int result = SOCKET_ERROR;
    switch (option)
    {
        case ENET_SOCKOPT_NONBLOCK:
        {
            u_long nonBlocking = (u_long)value;
            result = ioctlsocket(sock, FIONBIO, &nonBlocking);
            break;
        }
        case ENET_SOCKOPT_BROADCAST:
            result = setsockopt(sock, SOL_SOCKET, SO_BROADCAST, (char*)&value, sizeof(int));
            break;
        case ENET_SOCKOPT_REUSEADDR:
            result = setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (char*)&value, sizeof(int));
            break;
        case ENET_SOCKOPT_RCVBUF:
            result = setsockopt(sock, SOL_SOCKET, SO_RCVBUF, (char*)&value, sizeof(int));
            break;
        case ENET_SOCKOPT_SNDBUF:
            result = setsockopt(sock, SOL_SOCKET, SO_SNDBUF, (char*)&value, sizeof(int));
            break;
        case ENET_SOCKOPT_RCVTIMEO:
            result = setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&value, sizeof(int));
            break;
        case ENET_SOCKOPT_SNDTIMEO:
            result = setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, (char*)&value, sizeof(int));
            break;
        case ENET_SOCKOPT_NODELAY:
            result = setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, (char*)&value, sizeof(int));
            break;
        case ENET_SOCKOPT_TTL:
            /* XNet does not expose IP_TTL; ignore cleanly. */
            result = 0;
            break;
        default:
            break;
    }
    return result == SOCKET_ERROR ? -1 : 0;
}

int enet_socket_get_option(ENetSocket sock, ENetSocketOption option, int* value)
{
    int result = SOCKET_ERROR;
    int len = sizeof(int);
    switch (option)
    {
        case ENET_SOCKOPT_ERROR:
            *value = 0;
            result = 0;
            break;
        case ENET_SOCKOPT_TTL:
            *value = 64;
            result = 0;
            break;
        default:
            break;
    }
    return result == SOCKET_ERROR ? -1 : 0;
}

int enet_socket_connect(ENetSocket sock, const ENetAddress* address)
{
    struct sockaddr_in sin;
    int result;
    memset(&sin, 0, sizeof(sin));
    sin.sin_family = AF_INET;
    sin.sin_port = ENET_HOST_TO_NET_16(address->port);
    sin.sin_addr.s_addr = address->host;

    result = connect(sock, (struct sockaddr*)&sin, sizeof(sin));
    if (result == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK)
    {
        return -1;
    }
    return 0;
}

ENetSocket enet_socket_accept(ENetSocket sock, ENetAddress* address)
{
    SOCKET result;
    struct sockaddr_in sin;
    int sinLength = sizeof(sin);

    result = accept(sock,
                    address != NULL ? (struct sockaddr*)&sin : NULL,
                    address != NULL ? &sinLength : NULL);
    if (result == INVALID_SOCKET)
    {
        return ENET_SOCKET_NULL;
    }
    if (address != NULL)
    {
        address->host = (enet_uint32)sin.sin_addr.s_addr;
        address->port = ENET_NET_TO_HOST_16(sin.sin_port);
    }
    return result;
}

int enet_socket_shutdown(ENetSocket sock, ENetSocketShutdown how)
{
    return shutdown(sock, (int)how) == SOCKET_ERROR ? -1 : 0;
}

void enet_socket_destroy(ENetSocket sock)
{
    if (sock != INVALID_SOCKET)
    {
        closesocket(sock);
    }
}

int enet_socket_send(ENetSocket sock, const ENetAddress* address, const ENetBuffer* buffers, size_t bufferCount)
{
    struct sockaddr_in sin;
    DWORD sentLength = 0;

    if (address != NULL)
    {
        memset(&sin, 0, sizeof(sin));
        sin.sin_family = AF_INET;
        sin.sin_port = ENET_HOST_TO_NET_16(address->port);
        sin.sin_addr.s_addr = address->host;
    }

    if (WSASendTo(sock,
                  (LPWSABUF)buffers,
                  (DWORD)bufferCount,
                  &sentLength,
                  0,
                  address != NULL ? (struct sockaddr*)&sin : NULL,
                  address != NULL ? sizeof(sin) : 0,
                  NULL,
                  NULL) == SOCKET_ERROR)
    {
        if (WSAGetLastError() == WSAEWOULDBLOCK)
        {
            return 0;
        }
        return -1;
    }

    return (int)sentLength;
}

int enet_socket_receive(ENetSocket sock, ENetAddress* address, ENetBuffer* buffers, size_t bufferCount)
{
    INT sinLength = sizeof(struct sockaddr_in);
    DWORD flags = 0;
    DWORD recvLength = 0;
    struct sockaddr_in sin;

    if (WSARecvFrom(sock,
                    (LPWSABUF)buffers,
                    (DWORD)bufferCount,
                    &recvLength,
                    &flags,
                    address != NULL ? (struct sockaddr*)&sin : NULL,
                    address != NULL ? &sinLength : NULL,
                    NULL,
                    NULL) == SOCKET_ERROR)
    {
        switch (WSAGetLastError())
        {
            case WSAEWOULDBLOCK:
            case WSAECONNRESET:
                return 0;
            case WSAEINTR:
            case WSAEMSGSIZE:
                return -2;
            default:
                return -1;
        }
    }

    if (flags & MSG_PARTIAL)
    {
        return -2;
    }

    if (address != NULL)
    {
        address->host = (enet_uint32)sin.sin_addr.s_addr;
        address->port = ENET_NET_TO_HOST_16(sin.sin_port);
    }

    return (int)recvLength;
}

int enet_socketset_select(ENetSocket maxSocket, ENetSocketSet* readSet, ENetSocketSet* writeSet, enet_uint32 timeout)
{
    struct timeval timeVal;
    timeVal.tv_sec = timeout / 1000;
    timeVal.tv_usec = (timeout % 1000) * 1000;
    return select((int)(maxSocket + 1), readSet, writeSet, NULL, &timeVal);
}

int enet_socket_wait(ENetSocket sock, enet_uint32* condition, enet_uint32 timeout)
{
    fd_set readSet, writeSet;
    struct timeval timeVal;
    int selectCount;

    timeVal.tv_sec = timeout / 1000;
    timeVal.tv_usec = (timeout % 1000) * 1000;

    FD_ZERO(&readSet);
    FD_ZERO(&writeSet);

    if (*condition & ENET_SOCKET_WAIT_SEND)
    {
        FD_SET(sock, &writeSet);
    }
    if (*condition & ENET_SOCKET_WAIT_RECEIVE)
    {
        FD_SET(sock, &readSet);
    }

    selectCount = select((int)(sock + 1), &readSet, &writeSet, NULL, &timeVal);
    if (selectCount < 0)
    {
        return -1;
    }

    *condition = ENET_SOCKET_WAIT_NONE;
    if (selectCount == 0)
    {
        return 0;
    }

    if (FD_ISSET(sock, &writeSet))
    {
        *condition |= ENET_SOCKET_WAIT_SEND;
    }
    if (FD_ISSET(sock, &readSet))
    {
        *condition |= ENET_SOCKET_WAIT_RECEIVE;
    }
    return 0;
}

/* ENet callbacks wrapped with OXDK's default calling convention (replaces callbacks.c). */
static void* ENET_CALLBACK xbox_enet_malloc(size_t size) { return malloc(size); }
static void ENET_CALLBACK xbox_enet_free(void* ptr) { free(ptr); }
static void ENET_CALLBACK xbox_enet_abort(void) { abort(); }

static ENetCallbacks callbacks = { xbox_enet_malloc, xbox_enet_free, xbox_enet_abort };

int enet_initialize_with_callbacks(ENetVersion version, const ENetCallbacks* inits)
{
    if (version < ENET_VERSION_CREATE(1, 3, 0))
    {
        return -1;
    }
    if (inits->malloc != NULL || inits->free != NULL)
    {
        if (inits->malloc == NULL || inits->free == NULL)
        {
            return -1;
        }
        callbacks.malloc = inits->malloc;
        callbacks.free = inits->free;
    }
    if (inits->no_memory != NULL)
    {
        callbacks.no_memory = inits->no_memory;
    }
    return enet_initialize();
}

ENetVersion enet_linked_version(void)
{
    return ENET_VERSION;
}

void* enet_malloc(size_t size)
{
    void* memory = callbacks.malloc(size);
    if (memory == NULL)
    {
        callbacks.no_memory();
    }
    return memory;
}

void enet_free(void* memory)
{
    callbacks.free(memory);
}
