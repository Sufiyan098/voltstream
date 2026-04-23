# Deep Dive: billingsystem.c (The C Backend Engine)

This file is the **core of the entire application**. It acts as:
- A **Web Server** (listens for browser requests on port 8080)
- A **Database Manager** (reads/writes binary data to `billing_pro.dat`)
- A **Calculator** (computes electricity bills with tiered pricing)

---

## PART 1: INCLUDES AND LIBRARIES (Lines 1-7)

```c
#include <stdio.h>
```
**Standard Input/Output** - Allows printing to console (`printf`) and file operations (`fopen`, `fread`, `fwrite`).

```c
#include <stdlib.h>
```
**Standard Library** - Memory allocation (`malloc`), number conversion (`atoi`, `atof`), and general utilities.

```c
#include <string.h>
```
**String Handling** - String comparison (`strncmp`), copying (`strcpy`), and searching (`strstr`).

```c
#include <winsock2.h>
```
**Windows Sockets API** - The core networking library. This is what allows C to act as a web server and communicate over TCP/IP networks.

```c
#include <ws2tcpip.h>
```
**TCP/IP Helper Functions** - Additional networking utilities like `inet_pton` for IP address handling.

```c
#pragma comment(lib, "ws2_32.lib")
```
**Linker Directive** - This tells the compiler to link against `ws2_32.lib` (the Windows Sockets library). Without this pragma, the program would have linking errors when calling socket functions.

---

## PART 2: CONSTANTS AND CONFIGURATION (Lines 9-12)

```c
#define PORT 8080
```
**The Server Port** - This defines the "door number" the server will listen on. When you type `http://localhost:8080`, your browser knocks on port 8080.

```c
#define FILENAME "billing_pro.dat"
```
**The Database File** - This is the binary file where all customer records are permanently stored.

```c
#define TAX_RATE 0.05
```
**Tax Rate (5%)** - Applied to the base electricity cost. 0.05 = 5%.

```c
#define SERVICE_CHARGE 50.0
```
**Flat Service Fee** - $50 added to every bill regardless of usage.

---

## PART 3: THE CUSTOMER STRUCTURE (Lines 14-22)

```c
typedef struct {
```
**Struct Definition** - A struct groups multiple variables together into one logical unit. Think of it as a "form" or "record".

```c
    int id;
```
**Unique Identifier** - Auto-incrementing ID number for each customer (0 = unpaid, 1 = paid status).

```c
    char name[50];
```
**Customer Name** - Array of 50 characters. Stores the customer's full name.

```c
    char month[15];
```
**Billing Month** - Stores which month the bill is for (e.g., "JAN", "FEB").

```c
    float units;
```
**Energy Consumption** - Decimal number for kWh (e.g., 150.5 units).

```c
    float tax;
```
**Calculated Tax** - 5% of the base cost.

```c
    float total_bill;
```
**Final Total** - The complete amount to pay.

```c
    int is_paid;
```
**Payment Status** - 0 = Pending/Unpaid, 1 = Paid/Verified.

```c
} Customer;
```
**Type Name** - After the closing brace, `Customer` becomes a usable type like `int` or `float`.

---

## PART 4: BILLING CALCULATION LOGIC (Lines 25-29)

```c
float calculateTotal(float units, float *tax_out) {
```
**Function Declaration** - Takes units consumed and a pointer to store the calculated tax. Returns the grand total.

```c
    float base = (units <= 100) ? units * 1.5 : (units <= 200) ? 150 + (units-100) * 2.5 : 400 + (units-200) * 3.5;
```
**Tiered Pricing Algorithm** - Uses nested ternary operators `? :` for inline if/else logic:

- **Tier 1 (0-100 units):** `$1.50` per unit → `units * 1.5`
- **Tier 2 (101-200 units):** First 100 = $150, rest at `$2.50` → `150 + (units-100) * 2.5`
- **Tier 3 (201+ units):** First 200 = $400, rest at `$3.50` → `400 + (units-200) * 3.5`

```c
    *tax_out = base * TAX_RATE;
```
**Calculate Tax** - Dereferences the pointer to store tax (5% of base).

```c
    return base + *tax_out + SERVICE_CHARGE;
```
**Grand Total** - Base + Tax + $50 Service Charge.

---

## PART 5: DATABASE OPERATIONS (Lines 31-52)

### Adding a Customer (Lines 31-37)

```c
void addCustomerToDB(Customer c) {
```
**Function Declaration** - Takes a Customer struct and appends it to the file.

```c
    FILE *fp = fopen(FILENAME, "ab");
```
**Open File in Append Binary Mode** - `"ab"` means:
- `a` = Append (add to end, don't erase existing)
- `b` = Binary (raw bytes, no text encoding)

```c
    if(fp) {
```
**Null Check** - Ensures file opened successfully before trying to write.

```c
        fwrite(&c, sizeof(Customer), 1, fp);
```
**Write Customer to File** - `fwrite` writes:
- `&c` = Address of the Customer struct
- `sizeof(Customer)` = How many bytes to write
- `1` = How many Customer structs to write
- `fp` = File pointer

```c
        fclose(fp);
```
**Close File** - Always close files after writing to flush buffers.

```c
    }
}
```

### Marking as Paid (Lines 39-52)

```c
void markAsPaidInDB(int id) {
```
**Function Declaration** - Finds a customer by ID and updates their `is_paid` status to 1.

```c
    FILE *fp = fopen(FILENAME, "rb+");
```
**Open File in Read/Write Binary** - `"rb+"` means read + write without erasing.

```c
    if(!fp) return;
```
**Guard Clause** - Exit if file doesn't exist.

```c
    Customer c;
```
**Local Variable** - Temporary storage for reading records.

```c
    while(fread(&c, sizeof(Customer), 1, fp)) {
```
**Read Loop** - Reads one Customer at a time until EOF (end of file).

```c
        if(c.id == id) {
```
**ID Match** - Found the customer we're looking for.

```c
            c.is_paid = 1;
```
**Update Status** - Set paid flag to 1 (true).

```c
            fseek(fp, -(long)sizeof(Customer), SEEK_CUR);
```
**Move File Pointer Back** - After reading, we need to go back one record to overwrite. `SEEK_CUR` means "from current position" and the negative value moves back.

```c
            fwrite(&c, sizeof(Customer), 1, fp);
```
**Overwrite Record** - Write the updated customer back to file.

```c
            break;
```
**Exit Loop** - Stop searching once found and updated.

```c
        }
    }
```
```c
    fclose(fp);
```
**Close File** - Clean up.

---

## PART 6: WEB SERVER HELPER FUNCTIONS (Lines 55-114)

### Sending HTTP Responses (Lines 55-60)

```c
void send_response(SOCKET client_socket, const char *header, const char *body, int body_len) {
```
**Function Declaration** - Sends data back to the browser. Takes the socket connection, HTTP header, body content, and body length.

```c
    send(client_socket, header, strlen(header), 0);
```
**Send Header** - Uses Windows `send()` to transmit the HTTP header string.

```c
    if (body && body_len > 0) {
        send(client_socket, body, body_len, 0);
    }
```
**Send Body** - If body exists and has content, send it too.

```c
}
```

### Handling API Records Request (Lines 62-89)

```c
void handle_api_records(SOCKET client_socket) {
```
**Function Declaration** - Reads all customers from the binary file and returns them as JSON.

```c
    FILE *fp = fopen(FILENAME, "rb");
```
**Open File for Reading** - Read-only mode.

```c
    char *body = malloc(65536);
```
**Allocate Memory** - Reserve 64KB for the JSON string.

```c
    if (!body) return;
```
**Memory Check** - Exit if allocation failed.

```c
    strcpy(body, "[");
```
**Start JSON Array** - JSON arrays start with `[`.

```c
    Customer c;
    int first = 1;
```
**Loop Variables** - `c` stores each record, `first` tracks if this is the first entry (for comma handling).

```c
    if(fp) {
        while(fread(&c, sizeof(Customer), 1, fp)) {
```
**Read All Records** - Loop through entire file, reading one Customer at a time.

```c
            if(!first) strcat(body, ",");
```
**Add Comma** - If not the first record, add a comma separator.

```c
            char entry[512];
```
**Entry Buffer** - Temporary string for each JSON object.

```c
            sprintf(entry, "{\"id\":%d,\"name\":\"%s\",\"month\":\"%s\",\"units\":%.2f,\"tax\":%.2f,\"total_bill\":%.2f,\"is_paid\":%d}",
```
**Format JSON Object** - Creates a string like: `{"id":1,"name":"Sufiyan","month":"JAN",...}`

```c
            strcat(body, entry);
```
**Append to Body** - Add this JSON object to the response body.

```c
            first = 0;
```
**Mark First Done** - All subsequent entries need commas.

```c
        }
        fclose(fp);
    }
```
```c
    strcat(body, "]");
```
**Close JSON Array** - JSON arrays end with `]`.

```c
    char header[512];
    int len = strlen(body);
```
**Prepare Response Header** - Calculate content length.

```c
    sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %d\r\nAccess-Control-Allow-Origin: *\r\n\r\n", len);
```
**HTTP Response Header** - Contains status line, content type (JSON), size, and CORS header.

```c
    send_response(client_socket, header, body, len);
    free(body);
```
**Send and Cleanup** - Send response then free the allocated memory.

```c
}
```

### Serving Static Files (Lines 91-114)

```c
void handle_static_file(SOCKET client_socket, const char *file_path, const char *content_type) {
```
**Function Declaration** - Reads a file from disk and serves it to the browser.

```c
    FILE *fp = fopen(file_path, "rb");
```
**Open File** - Read in binary mode.

```c
    if(!fp) {
        printf("[404] File Not Found: %s\n", file_path);
```
**Error Handling** - Log missing files to console.

```c
        const char *not_found = "HTTP/1.1 404 Not Found\r\nContent-Length: 9\r\n\r\nNot Found";
        send(client_socket, not_found, strlen(not_found), 0);
```
**Send 404 Response** - Tell the browser the file doesn't exist.

```c
        return;
    }
```

```c
    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
```
**Get File Size** - Move to end to find length, then return to start.

```c
    char *content = malloc(fsize + 1);
    fread(content, 1, fsize, fp);
    fclose(fp);
```
**Load File Content** - Allocate memory, read entire file, close file.

```c
    printf("[200] Serving: %s (%ld bytes)\n", file_path, fsize);
```
**Log Request** - Show what's being served in the console.

```c
    char header[512];
    sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %ld\r\n\r\n", content_type, fsize);
```
**Build HTTP Header** - Include the correct content type (HTML, CSS, JS, etc.).

```c
    send_response(client_socket, header, content, fsize);
    free(content);
```
**Send and Cleanup** - Transmit file content then free memory.

```c
}
```

---

## PART 7: REQUEST ROUTING (Lines 116-194)

```c
void handle_request(SOCKET client_socket) {
```
**Main Request Handler** - This is where the C server decides what to do based on what the browser asked for.

```c
    char buffer[2048] = {0};
    recv(client_socket, buffer, 2048, 0);
```
**Receive Request** - Listen for data from browser and store in buffer. `{0}` initializes all bytes to 0.

```c
    if (strncmp(buffer, "GET /api/records", 16) == 0) {
        handle_api_records(client_socket);
    }
```
**Route: GET RECORDS** - Browser asks for all customer data.

```c
    else if (strncmp(buffer, "GET /api/pay", 12) == 0) {
        char *id_ptr = strstr(buffer, "id=");
        if(id_ptr) {
            int id = atoi(id_ptr + 3);
            markAsPaidInDB(id);
        }
```
**Route: MARK AS PAID** - Browser asks to authorize/verify a payment.

```c
        const char *resp = "{\"status\":\"success\"}";
        char header[256];
        sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %zu\r\n\r\n", strlen(resp));
        send_response(client_socket, header, resp, strlen(resp));
    }
```
**Send Success Response** - Confirm the payment was recorded.

```c
    else if (strncmp(buffer, "GET /api/add", 12) == 0) {
        Customer c = {0};
```
**Route: ADD NEW RECORD** - Browser submits a new billing record.

```c
        char *ptr;
        if((ptr = strstr(buffer, "id="))) c.id = atoi(ptr + 3);
```
**Extract ID** - Search for `id=` then skip 3 characters to get past `id=`.

```c
        if((ptr = strstr(buffer, "units="))) c.units = atof(ptr + 6);
```
**Extract Units** - Get the energy consumption value.

```c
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
```
**Extract Name** - Parse the name from URL (handle `+` as space encoding).

```c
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
```
**Extract Month** - Parse billing month from URL.

```c
        c.total_bill = calculateTotal(c.units, &c.tax);
        c.is_paid = 0;
        addCustomerToDB(c);
```
**Calculate and Save** - Run billing math, set unpaid, write to database.

```c
        const char *resp = "{\"status\":\"success\"}";
        char header[256];
        sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %zu\r\n\r\n", strlen(resp));
        send_response(client_socket, header, resp, strlen(resp));
    }
```
**Send Confirmation** - Tell JavaScript the record was added.

```c
    else if (strncmp(buffer, "GET /dashboard.html", 19) == 0) {
        handle_static_file(client_socket, "dashboard.html", "text/html");
    }
```
**Route: DASHBOARD** - Serve the main dashboard page.

```c
    else if (strncmp(buffer, "GET /reports.html", 17) == 0) {
        handle_static_file(client_socket, "reports.html", "text/html");
    }
```
**Route: REPORTS** - Serve the reports page.

```c
    else if (strncmp(buffer, "GET /security.html", 18) == 0) {
        handle_static_file(client_socket, "security.html", "text/html");
    }
```
**Route: SECURITY** - Serve the security page.

```c
    else if (strncmp(buffer, "GET /style.css", 14) == 0) {
        handle_static_file(client_socket, "style.css", "text/css");
    }
    else if (strncmp(buffer, "GET /script.js", 14) == 0) {
        handle_static_file(client_socket, "script.js", "application/javascript");
    }
```
**Route: STATIC ASSETS** - Serve CSS and JavaScript files.

```c
    else if (strncmp(buffer, "GET / ", 6) == 0 || strncmp(buffer, "GET /index.html", 15) == 0) {
        handle_static_file(client_socket, "index.html", "text/html");
    }
```
**Route: LANDING PAGE** - Serve index.html for root URL.

```c
    else {
        const char *not_found = "HTTP/1.1 404 Not Found\r\n\r\n";
        send(client_socket, not_found, strlen(not_found), 0);
    }
}
```
**Route: 404** - Handle unknown requests.

---

## PART 8: SERVER INITIALIZATION AND MAIN LOOP (Lines 196-248)

```c
int main() {
```
**Entry Point** - The program starts executing here.

```c
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("WSAStartup failed.\n");
        return 1;
    }
```
**Initialize Winsock** - Wakes up Windows' networking system. Version 2.2 requested.

```c
    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
```
**Create Server Socket** - `AF_INET` = IPv4, `SOCK_STREAM` = TCP (reliable connection).

```c
    if (server_fd == INVALID_SOCKET) {
        printf("Socket creation failed: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }
```
**Error Check** - Verify socket was created successfully.

```c
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
```
**Configure Address** - Bind to any network interface on port 8080.

```c
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR) {
        printf("Bind failed on port %d. Error code: %d\n", PORT, WSAGetLastError());
        printf("Make sure no other instances of the server are running.\n");
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }
```
**Bind to Port** - Associate the socket with port 8080.

```c
    if (listen(server_fd, 3) == SOCKET_ERROR) {
        printf("Listen failed: %d\n", WSAGetLastError());
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }
```
**Start Listening** - Put server in listening mode with a backlog of 3 connections.

```c
    printf("====================================================\n");
    printf("     VOLTSTREAM BILLING SYSTEM - SERVER ACTIVE\n");
    printf("====================================================\n");
    printf("Server running at: http://localhost:%d\n", PORT);
    printf("Keep this window open and visit the URL in your browser.\n");
    printf("Press Ctrl+C to stop the server.\n");
```
**Server Startup Banner** - Display instructions to the user.

```c
    while (1) {
        SOCKET client_socket = accept(server_fd, NULL, NULL);
        if (client_socket != INVALID_SOCKET) {
            handle_request(client_socket);
            closesocket(client_socket);
        }
    }
```
**Main Server Loop** - Infinite loop that:
1. `accept()` - Waits for incoming browser connections
2. `handle_request()` - Processes the HTTP request
3. `closesocket()` - Cleans up the connection

```c
    closesocket(server_fd);
    WSACleanup();
    return 0;
}
```
**Cleanup** - Only reached if server loop is broken. Close socket and cleanup Winsock.