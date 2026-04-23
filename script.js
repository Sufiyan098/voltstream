// --- 3D Background (Three.js) ---
const init3D = () => {
    console.log("Initializing 3D Background...");
    try {
        if (typeof THREE === 'undefined') {
            console.warn("Three.js CDN not reachable. Skipping 3D effects.");
            return;
        }

        const scene = new THREE.Scene();
        const camera = new THREE.PerspectiveCamera(75, window.innerWidth / window.innerHeight, 0.1, 1000);
        const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
        
        renderer.setSize(window.innerWidth, window.innerHeight);
        const container = document.getElementById('canvas-container');
        if (!container) return;
        container.appendChild(renderer.domElement);

        const geometry = new THREE.PlaneGeometry(100, 100, 50, 50);
        const material = new THREE.MeshBasicMaterial({ 
            color: 0x1e40af, 
            wireframe: true, 
            transparent: true, 
            opacity: 0.15 
        });
        const plane = new THREE.Mesh(geometry, material);
        
        plane.rotation.x = -Math.PI / 2.5;
        scene.add(plane);

        camera.position.z = 5;
        camera.position.y = 2;

        const animate = () => {
            requestAnimationFrame(animate);
            const time = Date.now() * 0.001;
            const positions = plane.geometry.attributes.position.array;
            for (let i = 0; i < positions.length; i += 3) {
                const x = positions[i];
                const y = positions[i + 1];
                positions[i + 2] = Math.sin(x * 0.2 + time) * Math.cos(y * 0.2 + time) * 0.8;
            }
            plane.geometry.attributes.position.needsUpdate = true;
            renderer.render(scene, camera);
        };

        window.addEventListener('resize', () => {
            camera.aspect = window.innerWidth / window.innerHeight;
            camera.updateProjectionMatrix();
            renderer.setSize(window.innerWidth, window.innerHeight);
        });

        animate();
        console.log("3D Background Active.");
    } catch (e) {
        console.error("3D Error:", e);
    }
};

// --- Billing System Functionality ---
function showModal(id) { 
    const modal = document.getElementById(id);
    if(modal) modal.classList.remove('hidden'); 
}

function hideModal(id) { 
    const modal = document.getElementById(id);
    if(modal) modal.classList.add('hidden'); 
}

async function fetchRecords() {
    console.log("Fetching records from C backend...");
    const tbody = document.getElementById('billingTableBody');
    try {
        const response = await fetch('/api/records');
        if (!response.ok) throw new Error("Backend not responding");
        const data = await response.json();
        renderTable(data);
        updateDashboard(data);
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

function updateDashboard(data) {
    const totalRevenue = data.reduce((sum, c) => sum + (c.is_paid ? c.total_bill : 0), 0);
    const activeCustomers = data.length;
    const pendingPayments = data.filter(c => !c.is_paid).length;

    const revEl = document.getElementById('totalRevenue');
    const actEl = document.getElementById('activeCustomers');
    const penEl = document.getElementById('pendingPayments');

    if(revEl) revEl.innerText = `$${totalRevenue.toLocaleString(undefined, {minimumFractionDigits: 2})}`;
    if(actEl) actEl.innerText = activeCustomers;
    if(penEl) penEl.innerText = pendingPayments;
}

function renderTable(data) {
    const tbody = document.getElementById('billingTableBody');
    if(!tbody) return;
    tbody.innerHTML = '';
    
    if (!data || data.length === 0) {
        tbody.innerHTML = '<tr><td colspan="7" class="px-6 py-12 text-center text-gray-600 font-mono text-[10px]">NO_DATA_STREAM_FOUND - ADD A RECORD TO START</td></tr>';
        return;
    }

    data.forEach(c => {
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
        tbody.innerHTML += row;
    });
}

async function markAsPaid(id) {
    if(confirm(`AUTHORIZE PAYMENT FOR NODE #${id}?`)) {
        try {
            await fetch(`/api/pay?id=${id}`);
            await fetchRecords();
        } catch (error) {
            console.error("Payment Error:", error);
        }
    }
}

const addForm = document.getElementById('addCustomerForm');
if(addForm) {
    addForm.onsubmit = async (e) => {
        e.preventDefault();
        const formData = new FormData(e.target);
        const params = new URLSearchParams();
        for (const [key, value] of formData.entries()) {
            params.append(key, value);
        }

        try {
            console.log("Sending new record...");
            const response = await fetch(`/api/add?${params.toString()}`);
            if (response.ok) {
                hideModal('addCustomerModal');
                e.target.reset();
                await fetchRecords();
            }
        } catch (error) {
            console.error("Add Record Error:", error);
        }
    };
}

// Check if running via file://
const checkEnvironment = () => {
    if (window.location.protocol === 'file:') {
        alert("WARNING: You are opening this file directly. Please run 'billingsystem.exe' and open 'http://localhost:8080' in your browser to start from the Landing Page.");
    }
};

// Initialize
window.onload = () => {
    console.log("VoltStream System Loading...");
    checkEnvironment();
    init3D();
    fetchRecords();
};
