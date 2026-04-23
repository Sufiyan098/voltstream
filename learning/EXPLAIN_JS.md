# Deep Dive: script.js (The JavaScript Frontend Engine)

This file is the **messenger and controller** that runs between the C backend and the HTML frontend. It handles:
- **3D Graphics** (using Three.js) - The animated wireframe background
- **Data Fetching** - Getting customer records from the C server
- **UI Interactions** - Modal dialogs, form submissions, table rendering
- **Environment Checks** - Warning users when opened incorrectly

---

## PART 1: 3D BACKGROUND INITIALIZATION (Lines 2-58)

### The init3D Function (Lines 2-58)

```javascript
const init3D = () => {
```
**Arrow Function Declaration** - Creates an anonymous function assigned to `init3D`. Used to initialize the Three.js 3D scene.

```javascript
    console.log("Initializing 3D Background...");
```
**Debug Logging** - Prints to browser console to confirm function is running.

```javascript
    try {
```
**Error Boundary** - Wraps entire function in try/catch to gracefully handle Three.js failures.

```javascript
        if (typeof THREE === 'undefined') {
            console.warn("Three.js CDN not reachable. Skipping 3D effects.");
            return;
        }
```
**CDN Check** - Verifies Three.js library loaded successfully from CDN before attempting to use it.

```javascript
        const scene = new THREE.Scene();
```
**Create Scene** - The "empty space" where all 3D objects exist. Think of it as the "stage".

```javascript
        const camera = new THREE.PerspectiveCamera(75, window.innerWidth / window.innerHeight, 0.1, 1000);
```
**Create Camera** - Determines how we see the scene:
- `75` = Field of view (degrees)
- `window.innerWidth / window.innerHeight` = Aspect ratio (widescreen vs square)
- `0.1` = Near clipping plane (nothing closer can be seen)
- `1000` = Far clipping plane (nothing beyond this distance)

```javascript
        const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
```
**Create WebGL Renderer** - The engine that draws 3D graphics using the GPU:
- `antialias: true` = Smooths jagged edges
- `alpha: true` = Allows transparent backgrounds

```javascript
        renderer.setSize(window.innerWidth, window.innerHeight);
```
**Set Canvas Size** - Makes the 3D canvas fill the entire browser window.

```javascript
        const container = document.getElementById('canvas-container');
        if (!container) return;
        container.appendChild(renderer.domElement);
```
**Attach to DOM** - Finds the `<div id="canvas-container">` element and inserts the WebGL canvas inside it.

```javascript
        const geometry = new THREE.PlaneGeometry(100, 100, 50, 50);
```
**Create Plane Geometry** - A flat rectangular surface:
- `100, 100` = Width and height of the plane
- `50, 50` = Number of segments (50x50 grid = 2500 vertices for animation)

```javascript
        const material = new THREE.MeshBasicMaterial({
            color: 0x1e40af,
            wireframe: true,
            transparent: true,
            opacity: 0.15
        });
```
**Create Wireframe Material** - Makes the plane look like a grid instead of a solid surface:
- `color: 0x1e40af` = Dark blue color
- `wireframe: true` = Render only the edges, not the filled faces
- `transparent: true` + `opacity: 0.15` = 85% transparent

```javascript
        const plane = new THREE.Mesh(geometry, material);
```
**Create Mesh** - Combines geometry (shape) + material (appearance) = renderable 3D object.

```javascript
        plane.rotation.x = -Math.PI / 2.5;
```
**Tilt the Plane** - Rotates the grid so it looks like a floor/wave surface (about 72 degrees).

```javascript
        scene.add(plane);
```
**Add to Scene** - Places the plane into the 3D world.

```javascript
        camera.position.z = 5;
        camera.position.y = 2;
```
**Position Camera** - Places the camera 5 units back and 2 units up, looking at the plane.

```javascript
        const animate = () => {
```
**Animation Loop Function** - A recursive function that runs every frame to update and render the scene.

```javascript
            requestAnimationFrame(animate);
```
**Request Next Frame** - Tells the browser to call `animate` again before the next screen repaint (typically 60fps).

```javascript
            const time = Date.now() * 0.001;
```
**Get Elapsed Time** - Converts milliseconds to seconds for smooth animations.

```javascript
            const positions = plane.geometry.attributes.position.array;
```
**Access Vertex Positions** - Gets the array of all 2500 vertex Y-coordinates.

```javascript
            for (let i = 0; i < positions.length; i += 3) {
```
**Loop Through Vertices** - Each vertex has x, y, z (3 values), so we step by 3.

```javascript
                const x = positions[i];
                const y = positions[i + 1];
```
**Get X and Y Coordinates** - Extract current vertex position.

```javascript
                positions[i + 2] = Math.sin(x * 0.2 + time) * Math.cos(y * 0.2 + time) * 0.8;
```
**Calculate Wave Height** - Sets the Z (height) coordinate using a sine/cosine wave formula:
- Creates a 2D wave pattern across the grid
- `Math.sin + Math.cos` creates interference patterns
- `0.8` limits the maximum height

```javascript
            plane.geometry.attributes.position.needsUpdate = true;
```
**Mark Vertex Data as Changed** - Tells Three.js to re-upload the position data to the GPU.

```javascript
            renderer.render(scene, camera);
```
**Render the Scene** - Draws one frame to the canvas.

```javascript
        };
```
**End Animation Function**

```javascript
        window.addEventListener('resize', () => {
            camera.aspect = window.innerWidth / window.innerHeight;
            camera.updateProjectionMatrix();
            renderer.setSize(window.innerWidth, window.innerHeight);
        });
```
**Responsive Resize Handler** - When browser window changes size:
- Updates camera aspect ratio
- Recalculates projection matrix
- Resizes renderer to match

```javascript
        animate();
```
**Start Animation** - Kicks off the animation loop.

```javascript
        console.log("3D Background Active.");
```
**Success Message** - Confirms 3D is running.

```javascript
    } catch (e) {
        console.error("3D Error:", e);
    }
};
```
**Error Handler** - Catches and logs any Three.js errors.

---

## PART 2: MODAL UI FUNCTIONS (Lines 61-69)

```javascript
function showModal(id) {
    const modal = document.getElementById(id);
    if(modal) modal.classList.remove('hidden');
}
```
**Show Modal Function** - Makes a hidden modal visible:
- `document.getElementById(id)` - Finds the element by its ID (e.g., `'addCustomerModal'`)
- `modal.classList.remove('hidden')` - Removes the `hidden` CSS class (which has `display: none`)
- The `if(modal)` check prevents errors if the ID doesn't exist

```javascript
function hideModal(id) {
    const modal = document.getElementById(id);
    if(modal) modal.classList.add('hidden');
}
```
**Hide Modal Function** - Hides a visible modal:
- `modal.classList.add('hidden')` - Adds the `hidden` class back to hide it

---

## PART 3: FETCHING RECORDS FROM C BACKEND (Lines 71-89)

```javascript
async function fetchRecords() {
```
**Async Function Declaration** - A function that can "wait" for network requests. The `async` keyword enables `await`.

```javascript
    console.log("Fetching records from C backend...");
```
**Debug Log** - Shows when data fetching begins.

```javascript
    const tbody = document.getElementById('billingTableBody');
```
**Get Table Body Reference** - Caches the `<tbody>` element to avoid repeated DOM lookups.

```javascript
    try {
```
**Error Boundary** - Catches network errors and handles them gracefully.

```javascript
        const response = await fetch('/api/records');
```
**Send HTTP Request** - Makes a GET request to the C server's `/api/records` endpoint:
- `await` pauses execution until the server responds
- Without `await`, JavaScript would continue and try to use data before it arrives

```javascript
        if (!response.ok) throw new Error("Backend not responding");
```
**Check Response Status** - If server returns an error (404, 500, etc.), throw an exception.

```javascript
        const data = await response.json();
```
**Parse JSON Response** - Converts the C server's JSON text into a JavaScript array of objects:
- Input: `[{"id":1,"name":"Sufiyan",...},...]`
- Output: `[{id: 1, name: "Sufiyan", ...}, ...]`

```javascript
        renderTable(data);
        updateDashboard(data);
```
**Process Data** - Two functions handle the received data.

```javascript
    } catch (error) {
        console.error("Fetch Error:", error);
        if (tbody) {
            tbody.innerHTML = `<tr><td colspan="7" class="px-6 py-12 text-center text-red-500 font-mono text-[10px]">
                SERVER_CONNECTION_ERROR - PLEASE ENSURE billingsystem.exe IS RUNNING AND VISIT http://localhost:8080
            </td></tr>`;
        }
        updateDashboard([]);
    }
}
```
**Error Handler** - If fetching fails:
- Logs the error to console
- Shows a helpful error message in the table
- Resets dashboard to empty state

---

## PART 4: DASHBOARD STATISTICS UPDATE (Lines 91-103)

```javascript
function updateDashboard(data) {
```
**Dashboard Update Function** - Calculates and displays summary statistics.

```javascript
    const totalRevenue = data.reduce((sum, c) => sum + (c.is_paid ? c.total_bill : 0), 0);
```
**Calculate Total Revenue** - Uses `.reduce()` to sum all paid bills:
- `c.is_paid ? c.total_bill : 0` - Only counts bills where `is_paid === 1`
- Initial sum is `0`

```javascript
    const activeCustomers = data.length;
```
**Count Active Customers** - Total number of records in the database.

```javascript
    const pendingPayments = data.filter(c => !c.is_paid).length;
```
**Count Pending Payments** - Uses `.filter()` to find all unpaid records, then `.length` counts them.

```javascript
    const revEl = document.getElementById('totalRevenue');
    const actEl = document.getElementById('activeCustomers');
    const penEl = document.getElementById('pendingPayments');
```
**Get DOM Elements** - Caches references to the three stat display elements.

```javascript
    if(revEl) revEl.innerText = `$${totalRevenue.toLocaleString(undefined, {minimumFractionDigits: 2})}`;
```
**Update Revenue Display** - Formats as currency with 2 decimal places.

```javascript
    if(actEl) actEl.innerText = activeCustomers;
    if(penEl) penEl.innerText = pendingPayments;
}
```
**Update Other Stats** - Simply displays the numbers.

---

## PART 5: TABLE RENDERING (Lines 105-135)

```javascript
function renderTable(data) {
```
**Table Render Function** - Builds the HTML for the billing records table.

```javascript
    const tbody = document.getElementById('billingTableBody');
    if(!tbody) return;
```
**Get and Validate Table Body** - Exit early if element doesn't exist.

```javascript
    tbody.innerHTML = '';
```
**Clear Existing Rows** - Empties the table before repopulating.

```javascript
    if (!data || data.length === 0) {
        tbody.innerHTML = '<tr><td colspan="7" class="px-6 py-12 text-center text-gray-600 font-mono text-[10px]">NO_DATA_STREAM_FOUND - ADD A RECORD TO START</td></tr>';
        return;
    }
```
**Empty State** - If no records exist, show a helpful message.

```javascript
    data.forEach(c => {
```
**Loop Through Records** - `forEach` runs once for each customer record.

```javascript
        const row = `
            <tr class="border-b border-white/5">
                <td class="px-6 py-4 font-mono text-blue-500">#${c.id}</td>
                <td class="px-6 py-4 font-bold text-white uppercase">${c.name}</td>
                <td class="px-6 py-4 text-gray-500">${c.month}</td>
                <td class="px-6 py-4">${c.units} <span class="text-[8px] text-gray-600">KWH</span></td>
                <td class="px-6 py-4 font-black text-blue-400">$${c.total_bill.toFixed(2)}</td>
                <td class="px-6 py-4">
                    <span class="${c.is_paid ? 'status-paid' : 'status-unpaid'}">
                        ${c.is_paid ? 'VERIFIED_PAID' : 'PENDING_ACTION'}
                    </span>
                </td>
                <td class="px-6 py-4">
                    ${!c.is_paid ? `<button onclick="markAsPaid(${c.id})" class="text-[10px] text-blue-500 hover:text-white border border-blue-500/30 px-2 py-1 transition-all uppercase font-black">Authorize</button>` : '<i class="fas fa-shield-alt text-green-500"></i>'}
                </td>
            </tr>
        `;
```
**Build Row HTML** - Template literal that inserts customer data into table cells:
- `${c.id}` - Insert customer ID
- `${c.name}` - Insert customer name
- Conditional styling for paid/unpaid status
- Conditional button: "Authorize" for unpaid, shield icon for paid

```javascript
        tbody.innerHTML += row;
```
**Append Row** - Adds this row to the table using `+=` (append to existing).

```javascript
    });
}
```
**End forEach Loop**

---

## PART 6: MARK AS PAID FUNCTION (Lines 137-146)

```javascript
async function markAsPaid(id) {
```
**Async Function** - Allows waiting for the server response.

```javascript
    if(confirm(`AUTHORIZE PAYMENT FOR NODE #${id}?`)) {
```
**Confirmation Dialog** - Shows a browser confirm box; only proceeds if user clicks "OK".

```javascript
        try {
            await fetch(`/api/pay?id=${id}`);
            await fetchRecords();
        } catch (error) {
            console.error("Payment Error:", error);
        }
    }
}
```
**Submit & Refresh** - Sends payment request to C server, then refreshes the table.

---

## PART 7: FORM SUBMISSION HANDLER (Lines 148-170)

```javascript
const addForm = document.getElementById('addCustomerForm');
if(addForm) {
```
**Get Form Element** - Only runs if the form exists on the page.

```javascript
    addForm.onsubmit = async (e) => {
```
**Form Submit Handler** - Attaches an async function to run when form is submitted.

```javascript
        e.preventDefault();
```
**Prevent Default** - Stops the form from doing a traditional POST (page reload).

```javascript
        const formData = new FormData(e.target);
```
**Extract Form Data** - `FormData` automatically grabs all input values from the form.

```javascript
        const params = new URLSearchParams();
        for (const [key, value] of formData.entries()) {
            params.append(key, value);
        }
```
**Convert to URL Parameters** - Transforms form data into query string format:
- Input: `{name: "John", units: 100}`
- Output: `name=John&units=100`

```javascript
        try {
            console.log("Sending new record...");
            const response = await fetch(`/api/add?${params.toString()}`);
```
**Send to C Server** - Builds URL with query string and sends GET request.

```javascript
            if (response.ok) {
                hideModal('addCustomerModal');
                e.target.reset();
                await fetchRecords();
            }
```
**Success Handler** - If server acknowledges:
- Close the modal
- Clear the form inputs
- Refresh the table with new data

```javascript
        } catch (error) {
            console.error("Add Record Error:", error);
        }
    };
}
```

---

## PART 8: ENVIRONMENT CHECK (Lines 172-177)

```javascript
const checkEnvironment = () => {
    if (window.location.protocol === 'file:') {
        alert("WARNING: You are opening this file directly. Please run 'billingsystem.exe' and open 'http://localhost:8080' in your browser to start from the Landing Page.");
    }
};
```
**Environment Validator** - Detects if user opened the HTML file directly (file://) instead of through the server (http://):
- `window.location.protocol` returns `'file:'` or `'http:'`
- Shows an alert explaining the correct way to use the app

---

## PART 9: INITIALIZATION (Lines 179-186)

```javascript
window.onload = () => {
```
**Page Load Handler** - Runs all code inside when the page finishes loading.

```javascript
    console.log("VoltStream System Loading...");
```
**Startup Log** - Confirms initialization has started.

```javascript
    checkEnvironment();
    init3D();
    fetchRecords();
};
```
**Three Initialization Steps**:
1. `checkEnvironment()` - Warn if opened via file://
2. `init3D()` - Start the Three.js animation
3. `fetchRecords()` - Load customer data from C server

---

## HOW JAVASCRIPT COMMUNICATES WITH C

The JavaScript uses the **Fetch API** to make HTTP requests to the C server:

| JavaScript Call | C Server Route | Purpose |
|----------------|----------------|---------|
| `fetch('/api/records')` | `handle_api_records()` | Get all customer records |
| `fetch('/api/pay?id=1')` | `handle_api_pay()` | Mark a bill as paid |
| `fetch('/api/add?name=...')` | `handle_api_add()` | Add new customer |

### The Request Flow:
1. JavaScript sends a text request (e.g., `GET /api/records HTTP/1.1`)
2. C receives it via `recv()` and parses the string
3. C reads the binary database file
4. C converts data to JSON format
5. C sends response back via `send()`
6. JavaScript receives JSON via `fetch()` response
7. JavaScript updates the DOM with the data

This is a **stateless request/response** pattern - each request is independent.