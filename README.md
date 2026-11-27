# StudentHub – Student Database Management System

A web-based Student Database Management System designed to manage student records efficiently with a simple, user-friendly dashboard and secure administrator access.

## 🌐 Live Demo

**Website:** https://studenthub-app.harshmahour2007.workers.dev/

**GitHub Repository:** https://github.com/harsh-craft/StudentHub

## ✨ Features

- Admin Login and Logout
- Add new student records
- Edit existing student information
- Delete student records
- Search student records
- Filter student records
- View student statistics
- Online database connectivity
- Responsive dashboard interface
- Secure admin-only database operations

## 🛠️ Technologies Used

| Technology | Purpose |
|---|---|
| HTML5 | Website structure |
| CSS3 | Styling and design |
| JavaScript | Frontend functionality |
| Node.js | Backend server |
| Express.js | REST API |
| PostgreSQL | Database |
| Neon | Cloud database hosting |
| Render | Backend hosting |
| Cloudflare | Frontend hosting |
| Git & GitHub | Version control and source code |

## 📁 Project Structure

```text
StudentHub/
│
├── frontend/
│   ├── index.html
│   ├── style.css
│   └── script.js
│
├── server/
│   ├── index.js
│   ├── package.json
│   └── package-lock.json
│
├── .gitignore
└── README.md
```

## 🚀 Run Locally

### 1. Clone the repository

```bash
git clone https://github.com/harsh-craft/StudentHub.git
```

### 2. Open the project

```bash
cd StudentHub
```

### 3. Install backend dependencies

```bash
cd server
npm install
```

### 4. Configure environment variables

Create a `.env` file inside the `server` folder.

Add:

```env
DATABASE_URL=your_neon_database_connection_string
ADMIN_PASSWORD=your_admin_password
JWT_SECRET=your_secure_random_secret
FRONTEND_ORIGIN=http://127.0.0.1:5500
PORT=3000
```

Never upload your `.env` file or share your secret credentials.

### 5. Start the backend

```bash
npm start
```

### 6. Start the frontend

Open `frontend/index.html` using VS Code Live Server.

## 🗄️ Database

StudentHub uses PostgreSQL hosted on Neon.

Student records contain:

- Roll Number
- Student Name
- Branch
- Semester
- CGPA

## 🔐 Authentication

The application includes administrator authentication using password verification and JWT-based authorization.

Only authenticated administrators can add, edit, or delete student records.

## ☁️ Deployment

- Frontend: Cloudflare
- Backend: Render
- Database: Neon PostgreSQL

**Free hosting note:** Free hosting services have usage limits. Render free services may sleep after inactivity, and Neon has free-tier database limits.

## 👨‍💻 Developer

**Project Name:** StudentHub  
**Project Type:** Student Database Management System  
**Repository:** https://github.com/harsh-craft/StudentHub

---

⭐ If you find this project useful, consider giving the repository a star!
