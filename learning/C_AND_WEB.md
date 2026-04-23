# The Bridge: How C Backend and Web Frontend Work Together

This document explains the complete architecture of the VoltStream system — how the C server and web browser communicate, share data, and form a complete full-stack application.

---

## 1. OVERVIEW: THE HYBRID ARCHITECTURE

Most web applications use a language like Python, Node.js, or PHP for the backend. VoltStream uses **C** — a systems programming language that compiles directly to machine code. This makes it extremely fast but also requires manual handling of networking, memory, and HTTP protocols.

```
┌─────────────────────────────────────────────────────────────────────┐
│                        USER'S BROWSER                                │
│   ┌─────────┐   ┌─────────┐   ┌─────────┐   ┌─────────┐           │
│   │  HTML   │   │   CSS   │   │    JS   │   │ 3D/WebGL│           │
│   │(structure)│ (styling) │ (logic)   │ (Three.js) │           │
│   └────┬────┘   └────┬────┘   └────┬────┘   └────┬────┘           │
│        └─────────────┴─────────────┴─────────────┘                │
│                              │                                       │
│                    ┌────────▼────────┐                              │
│                    │  fetch() API     │                              │
│                    │  /api/records    │                              │
│                    │  /api/add        │                              │
│                    │  /api/pay        │                              │
│                    └────────┬────────┘                              │
└─────────────────────────────┼─────────────────────────────────────┘
                              │ HTTP over TCP/IP
                              │ Port 8080
┌─────────────────────────────▼─────────────────────────────────────┐
│                     billingsystem.exe (C SERVER)                     │
│   ┌─────────────────────────────────────────────────────────────┐ │
│   │                    REQUEST PARSER                             │ │
│   │   "GET /api/records HTTP/1.1" → route to handle_api_records  │ │
│   │   "GET /api/add?name=... "   → route to handle_api_add       │ │
│   └─────────┬──────────────────────────────────┬────────────────┘ │
│             │                                  │                   │
│   ┌─────────▼──────────┐            ┌──────────▼────────────┐     │
│   │   FILE I/O         │            │   BILLING CALCULATOR   │     │
│   │   billing_pro.dat  │            │   Tiered pricing      │     │
│   │   (binary format)  │            │   Tax & service fees  │     │
│   └───────────────────┘            └───────────────────────┘     │
└─────────────────────────────────────────────────────────────────────┘
```

---

## 2. COMMUNICATION PROTOCOL: HOW DATA FLOWS

### The HTTP Request/Response Cycle

When you type `http://localhost:8080` in your browser, the following happens:

#### Step 1: Browser Sends a Request
The browser constructs an **HTTP request** — a text message that looks like this:

```
GET / HTTP/1.1
Host: localhost:8080
User-Agent: Mozilla/5.0...
Accept: text/html...
```

#### Step 2: C Server Receives the Request
The C program uses Winsock2 to listen on port 8080:
```c
recv(client_socket, buffer, 2048, 0);
```
This reads the entire HTTP request into a `buffer` string.

#### Step 3: C Parses the Request
```c
if (strncmp(buffer, "GET / ", 6) == 0) {
    handle_static_file(client_socket, "index.html", "text/html");
}
```
C checks what the browser wants by comparing strings.

#### Step 4: C Reads the File
```c
FILE *fp = fopen("index.html", "rb");
fseek(fp, 0, SEEK_END);
long fsize = ftell(fp);
fseek(fp, 0, SEEK_SET);
char *content = malloc(fsize + 1);
fread(content, 1, fsize, fp);
```

#### Step 5: C Sends a Response
```c
char header[512];
sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: %ld\r\n\r\n", fsize);
send(client_socket, header, strlen(header), 0);
send(client_socket, content, fsize, 0);
```
C sends an HTTP header (metadata) followed by the actual file content.

---

## 3. DETAILED REQUEST ROUTING TABLE

| Browser Action | JavaScript Call | C Route Handler | What Happens |
|----------------|-----------------|-----------------|--------------|
| Visit landing page | `http://localhost:8080` | `GET / ` or `GET /index.html` | `handle_static_file()` reads and sends `index.html` |
| Click "Dashboard" | Navigation | `GET /dashboard.html` | `handle_static_file()` sends `dashboard.html` |
| View reports | Navigation | `GET /reports.html` | `handle_static_file()` sends `reports.html` |
| View security | Navigation | `GET /security.html` | `handle_static_file()` sends `security.html` |
| Load page styles | `<link rel="stylesheet">` | `GET /style.css` | `handle_static_file()` sends `style.css` |
| Load scripts | `<script src="script.js">` | `GET /script.js` | `handle_static_file()` sends `script.js` |
| Dashboard loads | `fetch('/api/records')` | `GET /api/records` | `handle_api_records()` reads binary file, returns JSON |
| Click "Authorize" | `fetch('/api/pay?id=X')` | `GET /api/pay` | `markAsPaidInDB()` updates binary file |
| Submit new form | `fetch('/api/add?...')` | `GET /api/add` | `handle_api_add()` parses params, calculates, saves |

---

## 4. HOW THE DATABASE WORKS

### Binary File Storage (billing_pro.dat)

The C program stores all customer data in a **binary file** — not a text file or JSON. Each customer record is stored as raw bytes in a format exactly matching the `Customer` struct:

```c
typedef struct {
    int id;           // 4 bytes
    char name[50];    // 50 bytes
    char month[15];   // 15 bytes
    float units;      // 4 bytes
    float tax;        // 4 bytes
    float total_bill; // 4 bytes
    int is_paid;      // 4 bytes
} Customer;
// Total: ~81 bytes per customer
```

### Writing a Record
```c
FILE *fp = fopen(FILENAME, "ab");  // Append Binary mode
fwrite(&c, sizeof(Customer), 1, fp);  // Write raw bytes directly
fclose(fp);
```
The `fwrite()` function takes the exact bytes in memory from `c` and writes them to disk. No conversion, no encoding — pure binary.

### Reading All Records
```c
FILE *fp = fopen(FILENAME, "rb");  // Read Binary mode
while(fread(&c, sizeof(Customer), 1, fp)) {  // Read until EOF
    // Process each customer
}
fclose(fp);
```

### Why Binary Format?

| Aspect | Text/JSON Storage | Binary Storage (This Project) |
|--------|-------------------|-------------------------------|
| **Readability** | Human readable | Not human readable |
| **File Size** | Larger (text chars) | Smaller (raw bytes) |
| **Speed** | Must parse text | Direct memory copy |
| **Security** | Easy to read/edit | Harder to interpret |
| **Cross-platform** | Easy | Must consider endianness |

---

## 5. JSON GENERATION: C TO JAVASCRIPT DATA TRANSFER

JavaScript cannot read binary C structs directly. The C server must convert binary data to **JSON (JavaScript Object Notation)** — a text format that JavaScript can parse natively.

### Manual JSON Construction in C

C has no built-in JSON library, so we build JSON strings manually using `sprintf`:

```c
char entry[512];
sprintf(entry, "{\"id\":%d,\"name\":\"%s\",\"month\":\"%s\",\"units\":%.2f,\"tax\":%.2f,\"total_bill\":%.2f,\"is_paid\":%d}",
        c.id, c.name, c.month, c.units, c.tax, c.total_bill, c.is_paid);
```

### The JSON Structure
```json
[
  {
    "id": 1,
    "name": "Sufiyan",
    "month": "JAN",
    "units": 150.00,
    "tax": 13.75,
    "total_bill": 338.75,
    "is_paid": 0
  },
  {
    "id": 2,
    "name": "Ahmad",
    "month": "FEB",
    "units": 200.00,
    "tax": 20.00,
    "total_bill": 470.00,
    "is_paid": 1
  }
]
```

### JavaScript Parsing
```javascript
const response = await fetch('/api/records');
const data = await response.json();  // Converts JSON text to array
```

---

## 6. THE SPECIFIC FLOW FOR EACH MAJOR ACTION

### Flow 1: Loading the Dashboard

```
User types URL
       │
       ▼
Browser sends: GET / HTTP/1.1
       │
       ▼
C receives on port 8080
       │
       ▼
C parses: "GET / " matches root route
       │
       ▼
C reads index.html from disk
       │
       ▼
C sends HTTP response with HTML content
       │
       ▼
Browser renders index.html
       │
       ▼
Browser sees <script src="script.js"> and <link href="style.css">
       │
       ▼
Browser requests /script.js and /style.css
       │
       ▼
C serves both files
       │
       ▼
script.js runs on DOMContentLoaded:
  - init3D() starts Three.js animation
  - fetchRecords() calls /api/records
       │
       ▼
C's handle_api_records() reads billing_pro.dat
       │
       ▼
C builds JSON and sends back
       │
       ▼
JavaScript receives JSON, calls renderTable() and updateDashboard()
       │
       ▼
Dashboard displays all customer records
```

### Flow 2: Adding a New Customer

```
User clicks "+ New Record" button
       │
       ▼
showModal('addCustomerModal') removes .hidden class
       │
       ▼
Modal form appears with fields:
  - Node ID, Client Name, Billing Month, Energy Load
       │
       ▼
User fills form and clicks "Execute Generation"
       │
       ▼
Form submit event fires:
  - e.preventDefault() stops page reload
  - new FormData(e.target) collects all inputs
  - URLSearchParams converts to query string
       │
       ▼
fetch('/api/add?id=1&name=Sufiyan&month=JAN&units=150')
       │
       ▼
C receives: GET /api/add?id=1&name=Sufiyan...
       │
       ▼
handle_api_add() extracts parameters:
  - strstr(buffer, "id=") finds ID position
  - atoi(ptr + 3) converts to integer
  - Same for units, name, month
       │
       ▼
calculateTotal(150, &tax) runs:
  - Tier 1: 100 * 1.5 = 150
  - Tier 2: 50 * 2.5 = 125
  - Base = 275
  - Tax = 275 * 0.05 = 13.75
  - Total = 275 + 13.75 + 50 = 338.75
       │
       ▼
addCustomerToDB(c) writes to billing_pro.dat:
  - fopen(FILENAME, "ab") opens in append mode
  - fwrite(&c, sizeof(Customer), 1, fp) writes bytes
  - fclose(fp) closes file
       │
       ▼
C sends: {"status":"success"}
       │
       ▼
JavaScript receives success
       │
       ▼
hideModal() adds .hidden class
       │
       ▼
e.target.reset() clears form
       │
       ▼
fetchRecords() reloads all data
       │
       ▼
Table updates with new record visible
```

### Flow 3: Marking a Payment as Paid

```
User clicks "Authorize" button on unpaid record
       │
       ▼
JavaScript shows confirm() dialog
  - "AUTHORIZE PAYMENT FOR NODE #1?"
       │
       ▼
If user clicks OK:
  - fetch('/api/pay?id=1')
       │
       ▼
C receives: GET /api/pay?id=1
       │
       ▼
handle_api_pay() extracts id=1
       │
       ▼
markAsPaidInDB(1) updates binary:
  - fopen(FILENAME, "rb+") opens for read/write
  - fread() reads each customer one by one
  - Finds customer with id=1
  - Sets is_paid = 1
  - fseek() moves back one record
  - fwrite() overwrites with updated data
       │
       ▼
C sends: {"status":"success"}
       │
       ▼
fetchRecords() reloads table
       │
       ▼
Row updates: "PENDING_ACTION" → "VERIFIED_PAID"
  - Button replaced with shield icon
```

---

## 7. SECURITY ASPECTS OF BINARY STORAGE

### Why Binary Format Adds Security

1. **Obfuscation**: Binary files cannot be read with a text editor. Someone opening `billing_pro.dat` in Notepad would see garbled characters, not clear customer names and bills.

2. **No Direct Editing**: JSON files can be opened, modified, and saved. Binary records require the exact struct layout — modifying raw bytes could corrupt the file or crash the program.

3. **Fixed Structure**: The binary format is defined by the `Customer` struct. Each record is exactly `sizeof(Customer)` bytes, making it impossible to inject malicious data without knowing the exact structure.

4. **No SQL Injection**: Since we're not using a database query language, there's no SQL injection attack vector. Data is written as raw bytes, not parsed as commands.

5. **No JSON Vulnerabilities**: JSON parsing vulnerabilities (like prototype pollution) don't apply because C writes raw bytes, not JSON text, to the storage file.

### Comparison with Text-Based Storage

| Security Aspect | Text/JSON Storage | Binary Storage (This Project) |
|----------------|-------------------|-------------------------------|
| Readable without tools | Yes | No |
| Editable without tools | Yes | No |
| Inject malicious scripts | Possible | Not without struct knowledge |
| SQL/NoSQL injection risk | High (if using DB) | None (no query language) |
| Requires parsing | Yes (Vulnerable to parse exploits) | No (direct memory copy) |

---

## 8. THE WINDSOCK2 NETWORKING MODEL

C uses the Winsock2 API (Windows Sockets) for network communication. Here's how it works:

```
WSAStartup()        → Initialize Windows networking
       │
       ▼
socket()            → Create a "mailbox" (file descriptor)
       │
       ▼
bind()              → Attach mailbox to port 8080
       │
       ▼
listen()            → Put mailbox in "listening" mode
       │
       ▼
while(1)           → Infinite loop (server never stops)
       │
       ├─► accept()    → Wait for browser to connect
       │               Returns a NEW socket for this client
       │
       ├─► recv()      → Read browser's HTTP request
       │
       ├─► parse()     → Understand what browser wants
       │
       ├─► send()      → Send HTTP response back
       │
       └─► closesocket() → Clean up this client's connection
       │
       └─► (loop back to accept for next client)
```

### Key Winsock2 Functions

| Function | Purpose |
|----------|---------|
| `WSAStartup()` | Initialize the Winsock library |
| `socket()` | Create a new socket/endpoint |
| `bind()` | Associate socket with a port |
| `listen()` | Start accepting connections |
| `accept()` | Wait for and accept incoming connection |
| `recv()` | Receive data from connected client |
| `send()` | Send data to connected client |
| `closesocket()` | Close a socket |
| `WSACleanup()` | Clean up Winsock library |

---

## 9. MEMORY MANAGEMENT CONSIDERATIONS

The C code manually manages memory, which is both powerful and dangerous:

```c
// Allocation
char *body = malloc(65536);  // Reserve 64KB of heap memory

// Usage
strcpy(body, "[");
strcat(body, entry);

// Deallocation
free(body);  // Return memory to system
```

If you forget to `free()`, you get a **memory leak** — the program gradually uses more and more RAM until the system runs out.

### Memory Allocation Points in the Code:

1. **`handle_api_records()`**: Allocates 64KB for JSON string
2. **`handle_static_file()`**: Allocates memory for file content
3. Both functions `free()` their allocations before returning

---

## 10. ERROR HANDLING

The C server handles various error conditions:

| Error | Cause | Response |
|-------|-------|----------|
| File not found | Requested HTML/JS/CSS doesn't exist | 404 Not Found |
| WSAStartup failed | Windows networking initialization failed | Exit with error code 1 |
| Socket creation failed | Could not create network socket | Exit with error code 1 |
| Bind failed | Port 8080 already in use | Exit with helpful message |
| malloc failed | Could not allocate memory | Skip operation, continue |

On the JavaScript side:
```javascript
try {
    const response = await fetch('/api/records');
    if (!response.ok) throw new Error("Backend not responding");
    const data = await response.json();
} catch (error) {
    console.error("Fetch Error:", error);
    // Show error message in table
}
```

---

## 11. SUMMARY: THE COMPLETE DATA FLOW

```
┌──────────────────────────────────────────────────────────────────────┐
│                           BROWSER (CLIENT)                           │
│                                                                       │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────┐               │
│  │  index.html │    │  style.css  │    │  script.js  │               │
│  └──────┬──────┘    └──────┬──────┘    └──────┬──────┘               │
│         │                   │                   │                      │
│         └───────────────────┴───────────────────┘                     │
│                             │                                        │
│                    ┌────────▼────────┐                               │
│                    │   fetch() API   │                               │
│                    │  HTTP Requests  │                               │
│                    └────────┬────────┘                               │
└─────────────────────────────┼──────────────────────────────────────┘
                              │ :8080
┌─────────────────────────────▼──────────────────────────────────────┐
│                      billingsystem.exe                                │
│                                                                       │
│  ┌────────────────────────────────────────────────────────────────┐  │
│  │                      REQUEST ROUTER                            │  │
│  │   Routes: /, /dashboard.html, /api/records, /api/add, etc.     │  │
│  └──────────┬─────────────────────────────────────┬───────────────┘  │
│             │                                     │                   │
│  ┌──────────▼──────────┐           ┌─────────────▼───────────────┐  │
│  │   FILE HANDLER      │           │    API HANDLERS             │  │
│  │   handle_static_    │           │    handle_api_records()      │  │
│  │   file()           │           │    handle_api_add()          │  │
│  │                     │           │    handle_api_pay()          │  │
│  └──────────┬──────────┘           └─────────────┬───────────────┘  │
│             │                                 │                     │
│             ▼                                 ▼                     │
│  ┌─────────────────────┐       ┌─────────────────────────────┐    │
│  │   FILE SYSTEM       │       │    BILLING CALCULATOR        │    │
│  │   index.html        │       │    calculateTotal()          │    │
│  │   dashboard.html    │       │    Tiered pricing:           │    │
│  │   reports.html      │       │    0-100 units: $1.50        │    │
│  │   security.html     │       │    101-200: $2.50            │    │
│  │   style.css         │       │    201+: $3.50               │    │
│  │   script.js         │       │    + 5% tax + $50 service    │    │
│  └─────────────────────┘       └─────────────────────────────┘    │
│                                      │                              │
└──────────────────────────────────────┼──────────────────────────────┘
                                       │
                                       ▼
                            ┌─────────────────────┐
                            │  billing_pro.dat    │
                            │  (Binary Database)  │
                            │                     │
                            │  [Customer 1]       │
                            │  [Customer 2]       │
                            │  [Customer 3]       │
                            │  ...                │
                            └─────────────────────┘
```

This architecture demonstrates a true full-stack application where:
- **C** handles the server, database, and business logic
- **HTML/CSS** handles the structure and styling
- **JavaScript** handles the frontend interactivity and 3D graphics
- **Three.js** provides the WebGL 3D visualization layer