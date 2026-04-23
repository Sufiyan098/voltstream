#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define FILENAME "billing_pro.dat"
#define TAX_RATE 0.05
#define SERVICE_CHARGE 50.0

typedef struct {
    int id;
    char name[50];
    char month[15];
    float units;
    float tax;
    float total_bill;
    int is_paid; 
} Customer;

// --- CORE LOGIC ---
float calculateTotal(float units, float *tax_out) {
    float base = (units <= 100) ? units * 1.5 : (units <= 200) ? 150 + (units-100) * 2.5 : 400 + (units-200) * 3.5;
    *tax_out = base * TAX_RATE;
    return base + *tax_out + SERVICE_CHARGE;
}

void addCustomerToDB(Customer c) {
    FILE *fp = fopen(FILENAME, "ab");
    if(fp) {
        fwrite(&c, sizeof(Customer), 1, fp);
        fclose(fp);
    }
}

void markAsPaidInDB(int id) {
    FILE *fp = fopen(FILENAME, "rb+");
    if(!fp) return;
    Customer c;
    while(fread(&c, sizeof(Customer), 1, fp)) {
        if(c.id == id) {
            c.is_paid = 1;
            fseek(fp, -(long)sizeof(Customer), SEEK_CUR);
            fwrite(&c, sizeof(Customer), 1, fp);
            break;
        }
    }
    fclose(fp);
}

// --- WEB SERVER HELPERS ---
void send_response(SOCKET client_socket, const char *header, const char *body, int body_len) {
    send(client_socket, header, strlen(header), 0);
    if (body && body_len > 0) {
        send(client_socket, body, body_len, 0);
    }
}

void handle_api_records(SOCKET client_socket) {
    FILE *fp = fopen(FILENAME, "rb");
    char *body = malloc(65536);
    if (!body) return;
    strcpy(body, "[");
    
    Customer c;
    int first = 1;

    if(fp) {
        while(fread(&c, sizeof(Customer), 1, fp)) {
            if(!first) strcat(body, ",");
            char entry[512];
            sprintf(entry, "{\"id\":%d,\"name\":\"%s\",\"month\":\"%s\",\"units\":%.2f,\"tax\":%.2f,\"total_bill\":%.2f,\"is_paid\":%d}",
                    c.id, c.name, c.month, c.units, c.tax, c.total_bill, c.is_paid);
            strcat(body, entry);
            first = 0;
        }
        fclose(fp);
    }
    strcat(body, "]");

    char header[512];
    int len = strlen(body);
    sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %d\r\nAccess-Control-Allow-Origin: *\r\n\r\n", len);
    send_response(client_socket, header, body, len);
    free(body);
}

void handle_static_file(SOCKET client_socket, const char *file_path, const char *content_type) {
    FILE *fp = fopen(file_path, "rb");
    if(!fp) {
        printf("[404] File Not Found: %s\n", file_path);
        const char *not_found = "HTTP/1.1 404 Not Found\r\nContent-Length: 9\r\n\r\nNot Found";
        send(client_socket, not_found, strlen(not_found), 0);
        return;
    }

    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *content = malloc(fsize + 1);
    fread(content, 1, fsize, fp);
    fclose(fp);
    
    printf("[200] Serving: %s (%ld bytes)\n", file_path, fsize);

    char header[512];
    sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %ld\r\n\r\n", content_type, fsize);
    send_response(client_socket, header, content, fsize);
    free(content);
}

void handle_request(SOCKET client_socket) {
    char buffer[2048] = {0};
    recv(client_socket, buffer, 2048, 0);

    if (strncmp(buffer, "GET /api/records", 16) == 0) {
        handle_api_records(client_socket);
    } 
    else if (strncmp(buffer, "GET /api/pay", 12) == 0) {
        char *id_ptr = strstr(buffer, "id=");
        if(id_ptr) {
            int id = atoi(id_ptr + 3);
            markAsPaidInDB(id);
        }
        const char *resp = "{\"status\":\"success\"}";
        char header[256];
        sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %zu\r\n\r\n", strlen(resp));
        send_response(client_socket, header, resp, strlen(resp));
    }
    else if (strncmp(buffer, "GET /api/add", 12) == 0) {
        Customer c = {0};
        char *ptr;
        if((ptr = strstr(buffer, "id="))) c.id = atoi(ptr + 3);
        if((ptr = strstr(buffer, "units="))) c.units = atof(ptr + 6);
        
        char *name_ptr = strstr(buffer, "name=");
        if(name_ptr) {
            name_ptr += 5;
            int i = 0;
            while(name_ptr[i] != '&' && name_ptr[i] != ' ' && i < 49) {
                if(name_ptr[i] == '+') c.name[i] = ' ';
                else c.name[i] = name_ptr[i];
                i++;
            }
            c.name[i] = '\0';
        }

        char *month_ptr = strstr(buffer, "month=");
        if(month_ptr) {
            month_ptr += 6;
            int i = 0;
            while(month_ptr[i] != '&' && month_ptr[i] != ' ' && i < 14) {
                c.month[i] = month_ptr[i];
                i++;
            }
            c.month[i] = '\0';
        }

        c.total_bill = calculateTotal(c.units, &c.tax);
        c.is_paid = 0;
        addCustomerToDB(c);
        
        const char *resp = "{\"status\":\"success\"}";
        char header[256];
        sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %zu\r\n\r\n", strlen(resp));
        send_response(client_socket, header, resp, strlen(resp));
    }
    else if (strncmp(buffer, "GET /dashboard.html", 19) == 0) {
        handle_static_file(client_socket, "dashboard.html", "text/html");
    }
    else if (strncmp(buffer, "GET /reports.html", 17) == 0) {
        handle_static_file(client_socket, "reports.html", "text/html");
    }
    else if (strncmp(buffer, "GET /security.html", 18) == 0) {
        handle_static_file(client_socket, "security.html", "text/html");
    }
    else if (strncmp(buffer, "GET /style.css", 14) == 0) {
        handle_static_file(client_socket, "style.css", "text/css");
    }
    else if (strncmp(buffer, "GET /script.js", 14) == 0) {
        handle_static_file(client_socket, "script.js", "application/javascript");
    }
    else if (strncmp(buffer, "GET / ", 6) == 0 || strncmp(buffer, "GET /index.html", 15) == 0) {
        handle_static_file(client_socket, "index.html", "text/html");
    } 
    else {
        const char *not_found = "HTTP/1.1 404 Not Found\r\n\r\n";
        send(client_socket, not_found, strlen(not_found), 0);
    }
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("WSAStartup failed.\n");
        return 1;
    }

    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) {
        printf("Socket creation failed: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR) {
        printf("Bind failed on port %d. Error code: %d\n", PORT, WSAGetLastError());
        printf("Make sure no other instances of the server are running.\n");
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    if (listen(server_fd, 3) == SOCKET_ERROR) {
        printf("Listen failed: %d\n", WSAGetLastError());
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    printf("====================================================\n");
    printf("     VOLTSTREAM BILLING SYSTEM - SERVER ACTIVE\n");
    printf("====================================================\n");
    printf("Server running at: http://localhost:%d\n", PORT);
    printf("Keep this window open and visit the URL in your browser.\n");
    printf("Press Ctrl+C to stop the server.\n");

    while (1) {
        SOCKET client_socket = accept(server_fd, NULL, NULL);
        if (client_socket != INVALID_SOCKET) {
            handle_request(client_socket);
            closesocket(client_socket);
        }
    }

    closesocket(server_fd);
    WSACleanup();
    return 0;
}

