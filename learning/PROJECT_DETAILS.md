# VoltStream Enterprise Billing System - Complete Technical Documentation

> A full-stack energy billing application built with **Pure C** as the backend engine and **modern web technologies** as the frontend interface.

---

## 1. PROJECT OVERVIEW

### What is VoltStream?

VoltStream is a hybrid full-stack application that demonstrates how systems programming (C) can power modern web applications. The C backend handles networking, file I/O, and billing calculations at machine-level speed, while the web frontend provides a polished 3D user interface.

### Core Features

- **Tiered Electricity Billing**: Automated calculation based on consumption tiers
- **Real-time Dashboard**: Live updates of revenue and customer data
- **Binary Database Storage**: Secure raw binary data format
- **3D Web Visualization**: Animated energy grid using Three.js/WebGL
- **Payment Authorization**: Mark bills as paid with single click
- **Security Protocol Display**: Visual security status page

### Technology Stack

| Layer | Technology | Purpose |
|-------|------------|---------|
| **Backend** | C (Winsock2) | Web server, calculations, file storage |
| **Database** | Binary file (`billing_pro.dat`) | Raw struct storage |
| **Structure** | HTML5 | Page structure |
| **Styling** | CSS3 + Tailwind CSS | Glassmorphism design |
| **Frontend Logic** | JavaScript (Vanilla) | Fetch API, DOM manipulation |
| **3D Graphics** | Three.js | Animated wireframe background |

---
 Winsock is the Windows API for socket programming in C, enabling you to build client-server applications using TCP/IP. If you’re coding in C on Windows, Winsock is the foundation for any networking functionality.
 
## 2. SYSTEM ARCHITECTURE

### The Hybrid Model

```
┌─────────────────────────────────────────────────────────────────┐
│                    USER'S BROWSER                                │
│                                                                 │
│   Port 8080 ◄──────── TCP/IP Connection ────────► Port 8080    │
│                                                                 │
│   ┌──────────────────────────────────────────────────────────┐ │
│   │  FRONTEND LAYER (Browser)                               │ │
│   │                                                          │ │
│   │   HTML/CSS/JavaScript      Three.js 3D Engine            │ │
│   │         │                        │                       │ │
│   │         └──────────┬─────────────┘                       │ │
│   │                    │                                     │ │
│   │              fetch() API                                 │ │
│   │         /api/records, /api/add, /api/pay                │ │
│   └────────────┬────────────────────────────────────────────┘ │
└────────────────┼───────────────────────────────────────────────┘
                 │
┌────────────────┼───────────────────────────────────────────────┐
│                ▼          BACKEND LAYER (C Program)           │
│   ┌────────────────────────────────────────────────────────┐  │
│   │                                                         │  │
│   │   Winsock2 Server (Port 8080)                          │  │
│   │         │                                              │  │
│   │         ├─► HTTP Request Parser                        │  │
│   │         │   strncmp() routing to handlers              │  │
│   │         │                                              │  │
│   │         ├─► Static File Handler                         │  │
│   │         │   fopen/fread/send for .html, .css, .js       │  │
│   │         │                                              │  │
│   │         ├─► API Handlers                                │  │
│   │         │   handle_api_records() → JSON response       │  │
│   │         │   handle_api_add() → Parse & save            │  │
│   │         │   handle_api_pay() → Update payment status   │  │
│   │         │                                              │  │
│   │         └─► Billing Calculator                          │  │
│   │             calculateTotal() with tiered pricing        │  │
│   │                                                         │  │
│   └────────────────────────────────────────────────────────┘  │
│                         │                                      │
│                         ▼                                      │
│              ┌─────────────────────┐                           │
│              │  billing_pro.dat    │                           │
│              │  (Binary Database)   │                           │
│              └─────────────────────┘                           │
└─────────────────────────────────────────────────────────────────┘
```

---

## 3. FILE STRUCTURE

```
feron/
├── billingsystem.c      # C source code (web server + billing logic)
├── billingsystem.exe    # Compiled executable (run this to start server)
├── billing_pro.dat      # Binary database file (created on first record)
├── index.html           # Landing page
├── dashboard.html       # Main billing dashboard
├── reports.html         # Analytics and reports page
├── security.html        # Security status page
├── script.js            # JavaScript (fetch API, Three.js, UI logic)
├── style.css            # Custom CSS (glassmorphism, scrollbar, etc.)
└── learning/            # Documentation files
    ├── PROJECT_DETAILS.md    # This file
    ├── EXPLAIN_C.md          # Detailed C code explanation
    ├── EXPLAIN_JS.md         # Detailed JavaScript explanation
    ├── C_AND_WEB.md          # Integration architecture explanation
    ├── EXPLAIN_HTML.md       # HTML structure explanation
    └── EXPLAIN_CSS.md        # CSS styling explanation
```

---

## 4. HOW TO RUN THE APPLICATION

### Step 1: Start the Server

1. Double-click `billingsystem.exe` OR open a command prompt and run:
   ```
   billingsystem.exe
   ```

2. You should see:
   ```
   ====================================================
        VOLTSTREAM BILLING SYSTEM - SERVER ACTIVE
   ====================================================
   Server running at: http://localhost:8080
   Keep this window open and visit the URL in your browser.
   Press Ctrl+C to stop the server.
   ```

### Step 2: Open in Browser

1. Open Chrome, Firefox, or Edge
2. Navigate to: `http://localhost:8080`
3. The landing page will appear with the 3D animated background

### Step 3: Use the Dashboard

- Click **"Get Started"** to enter the dashboard
- Click **"+ New Record"** to add customers
- Click **"Authorize"** to mark bills as paid
- Visit **"Reports"** for analytics (functional in this version)
- Visit **"Security"** to see security protocol status

---

## 5. THE BINARY DATABASE FILE

### What is `billing_pro.dat`?

This is a **binary file** that stores customer records as raw bytes. Unlike JSON or CSV, it cannot be opened and edited in a text editor.

### The Customer Struct (How Data is Organized in Memory)

```c
typedef struct {
    int id;           // 4 bytes  - Unique identifier
    char name[50];    // 50 bytes - Customer name (50 chars max)
    char month[15];   // 15 bytes - Billing month (e.g., "JAN", "FEB")
    float units;      // 4 bytes  - Energy consumed in kWh
    float tax;        // 4 bytes  - Calculated tax amount
    float total_bill; // 4 bytes  - Grand total (base + tax + service)
    int is_paid;      // 4 bytes  - Payment status (0=unpaid, 1=paid)
} Customer;
// Total: 81 bytes per customer record
```

### File Layout

```
┌────────────┬────────────┬────────────┬────────────┐
│ RECORD 1   │ RECORD 2   │ RECORD 3   │ RECORD N   │
│ (81 bytes) │ (81 bytes) │ (81 bytes) │ (81 bytes) │
└────────────┴────────────┴────────────┴────────────┘
         EOF
```

### Reading from Binary File

```c
FILE *fp = fopen("billing_pro.dat", "rb");  // "rb" = read binary
Customer c;
while(fread(&c, sizeof(Customer), 1, fp)) {  // Read until EOF
    printf("Name: %s, Bill: %.2f\n", c.name, c.total_bill);
}
fclose(fp);
```

### Writing to Binary File

```c
FILE *fp = fopen("billing_pro.dat", "ab");  // "ab" = append binary
Customer newCustomer = {1, "Sufiyan", "JAN", 150.0, 13.75, 338.75, 0};
fwrite(&newCustomer, sizeof(Customer), 1, fp);  // Write raw bytes
fclose(fp);
```

---

## 6. BINARY STORAGE AND SECURITY

### Why Binary Format is More Secure

Binary storage provides several security advantages over text-based formats like JSON or CSV:

#### 6.1 Obfuscation (No Direct Readability)

When you open `billing_pro.dat` in a text editor like Notepad, you see:

```
☐☐☐ ☠ ☠ ☠ ☿ ♠ ☉ ☞ ☎ ☗ ✗ ☁ ☂ ☃ ☄ ★ ☆ ☇ ☈ ☉ ☊
```

This is not human-readable. To understand the data, you would need to:
1. Know the exact struct layout (`Customer`)
2. Know the field sizes and data types
3. Write a program to interpret the bytes

In contrast, a JSON file:
```json
{"id": 1, "name": "Sufiyan", "total_bill": 338.75}
```
Can be read and modified by anyone with a text editor.

#### 6.2 Structure Integrity Protection

The binary file is structured as fixed-size records. Each `Customer` is exactly **81 bytes**. This means:

- **No Injection Attacks**: You cannot inject SQL commands or script tags
- **No Malicious JSON**: JSON parsing vulnerabilities don't apply
- **No Field Manipulation**: Changing bytes could corrupt the entire file
- **No Command Injection**: Raw binary data is never interpreted as code

```c
// Writing raw bytes - the data is never "executed" or "parsed"
fwrite(&c, sizeof(Customer), 1, fp);  // Direct memory dump to disk
```

#### 6.3 No External Dependencies

Text formats like JSON require parsing libraries that could have vulnerabilities:

| Risk | Text/JSON | Binary Storage |
|------|-----------|----------------|
| Parser bugs | Yes (JSON parsing libraries) | None |
| Buffer overflow | Possible (string handling) | Prevented by fixed sizes |
| Injection attacks | Yes (special chars) | No (raw bytes) |
| Encoding issues | Yes (UTF-8, BOM, etc.) | No (raw bytes) |

#### 6.4 File Integrity Concerns

If a binary file is partially corrupted:
- Only that specific record is affected
- Other records remain intact
- The program can skip damaged records

For text files (JSON), a single misplaced comma can corrupt the entire file.

### Comparison Table

| Security Feature | JSON/Text Storage | Binary Storage (VoltStream) |
|-----------------|-------------------|----------------------------|
| Human readability | Yes (vulnerability) | No (protection) |
| Direct editing | Easy (risk) | Difficult (protection) |
| Code injection risk | High | None |
| SQL injection risk | High (if SQL DB) | None |
| Parser vulnerabilities | Yes | None |
| Structure manipulation | Easy | Requires struct knowledge |
| Partial corruption | Can affect all records | Only affected record |

### Hardening Recommendations

For production deployment, consider:

1. **File Encryption**: Encrypt `billing_pro.dat` using AES-256 before writing
2. **Access Permissions**: Set file to read-only after server starts
3. **Checksums**: Add a CRC/checksum field to detect tampering
4. **Memory Protection**: Use `memset()` to clear sensitive data after use
5. **Server Isolation**: Run behind a firewall, not directly exposed

---

## 7. BILLING CALCULATION LOGIC

### Tiered Pricing Model

The billing system uses three pricing tiers based on energy consumption:

| Tier | Units Consumed | Price per Unit |
|------|---------------|----------------|
| **Tier 1** | 0 - 100 kWh | $1.50 |
| **Tier 2** | 101 - 200 kWh | $2.50 |
| **Tier 3** | 201+ kWh | $3.50 |

### Additional Charges

- **Tax**: 5% of base electricity cost
- **Service Charge**: $50.00 flat fee per bill

### Calculation Formula

```
Base Cost = Tier calculation
Tax = Base Cost × 5%
Service Charge = $50.00
Total Bill = Base Cost + Tax + Service Charge
```

### Example Calculations

**Example 1: 75 units (Tier 1 only)**
```
Base = 75 × $1.50 = $112.50
Tax = $112.50 × 0.05 = $5.63
Service = $50.00
Total = $112.50 + $5.63 + $50.00 = $168.13
```

**Example 2: 150 units (Tier 1 + Tier 2)**
```
Tier 1: 100 × $1.50 = $150.00
Tier 2: 50 × $2.50 = $125.00
Base = $275.00
Tax = $275.00 × 0.05 = $13.75
Service = $50.00
Total = $275.00 + $13.75 + $50.00 = $338.75
```

**Example 3: 250 units (All three tiers)**
```
Tier 1: 100 × $1.50 = $150.00
Tier 2: 100 × $2.50 = $250.00
Tier 3: 50 × $3.50 = $175.00
Base = $575.00
Tax = $575.00 × 0.05 = $28.75
Service = $50.00
Total = $575.00 + $28.75 + $50.00 = $653.75
```

### The C Implementation

```c
float calculateTotal(float units, float *tax_out) {
    float base = (units <= 100) ? units * 1.5 : (units <= 200) ? 150 + (units-100) * 2.5 : 400 + (units-200) * 3.5;
    *tax_out = base * TAX_RATE;  // TAX_RATE = 0.05 (5%)
    return base + *tax_out + SERVICE_CHARGE;  // SERVICE_CHARGE = 50.0
}
```

---

## 8. API ENDPOINTS AND HTTP HANDLING

### How the C Server Parses Requests

The C server manually parses HTTP requests using string functions:

```c
// Check what the browser asked for
if (strncmp(buffer, "GET /api/records", 16) == 0) {
    handle_api_records(client_socket);
}
```

### Available Endpoints

| Endpoint | Method | Purpose | Returns |
|----------|--------|---------|---------|
| `/` | GET | Landing page | HTML file |
| `/index.html` | GET | Landing page | HTML file |
| `/dashboard.html` | GET | Dashboard page | HTML file |
| `/reports.html` | GET | Reports page | HTML file |
| `/security.html` | GET | Security page | HTML file |
| `/style.css` | GET | Stylesheet | CSS file |
| `/script.js` | GET | JavaScript | JS file |
| `/api/records` | GET | Get all customers | JSON array |
| `/api/add` | GET | Add new customer | JSON status |
| `/api/pay` | GET | Mark as paid | JSON status |

### Example HTTP Request/Response

**Request:**
```
GET /api/records HTTP/1.1
Host: localhost:8080
```

**Response:**
```
HTTP/1.1 200 OK
Content-Type: application/json
Content-Length: 245

[{"id":1,"name":"Sufiyan","month":"JAN","units":150.00,"tax":13.75,"total_bill":338.75,"is_paid":0}]
```

---

## 9. THE 3D BACKGROUND (Three.js)

The landing page and dashboard feature an animated 3D wireframe grid created with Three.js:

### How It Works

1. **Scene Creation**: A Three.js `Scene` acts as a container for all 3D objects
2. **Camera Setup**: A `PerspectiveCamera` with 75° FOV views the scene
3. **Geometry**: A `PlaneGeometry` creates a flat grid surface (100×100 units, 50×50 segments)
4. **Material**: `MeshBasicMaterial` with `wireframe: true` makes it look like a grid
5. **Animation Loop**: `requestAnimationFrame` calls a function 60 times per second to update the wave

### The Wave Animation

```javascript
// Each frame, update vertex Z positions using sine/cosine
positions[i + 2] = Math.sin(x * 0.2 + time) * Math.cos(y * 0.2 + time) * 0.8;
```

This creates a 2D wave interference pattern where:
- `x` and `y` are the vertex coordinates
- `time` advances each frame for animation
- The result is height (z) that varies across the grid

---

## 10. CONFIGURATION CONSTANTS

All configuration is defined at the top of `billingsystem.c`:

```c
#define PORT 8080           // Server port (http://localhost:8080)
#define FILENAME "billing_pro.dat"  // Database filename
#define TAX_RATE 0.05       // 5% tax rate
#define SERVICE_CHARGE 50.0 // $50 flat service fee
```

---

## 11. COMPILATION

To recompile the C source on Windows:

```bash
gcc billingsystem.c -o billingsystem.exe -lws2_32
```

Or using MinGW-w64:
```bash
mingw32-gcc billingsystem.c -o billingsystem.exe -lws2_32
```

**Required Libraries:**
- `winsock2.h` (Windows SDK)
- `ws2_32.lib` (linked via `#pragma comment(lib, "ws2_32.lib")`)

---

## 12. SECURITY CONSIDERATIONS FOR PRODUCTION

This is a demonstration/educational project. For production use:

### Network Security
- Run behind a reverse proxy (nginx, Apache)
- Enable HTTPS with SSL/TLS certificates
- Implement rate limiting to prevent DoS

### Data Security
- Encrypt the database file (AES-256)
- Hash passwords if implementing authentication
- Implement access control

### Input Validation
- The current URL parsing doesn't sanitize inputs
- Add length limits and character filtering
- Validate all numeric values

### File Permissions
- Restrict file access to the server process only
- Set file as read-only after initialization
- Use Windows ACLs for fine-grained control

---

## 13. EDUCATIONAL VALUE

This project demonstrates fundamental concepts:

| Concept | Where It's Used |
|---------|-----------------|
| **Memory layout** | `sizeof(Customer)` struct |
| **Binary I/O** | `fread()` and `fwrite()` |
| **Network sockets** | Winsock2 API |
| **HTTP protocol** | Manual header construction |
| **JSON generation** | String formatting with `sprintf` |
| **Ternary operators** | Tiered pricing logic |
| **Pointers** | `float *tax_out` parameter |
| **Callback patterns** | `requestAnimationFrame` |

---

## 14. DEPENDENCIES AND EXTERNAL RESOURCES

### CDNs Used (Loaded in Browser)

| Library | CDN URL | Purpose |
|---------|---------|---------|
| **Tailwind CSS** | `cdn.tailwindcss.com` | Utility CSS framework |
| **Font Awesome** | `cdnjs.cloudflare.com` | Icons (bolt, shield, etc.) |
| **Three.js** | `cdnjs.cloudflare.com` | 3D WebGL rendering |
| **Google Fonts** | `fonts.googleapis.com` | Inter & JetBrains Mono |

### No Server-Side Dependencies

The C backend has no external dependencies — all networking functionality comes from Windows' built-in Winsock2 library.

---

## 15. SUMMARY

VoltStream is a complete demonstration of:
- **C systems programming** for real-world applications
- **Hybrid architecture** combining low-level and web technologies
- **Binary data storage** for security-conscious applications
- **Modern UI** with glassmorphism and 3D graphics
- **Full-stack concepts** from sockets to browser

The binary storage approach showcases how raw byte storage provides inherent security benefits through obscurity and structure integrity, making it an interesting case study for understanding data serialization and security trade-offs in application design.