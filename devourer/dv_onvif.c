// LEVIATHAN OMEGA - devourer/dv_onvif.c 
#include "../include/leviathan.h" 
 
void dv_onvif(void) { 
    for (int i = 1; i < 255; i++) { 
        char ip[16]; snprintf(ip, 16, "192.168.1.%%d", i); 
        SOCKET s = socket(AF_INET, SOCK_STREAM, 0); 
        struct sockaddr_in a = {AF_INET, htons(8080)}; a.sin_addr.s_addr = inet_addr(ip); 
        if (connect(s, (struct sockaddr*)&a, sizeof(a)) == 0) { 
            const char *req = "POST /onvif/device_service HTTP/1.0\r\nContent-Type: application/soap+xml\r\nContent-Length: 100\r\n\r\n<s:Envelope><s:Body><GetDeviceInformation/></s:Body></s:Envelope>"; 
            send(s, req, (int)strlen(req), 0); 
        } 
        closesocket(s); 
    } 
} 
