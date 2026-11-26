
// =====================================
// STUDENT DATABASE MANAGEMENT SYSTEM
// Frontend JavaScript
// =====================================
const API_URL = "https://studenthub-g2o7.onrender.com/api";

// HTML Elements
const totalStudents = document.getElementById("totalStudents");
const totalBranches = document.getElementById("totalBranches");
const totalSemesters = document.getElementById("totalSemesters");
const databaseStatus = document.getElementById("databaseStatus");

const studentTableBody = document.getElementById("studentTableBody");
const searchInput = document.getElementById("searchInput");
const branchFilter = document.getElementById("branchFilter");
const semesterFilter = document.getElementById("semesterFilter");

const refreshBtn = document.getElementById("refreshBtn");
const addStudentBtn = document.getElementById("addStudentBtn");
const recordCount = document.getElementById("recordCount");

// Store student records
let students = [];
// =====================================
// ADMIN AUTHENTICATION
// =====================================

let adminToken = sessionStorage.getItem("studentHubAdminToken");

const adminLoginBtn = document.getElementById("adminLoginBtn");
const adminLogoutBtn = document.getElementById("adminLogoutBtn");
const adminLoginModal = document.getElementById("adminLoginModal");
const adminLoginForm = document.getElementById("adminLoginForm");
const adminPassword = document.getElementById("adminPassword");
const adminLoginError = document.getElementById("adminLoginError");

// Show or hide admin controls
function updateAdminUI() {
    const isAdmin = Boolean(adminToken);

    adminLoginBtn.hidden = isAdmin;
    adminLogoutBtn.hidden = !isAdmin;
    addStudentBtn.hidden = !isAdmin;
}

// Open login window
function openAdminLogin() {
    adminLoginError.textContent = "";
    adminPassword.value = "";
    adminLoginModal.classList.add("is-open");
    adminLoginModal.setAttribute("aria-hidden", "false");
    adminPassword.focus();
}

// Close login window
function closeAdminLogin() {
    adminLoginModal.classList.remove("is-open");
    adminLoginModal.setAttribute("aria-hidden", "true");
}

adminLoginBtn.addEventListener("click", openAdminLogin);

document.getElementById("closeAdminLogin")
    .addEventListener("click", closeAdminLogin);

document.getElementById("cancelAdminLogin")
    .addEventListener("click", closeAdminLogin);

// Admin login
adminLoginForm.addEventListener("submit", async event => {
    event.preventDefault();

    try {
        const response = await fetch(`${API_URL}/login`, {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify({
                password: adminPassword.value
            })
        });

        const result = await response.json();

        if (!response.ok || result.status !== "success") {
            throw new Error(result.message || "Login failed");
        }

        adminToken = result.token;

        sessionStorage.setItem(
            "studentHubAdminToken",
            adminToken
        );

        closeAdminLogin();
        updateAdminUI();
        filterStudents();
        showToast("Admin login successful");

    } catch (error) {
        adminLoginError.textContent = error.message;
    }
});

// Admin logout
adminLogoutBtn.addEventListener("click", () => {
    adminToken = null;

    sessionStorage.removeItem("studentHubAdminToken");

    updateAdminUI();
    filterStudents();

    showToast("Logged out successfully");
});

async function submitStudent(method, student) {
    const response = await fetch(`${API_URL}/students`, {
        method,
        headers: {
            "Content-Type": "application/json",
            "Authorization": `Bearer ${adminToken}`
        },
        body: JSON.stringify(student)
    });

    const result = await response.json();

    if (!response.ok || result.status !== "success") {
        if (response.status === 401) {
            adminToken = null;
            sessionStorage.removeItem("studentHubAdminToken");
            updateAdminUI();
        }

        throw new Error(result.message || "The operation failed");
    }

    closeStudentModal();
    await loadStudents();
    showToast(result.message || "Student record saved successfully");
}


// =====================================
// SAFE HTML DISPLAY
// =====================================

function escapeHTML(value) {
    return String(value ?? "").replace(/[&<>"']/g, character => {
        const entities = {
            "&": "&amp;",
            "<": "&lt;",
            ">": "&gt;",
            '"': "&quot;",
            "'": "&#039;"
        };

        return entities[character];
    });
}


// =====================================
// CHECK C BACKEND CONNECTION
// =====================================

async function checkServer() {

    try {
        const response = await fetch(`${API_URL}/health`);

        if (!response.ok) {
            throw new Error("Server unavailable");
        }

        const data = await response.json();

        if (data.status !== "success") {
            throw new Error("Health check failed");
        }

        databaseStatus.textContent = "Online";

        return true;

    } catch (error) {

        databaseStatus.textContent = "Offline";

        console.error("Backend connection error:", error);

        return false;
    }
}


// =====================================
// LOAD STUDENT RECORDS
// =====================================

async function loadStudents() {

    studentTableBody.innerHTML = `
        <tr>
            <td colspan="6" class="loading-message">
                Loading student records...
            </td>
        </tr>
    `;

    const connected = await checkServer();

    if (!connected) {

        students = [];

        updateStatistics();

        studentTableBody.innerHTML = `
            <tr>
                <td colspan="6" class="loading-message">
                    Cannot connect to C server.
                    Please start your backend.
                </td>
            </tr>
        `;

        recordCount.textContent = "0 records";

        return;
    }

    try {

        const response = await fetch(`${API_URL}/students`);

        if (!response.ok) {
            throw new Error("Unable to fetch student records");
        }

        const data = await response.json();

        if (data.status !== "success") {
            throw new Error(data.message || "Database error");
        }

        students = Array.isArray(data.students)
            ? data.students
            : [];

        updateStatistics();
        updateBranchOptions();
        filterStudents();

    } catch (error) {

        students = [];

        updateStatistics();

        studentTableBody.innerHTML = `
            <tr>
                <td colspan="6" class="loading-message">
                    Error loading records. Check your C server.
                </td>
            </tr>
        `;

        recordCount.textContent = "0 records";

        console.error("Student loading error:", error);
    }
}


// =====================================
// UPDATE DASHBOARD STATISTICS
// =====================================

function updateStatistics() {

    const branches = new Set(
        students.map(student => student.branch)
    );

    const semesters = new Set(
        students.map(student => student.semester)
    );

    totalStudents.textContent = students.length;

    totalBranches.textContent = branches.size;

    totalSemesters.textContent = semesters.size;
}


// =====================================
// LOAD BRANCH FILTER OPTIONS
// =====================================

function updateBranchOptions() {

    const selectedBranch = branchFilter.value;

    const branches = [
        ...new Set(students.map(student => student.branch))
    ].filter(Boolean).sort();

    branchFilter.innerHTML = `
        <option value="">All Branches</option>
    `;

    branches.forEach(branch => {

        const option = document.createElement("option");

        option.value = branch;
        option.textContent = branch;

        branchFilter.appendChild(option);
    });

    if (branches.includes(selectedBranch)) {
        branchFilter.value = selectedBranch;
    }
}


// =====================================
// SEARCH AND FILTER STUDENTS
// =====================================

function filterStudents() {

    const searchValue = searchInput.value.toLowerCase().trim();

    const selectedBranch = branchFilter.value;

    const selectedSemester = semesterFilter.value;

    const filteredStudents = students.filter(student => {

        const name = String(student.name || "").toLowerCase();

        const rollNo = String(student.rollNo || "").toLowerCase();

        const matchesSearch =
            name.includes(searchValue) ||
            rollNo.includes(searchValue);

        const matchesBranch =
            !selectedBranch ||
            student.branch === selectedBranch;

        const matchesSemester =
            !selectedSemester ||
            String(student.semester) === selectedSemester;

        return matchesSearch && matchesBranch && matchesSemester;

    });

    displayStudents(filteredStudents);
}


// =====================================
// DISPLAY STUDENTS IN TABLE
// =====================================

function displayStudents(records) {

    studentTableBody.innerHTML = "";

    if (records.length === 0) {

        studentTableBody.innerHTML = `
            <tr>
                <td colspan="6" class="loading-message">
                    No matching student records found.
                </td>
            </tr>
        `;

        recordCount.textContent = "Showing 0 records";

        return;
    }

    records.forEach(student => {

        const row = document.createElement("tr");

        row.innerHTML = `
            <td><strong>${escapeHTML(student.rollNo)}</strong></td>

            <td>${escapeHTML(student.name)}</td>

            <td>${escapeHTML(student.branch)}</td>

            <td>${escapeHTML(student.semester)}</td>

            <td>${escapeHTML(
                Number(student.cgpa).toFixed(2)
            )}</td>

            <td>
    ${adminToken ? `
        <button class="secondary-btn edit-student" data-roll="${escapeHTML(student.rollNo)}">Edit</button>
        <button class="secondary-btn delete-student" data-roll="${escapeHTML(student.rollNo)}">Delete</button>
    ` : "Admin only"}
</td>
        `;

        studentTableBody.appendChild(row);
    });

    recordCount.textContent =
        `Showing ${records.length} of ${students.length} records`;
}


// =====================================
// EVENT LISTENERS
// =====================================

searchInput.addEventListener("input", filterStudents);

branchFilter.addEventListener("change", filterStudents);

semesterFilter.addEventListener("change", filterStudents);

refreshBtn.addEventListener("click", loadStudents);

// =====================================
// CREATE, UPDATE AND DELETE STUDENTS
// Custom modal replaces browser prompt/confirm bars.
// =====================================
const studentModal = document.getElementById("studentModal");
const studentForm = document.getElementById("studentForm");
const modalTitle = document.getElementById("studentModalTitle");
const modalRollNo = document.getElementById("modalRollNo");
const modalName = document.getElementById("modalStudentName");
const modalBranch = document.getElementById("modalBranch");
const modalSemester = document.getElementById("modalSemester");
const modalCgpa = document.getElementById("modalCgpa");
const modalError = document.getElementById("studentFormError");
const saveStudentBtn = document.getElementById("saveStudentBtn");
const appToast = document.getElementById("appToast");
let editingStudent = false;
let toastTimer;

function showToast(message, isError = false) {
    appToast.textContent = message;
    appToast.classList.toggle("is-error", isError);
    appToast.classList.add("is-visible");
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => appToast.classList.remove("is-visible"), 2800);
}

function closeStudentModal() {
    studentModal.classList.remove("is-open");
    studentModal.setAttribute("aria-hidden", "true");
}

function openStudentModal(existing = null) {
    editingStudent = Boolean(existing);
    studentForm.reset();
    modalError.textContent = "";
    modalTitle.textContent = existing ? "Edit Student" : "Add Student";
    saveStudentBtn.textContent = existing ? "Save Changes" : "Save Student";
    modalRollNo.value = existing?.rollNo ?? "";
    modalRollNo.disabled = Boolean(existing);
    modalName.value = existing?.name ?? "";
    modalBranch.value = existing?.branch ?? "";
    modalSemester.value = String(existing?.semester ?? 1);
    modalCgpa.value = existing?.cgpa ?? "";
    studentModal.classList.add("is-open");
    studentModal.setAttribute("aria-hidden", "false");
    setTimeout(() => (existing ? modalName : modalRollNo).focus(), 30);
}

document.getElementById("closeStudentModal").addEventListener("click", closeStudentModal);
document.getElementById("cancelStudentModal").addEventListener("click", closeStudentModal);
studentModal.addEventListener("click", event => { if (event.target === studentModal) closeStudentModal(); });
document.addEventListener("keydown", event => { if (event.key === "Escape" && studentModal.classList.contains("is-open")) closeStudentModal(); });

async function submitStudent(method, student) {
    const response = await fetch(`${API_URL}/students`, {
        method,
        headers: {
            "Content-Type": "application/json",
            "Authorization": `Bearer ${adminToken}`
        },
        body: JSON.stringify(student)
    });

    const result = await response.json();

    if (!response.ok || result.status !== "success") {
        if (response.status === 401) {
            adminToken = null;
            sessionStorage.removeItem("studentHubAdminToken");
            updateAdminUI();
        }

        throw new Error(result.message || "The operation failed");
    }

    closeStudentModal();
    await loadStudents();
    showToast(result.message || "Student record saved successfully");
}

addStudentBtn.addEventListener("click", () => openStudentModal());

studentForm.addEventListener("submit", async event => {
    event.preventDefault();
    const rollNo = modalRollNo.value.trim();
    const name = modalName.value.trim();
    const branch = modalBranch.value.trim();
    const semester = Number(modalSemester.value);
    const cgpa = Number(modalCgpa.value);
    if (!/^(?=.*[A-Za-z])(?=.*[0-9])[A-Za-z0-9]{1,19}$/.test(rollNo)) {
        modalError.textContent = "Roll number must contain letters and digits (maximum 19 characters)."; return;
    }
    if (!name || name.length >= 50 || !branch || branch.length >= 20 ||
        !Number.isInteger(semester) || semester < 1 || semester > 8 ||
        !Number.isFinite(cgpa) || cgpa < 0 || cgpa > 10 || modalCgpa.value.trim() === "") {
        modalError.textContent = "Please enter a valid name, branch, semester (1-8) and CGPA (0-10)."; return;
    }
    const student = { rollNo, name, branch, semester, cgpa };
    saveStudentBtn.disabled = true;
    saveStudentBtn.textContent = editingStudent ? "Updating..." : "Saving...";
    try { await submitStudent(editingStudent ? "PUT" : "POST", student); }
    catch (error) { modalError.textContent = error.message; }
    finally { saveStudentBtn.disabled = false; saveStudentBtn.textContent = editingStudent ? "Save Changes" : "Save Student"; }
});

studentTableBody.addEventListener("click", async event => {
    const editButton = event.target.closest(".edit-student");
    const deleteButton = event.target.closest(".delete-student");
    if (editButton) {
        const existing = students.find(student => student.rollNo === editButton.dataset.roll);
        if (existing) openStudentModal(existing);
    }
    if (deleteButton) {
        const rollNo = deleteButton.dataset.roll;
        if (!window.confirm(`Delete student ${rollNo}? This permanently changes student.dat.`)) return;
        try {
            const response = await fetch(`${API_URL}/students?rollNo=${encodeURIComponent(rollNo)}`, {
    method: "DELETE",
    headers: {
        "Authorization": `Bearer ${adminToken}`
    }
});
            const result = await response.json();
            if (!response.ok || result.status !== "success") throw new Error(result.message || "Delete failed");
            await loadStudents();
            showToast(result.message || "Student deleted successfully");
        } catch (error) { showToast(error.message, true); }
    }
});

// =====================================
// START APPLICATION
// =====================================

updateAdminUI();
loadStudents();

