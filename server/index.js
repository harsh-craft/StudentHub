
require("dotenv").config();

const express = require("express");
const cors = require("cors");
const helmet = require("helmet");
const { Pool } = require("pg");
const jwt = require("jsonwebtoken");
const crypto = require("crypto");

const app = express();

if (!process.env.DATABASE_URL ||
    !process.env.ADMIN_PASSWORD ||
    !process.env.JWT_SECRET) {
    console.error("Missing required settings in .env file.");
    process.exit(1);
}

app.use(helmet());
app.use(cors({
    origin: process.env.FRONTEND_ORIGIN || "http://127.0.0.1:5500"
}));
app.use(express.json({ limit: "10kb" }));

const pool = new Pool({
    connectionString: process.env.DATABASE_URL,
    ssl: { rejectUnauthorized: false }
});

// Check admin password without a normal string comparison.
function passwordMatches(input, saved) {
    if (typeof input !== "string") return false;

    const a = Buffer.from(input);
    const b = Buffer.from(saved);

    return a.length === b.length && crypto.timingSafeEqual(a, b);
}

// Login endpoint
app.post("/api/login", (req, res) => {
    const { password } = req.body;

    if (!passwordMatches(password, process.env.ADMIN_PASSWORD)) {
        return res.status(401).json({
            status: "error",
            message: "Incorrect admin password"
        });
    }

    const token = jwt.sign(
        { role: "admin" },
        process.env.JWT_SECRET,
        { expiresIn: "8h" }
    );

    res.json({
        status: "success",
        token,
        message: "Login successful"
    });
});

// Protect routes that change student records.
function requireAdmin(req, res, next) {
    const authHeader = req.headers.authorization;

    if (!authHeader || !authHeader.startsWith("Bearer ")) {
        return res.status(401).json({
            status: "error",
            message: "Admin login required"
        });
    }

    const token = authHeader.split(" ")[1];

    try {
        const decoded = jwt.verify(token, process.env.JWT_SECRET);

        if (decoded.role !== "admin") {
            return res.status(403).json({
                status: "error",
                message: "Admin access required"
            });
        }

        next();
    } catch {
        return res.status(401).json({
            status: "error",
            message: "Login expired. Please log in again."
        });
    }
}

// Validate student information.
function validStudent(s) {
    return s &&
        typeof s.rollNo === "string" &&
        /^[a-zA-Z0-9]+$/.test(s.rollNo) &&
        s.rollNo.length <= 19 &&
        typeof s.name === "string" &&
        s.name.trim().length > 0 &&
        s.name.length <= 50 &&
        typeof s.branch === "string" &&
        s.branch.trim().length > 0 &&
        s.branch.length <= 20 &&
        Number.isInteger(Number(s.semester)) &&
        Number(s.semester) >= 1 &&
        Number(s.semester) <= 8 &&
        Number.isFinite(Number(s.cgpa)) &&
        Number(s.cgpa) >= 0 &&
        Number(s.cgpa) <= 10;
}

// Convert database records to the format used by the frontend.
function formatStudent(row) {
    return {
        rollNo: row.roll_no,
        name: row.name,
        branch: row.branch,
        semester: row.semester,
        cgpa: Number(row.cgpa)
    };
}

// Health check
app.get("/api/health", async (req, res) => {
    try {
        await pool.query("SELECT 1");
        res.json({
            status: "success",
            message: "Database connected"
        });
    } catch (error) {
        console.error(error);
        res.status(500).json({
            status: "error",
            message: "Database connection failed"
        });
    }
});

// View students (public)
app.get("/api/students", async (req, res) => {
    try {
        const result = await pool.query(
            "SELECT * FROM students ORDER BY roll_no"
        );

        res.json({
            status: "success",
            students: result.rows.map(formatStudent)
        });
    } catch (error) {
        console.error(error);
        res.status(500).json({
            status: "error",
            message: "Could not fetch students"
        });
    }
});

// Add student (admin only)
app.post("/api/students", requireAdmin, async (req, res) => {
    const s = req.body;

    if (!validStudent(s)) {
        return res.status(400).json({
            status: "error",
            message: "Invalid student information"
        });
    }

    try {
        await pool.query(
            `INSERT INTO students (roll_no, name, branch, semester, cgpa)
             VALUES ($1, $2, $3, $4, $5)`,
            [
                s.rollNo.trim(),
                s.name.trim(),
                s.branch.trim(),
                Number(s.semester),
                Number(s.cgpa)
            ]
        );

        res.status(201).json({
            status: "success",
            message: "Student added successfully"
        });
    } catch (error) {
        if (error.code === "23505") {
            return res.status(409).json({
                status: "error",
                message: "Roll number already exists"
            });
        }

        console.error(error);
        res.status(500).json({
            status: "error",
            message: "Could not add student"
        });
    }
});

// Edit student (admin only)
app.put("/api/students", requireAdmin, async (req, res) => {
    const s = req.body;

    if (!validStudent(s)) {
        return res.status(400).json({
            status: "error",
            message: "Invalid student information"
        });
    }

    try {
        const result = await pool.query(
            `UPDATE students
             SET name = $1, branch = $2, semester = $3, cgpa = $4
             WHERE roll_no = $5`,
            [
                s.name.trim(),
                s.branch.trim(),
                Number(s.semester),
                Number(s.cgpa),
                s.rollNo.trim()
            ]
        );

        if (result.rowCount === 0) {
            return res.status(404).json({
                status: "error",
                message: "Student not found"
            });
        }

        res.json({
            status: "success",
            message: "Student updated successfully"
        });
    } catch (error) {
        console.error(error);
        res.status(500).json({
            status: "error",
            message: "Could not update student"
        });
    }
});

// Delete student (admin only)
app.delete("/api/students", requireAdmin, async (req, res) => {
    const { rollNo } = req.query;

    if (!rollNo) {
        return res.status(400).json({
            status: "error",
            message: "Roll number is required"
        });
    }

    try {
        const result = await pool.query(
            "DELETE FROM students WHERE roll_no = $1",
            [rollNo]
        );

        if (result.rowCount === 0) {
            return res.status(404).json({
                status: "error",
                message: "Student not found"
            });
        }

        res.json({
            status: "success",
            message: "Student deleted successfully"
        });
    } catch (error) {
        console.error(error);
        res.status(500).json({
            status: "error",
            message: "Could not delete student"
        });
    }
});

const PORT = process.env.PORT || 3000;

app.listen(PORT, "0.0.0.0", () => {
    console.log(`StudentHub API running on port ${PORT}`);
});
